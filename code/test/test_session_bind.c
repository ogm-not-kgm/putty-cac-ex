#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "putty.h"
#include "ssh.h"
#include "ssh/bpp.h"
#include "ssh/ppl.h"
#include "ssh/channel.h"
#include "ssh/transport2.h"
#include "pageant.h"
#include "test.h"

/* Stubs required when linking sshclient without GUI/backend */
void modalfatalbox(const char *p, ...)
{
    va_list ap;
    fprintf(stderr, "FATAL ERROR: ");
    va_start(ap, p);
    vfprintf(stderr, p, ap);
    va_end(ap);
    fputc('\n', stderr);
    exit(1);
}

const char *const appname = "test_session_bind";

char *platform_default_s(const char *name) { return NULL; }
bool platform_default_b(const char *name, bool def) { return def; }
int platform_default_i(const char *name, int def) { return def; }
FontSpec *platform_default_fontspec(const char *name)
{ return fontspec_new_default(); }
Filename *platform_default_filename(const char *name)
{ return filename_from_str(""); }
char *platform_get_x_display(void) { return NULL; }
void old_keyfile_warning(void) {}

void ssh_check_frozen(Ssh *ssh) {}
void ssh_conn_processed_data(Ssh *ssh) {}
void ssh_sendbuffer_changed(Ssh *ssh) {}
void ssh_remote_error(Ssh *ssh, const char *fmt, ...) {}
void ssh_proto_error(Ssh *ssh, const char *fmt, ...) {}
void ssh_remote_eof(Ssh *ssh, const char *fmt, ...) {}
void ssh_sw_abort(Ssh *ssh, const char *fmt, ...) {}
void ssh_user_close(Ssh *ssh, const char *fmt, ...) {}

char *get_remote_username(Conf *conf) { return NULL; }
const bool share_can_be_upstream = false;
const bool share_can_be_downstream = false;

static const SeatVtable mock_seat_vt = {
    .output = nullseat_output,
    .eof = nullseat_eof,
    .sent = nullseat_sent,
    .banner = nullseat_banner,
    .get_userpass_input = nullseat_get_userpass_input,
    .notify_session_started = nullseat_notify_session_started,
    .notify_remote_exit = nullseat_notify_remote_exit,
    .notify_remote_disconnect = nullseat_notify_remote_disconnect,
    .connection_fatal = nullseat_connection_fatal,
    .nonfatal = nullseat_nonfatal,
    .update_specials_menu = nullseat_update_specials_menu,
    .get_ttymode = nullseat_get_ttymode,
    .set_busy_status = nullseat_set_busy_status,
    .confirm_ssh_host_key = nullseat_confirm_ssh_host_key,
    .confirm_weak_crypto_primitive = nullseat_confirm_weak_crypto_primitive,
    .confirm_weak_cached_hostkey = nullseat_confirm_weak_cached_hostkey,
    .prompt_descriptions = nullseat_prompt_descriptions,
    .is_utf8 = nullseat_is_never_utf8,
    .echoedit_update = nullseat_echoedit_update,
    .get_display = nullseat_get_display,
    .get_windowid = nullseat_get_windowid,
    .get_window_pixel_size = nullseat_get_window_pixel_size,
    .stripctrl_new = nullseat_stripctrl_new,
    .set_trust_status = nullseat_set_trust_status,
    .can_set_trust_status = nullseat_can_set_trust_status_no,
    .has_mixed_input_stream = nullseat_has_mixed_input_stream_no,
    .verbose = nullseat_verbose_no,
    .interactive = nullseat_interactive_no,
    .get_cursor_position = nullseat_get_cursor_position,
};

static SeatPromptResult mock_prompt_get_userpass_input(
    Seat *seat, prompts_t *p)
{
    for (size_t i = 0; i < p->n_prompts; i++)
        prompt_set_result(p->prompts[i], i == 0 ? "testpass" : "");
    return SPR_OK;
}

static const SeatVtable mock_prompt_seat_vt = {
    .output = nullseat_output,
    .eof = nullseat_eof,
    .sent = nullseat_sent,
    .banner = nullseat_banner,
    .get_userpass_input = mock_prompt_get_userpass_input,
    .notify_session_started = nullseat_notify_session_started,
    .notify_remote_exit = nullseat_notify_remote_exit,
    .notify_remote_disconnect = nullseat_notify_remote_disconnect,
    .connection_fatal = nullseat_connection_fatal,
    .nonfatal = nullseat_nonfatal,
    .update_specials_menu = nullseat_update_specials_menu,
    .get_ttymode = nullseat_get_ttymode,
    .set_busy_status = nullseat_set_busy_status,
    .confirm_ssh_host_key = nullseat_confirm_ssh_host_key,
    .confirm_weak_crypto_primitive = nullseat_confirm_weak_crypto_primitive,
    .confirm_weak_cached_hostkey = nullseat_confirm_weak_cached_hostkey,
    .prompt_descriptions = nullseat_prompt_descriptions,
    .is_utf8 = nullseat_is_never_utf8,
    .echoedit_update = nullseat_echoedit_update,
    .get_display = nullseat_get_display,
    .get_windowid = nullseat_get_windowid,
    .get_window_pixel_size = nullseat_get_window_pixel_size,
    .stripctrl_new = nullseat_stripctrl_new,
    .set_trust_status = nullseat_set_trust_status,
    .can_set_trust_status = nullseat_can_set_trust_status_no,
    .has_mixed_input_stream = nullseat_has_mixed_input_stream_no,
    .verbose = nullseat_verbose_no,
    .interactive = nullseat_interactive_no,
    .get_cursor_position = nullseat_get_cursor_position,
};

/* ----------------------------------------------------------------------
 * Mock Socket
 */
typedef struct MockSocket {
    Socket sock;
    Plug *plug;
    const char *error_str;
    const char *error_on_write;
    int close_on_write_after;
    bool closed;
    bool eof_written;
    bool frozen;
    strbuf *written;
} MockSocket;

static Plug *mock_plug(Socket *s, Plug *p)
{
    MockSocket *ms = container_of(s, MockSocket, sock);
    Plug *old = ms->plug;
    if (p)
        ms->plug = p;
    return old;
}

static void mock_close(Socket *s)
{
    MockSocket *ms = container_of(s, MockSocket, sock);
    ms->closed = true;
}

static size_t mock_write(Socket *s, const void *data, size_t len)
{
    MockSocket *ms = container_of(s, MockSocket, sock);
    if (data && len)
        put_data(ms->written, data, len);
    if (ms->error_on_write && ms->close_on_write_after-- == 0) {
        const char *err = ms->error_on_write;
        ms->error_on_write = NULL;
        plug_closing_error(ms->plug, err);
    }
    return 0;
}

static size_t mock_write_oob(Socket *s, const void *data, size_t len)
{ return 0; }

static void mock_write_eof(Socket *s)
{
    MockSocket *ms = container_of(s, MockSocket, sock);
    ms->eof_written = true;
}

static void mock_set_frozen(Socket *s, bool is_frozen)
{
    MockSocket *ms = container_of(s, MockSocket, sock);
    ms->frozen = is_frozen;
}

static const char *mock_socket_error(Socket *s)
{
    MockSocket *ms = container_of(s, MockSocket, sock);
    return ms->error_str;
}

static SocketEndpointInfo *mock_endpoint_info(Socket *s, bool peer)
{ return NULL; }

static const SocketVtable mock_sockvt = {
    .plug = mock_plug,
    .close = mock_close,
    .write = mock_write,
    .write_oob = mock_write_oob,
    .write_eof = mock_write_eof,
    .set_frozen = mock_set_frozen,
    .socket_error = mock_socket_error,
    .endpoint_info = mock_endpoint_info,
};

static MockSocket mock_sock;

static void mock_sock_reset(const char *err)
{
    if (mock_sock.written)
        strbuf_free(mock_sock.written);
    memset(&mock_sock, 0, sizeof(mock_sock));
    mock_sock.sock.vt = &mock_sockvt;
    mock_sock.error_str = err;
    mock_sock.written = strbuf_new();
}

/* ----------------------------------------------------------------------
 * Mock SshChannel
 */
typedef struct MockSshChannel {
    SshChannel sc;
    Channel *chan;
    strbuf *received;
    bool eof_sent;
    bool close_initiated;
    bool free_on_close;
    char *close_reason;
    int unthrottle_calls;
} MockSshChannel;

static size_t mock_sc_write(SshChannel *c, bool is_stderr,
                            const void *data, size_t len)
{
    MockSshChannel *msc = container_of(c, MockSshChannel, sc);
    assert(!is_stderr);
    put_data(msc->received, data, len);
    return 0;
}

static void mock_sc_write_eof(SshChannel *c)
{
    MockSshChannel *msc = container_of(c, MockSshChannel, sc);
    msc->eof_sent = true;
}

static void mock_sc_initiate_close(SshChannel *c, const char *err)
{
    MockSshChannel *msc = container_of(c, MockSshChannel, sc);
    msc->close_initiated = true;
    sfree(msc->close_reason);
    msc->close_reason = err ? dupstr(err) : NULL;
    if (msc->free_on_close && msc->chan) {
        Channel *ch = msc->chan;
        msc->chan = NULL;
        chan_free(ch);
    }
}

static void mock_sc_unthrottle(SshChannel *c, size_t bufsize)
{
    MockSshChannel *msc = container_of(c, MockSshChannel, sc);
    msc->unthrottle_calls++;
}

static Conf *mock_sc_get_conf(SshChannel *c) { return NULL; }
static void mock_sc_window_override_removed(SshChannel *c) {}

static const SshChannelVtable mock_sc_vt = {
    .write = mock_sc_write,
    .write_eof = mock_sc_write_eof,
    .initiate_close = mock_sc_initiate_close,
    .unthrottle = mock_sc_unthrottle,
    .get_conf = mock_sc_get_conf,
    .window_override_removed = mock_sc_window_override_removed,
};

static MockSshChannel *mock_sc_new(bool free_on_close)
{
    MockSshChannel *msc = snew(MockSshChannel);
    memset(msc, 0, sizeof(*msc));
    msc->sc.vt = &mock_sc_vt;
    msc->received = strbuf_new();
    msc->free_on_close = free_on_close;
    return msc;
}

static void mock_sc_free(MockSshChannel *msc)
{
    if (msc->chan)
        chan_free(msc->chan);
    strbuf_free(msc->received);
    sfree(msc->close_reason);
    sfree(msc);
}

/* ----------------------------------------------------------------------
 * Mock agent_* API
 */
typedef struct MockQueryRecord {
    strbuf *queries[8];
    size_t nqueries;
    strbuf *custom_replies[8];
    unsigned char reply_codes[8];
    size_t reply_idx;
} MockQueryRecord;

static MockQueryRecord mock_queries;

static void mock_queries_reset(void)
{
    for (size_t i = 0; i < mock_queries.nqueries; i++)
        strbuf_free(mock_queries.queries[i]);
    for (size_t i = 0; i < lenof(mock_queries.custom_replies); i++) {
        if (mock_queries.custom_replies[i])
            strbuf_free(mock_queries.custom_replies[i]);
    }
    memset(&mock_queries, 0, sizeof(mock_queries));
}

bool agent_exists(void) { return true; }

Socket *agent_connect(Plug *plug)
{
    mock_sock.plug = plug;
    return &mock_sock.sock;
}

void agent_cancel_query(agent_pending_query *pq) {}

agent_pending_query *agent_query(
    strbuf *query, void **out, int *outlen,
    void (*callback)(void *, void *, int), void *callback_ctx)
{
    strbuf_finalise_agent_query(query);
    assert(mock_queries.nqueries < lenof(mock_queries.queries));
    mock_queries.queries[mock_queries.nqueries++] =
        strbuf_dup(ptrlen_from_strbuf(query));

    size_t idx = mock_queries.reply_idx++;
    if (idx < lenof(mock_queries.custom_replies) &&
        mock_queries.custom_replies[idx]) {
        strbuf *cr = mock_queries.custom_replies[idx];
        unsigned char *buf = snewn(cr->len, unsigned char);
        memcpy(buf, cr->u, cr->len);
        *out = buf;
        *outlen = (int)cr->len;
        return NULL;
    }

    unsigned char code = SSH_AGENT_FAILURE;
    if (idx < lenof(mock_queries.reply_codes))
        code = mock_queries.reply_codes[idx];

    unsigned char *buf = snewn(5, unsigned char);
    PUT_32BIT_MSB_FIRST(buf, 1);
    buf[4] = code;
    *out = buf;
    *outlen = 5;
    return NULL;
}

/* ----------------------------------------------------------------------
 * Minimal dummy PPL and userauth test harness
 */
static void dummy_ppl_free(PacketProtocolLayer *ppl) { sfree(ppl); }
static void dummy_ppl_process_queue(PacketProtocolLayer *ppl) {}
static const PacketProtocolLayerVtable dummy_conn_vt = {
    .free = dummy_ppl_free,
    .process_queue = dummy_ppl_process_queue,
    .queued_data_size = ssh_ppl_default_queued_data_size,
    .name = "ssh-connection",
};
static const PacketProtocolLayerVtable dummy_higher_vt = {
    .free = dummy_ppl_free,
    .process_queue = dummy_ppl_process_queue,
    .queued_data_size = ssh_ppl_default_queued_data_size,
    .name = "dummy-higher",
};

static PacketProtocolLayer *make_dummy_ppl(const PacketProtocolLayerVtable *vt)
{
    PacketProtocolLayer *ppl = snew(PacketProtocolLayer);
    memset(ppl, 0, sizeof(*ppl));
    ppl->vt = vt;
    return ppl;
}

#define TEST_HOSTKEY "ssh-ed25519-hostkey-blob"
#define TEST_SESSID  "0123456789abcdef0123456789abcdef"
#define TEST_SIG     "server-kex-signature-blob"

typedef struct UserauthHarness {
    Seat seat;
    Interactor interactor;
    PacketLogSettings pls;
    bufchain in_raw, out_raw;
    struct DataTransferStats stats;
    struct ssh_connection_shared_gss_state shgss;
    BinaryPacketProtocol *bpp;
    PacketProtocolLayer *transport;
    PacketProtocolLayer *userauth;
    PktInQueue in_pq;
    PktOutQueue out_pq;
    IdempotentCallback ic_in, ic_out;
} UserauthHarness;

static char *harness_itr_description(Interactor *itr)
{ return dupstr("test-ssh"); }
static LogPolicy *harness_itr_logpolicy(Interactor *itr)
{ return NULL; }
static Seat *harness_itr_get_seat(Interactor *itr)
{
    UserauthHarness *h = container_of(itr, UserauthHarness, interactor);
    return &h->seat;
}
static void harness_itr_set_seat(Interactor *itr, Seat *seat) {}

static const InteractorVtable harness_itr_vt = {
    .description = harness_itr_description,
    .logpolicy = harness_itr_logpolicy,
    .get_seat = harness_itr_get_seat,
    .set_seat = harness_itr_set_seat,
};

static void noop_ic(void *ctx) {}

static void drain_callbacks(void)
{
    while (run_toplevel_callbacks())
        ;
}

static void push_pktin(UserauthHarness *h, int type,
                       const void *data, size_t len)
{
    PktIn *pktin = snew_plus(PktIn, len ? len : 1);
    pktin->qnode.prev = pktin->qnode.next = NULL;
    pktin->qnode.on_free_queue = false;
    pktin->type = type;
    pktin->sequence = 0;
    unsigned char *aux = snew_plus_get_aux(pktin);
    if (len)
        memcpy(aux, data, len);
    BinarySource_INIT(pktin, aux, len);
    pq_push(&h->in_pq, pktin);
}

static strbuf *make_ed25519_pubblob_byte(unsigned char fill)
{
    strbuf *b = strbuf_new();
    put_stringz(b, "ssh-ed25519");
    unsigned char raw[32];
    memset(raw, fill, sizeof(raw));
    put_string(b, raw, sizeof(raw));
    return b;
}

static strbuf *make_ed25519_pubblob(void)
{
    return make_ed25519_pubblob_byte(0x11);
}

static strbuf *make_identities_answer_1_ed25519(void)
{
    strbuf *keyblob = make_ed25519_pubblob();
    strbuf *msg = strbuf_new_for_agent_query();
    put_byte(msg, SSH2_AGENT_IDENTITIES_ANSWER);
    put_uint32(msg, 1);
    put_stringpl(msg, ptrlen_from_strbuf(keyblob));
    put_stringz(msg, "test-ed25519");
    strbuf_free(keyblob);
    strbuf_finalise_agent_query(msg);
    return msg;
}

static strbuf *make_identities_answer_2_ed25519(void)
{
    strbuf *kb0 = make_ed25519_pubblob_byte(0x11);
    strbuf *kb1 = make_ed25519_pubblob_byte(0x22);
    strbuf *msg = strbuf_new_for_agent_query();
    put_byte(msg, SSH2_AGENT_IDENTITIES_ANSWER);
    put_uint32(msg, 2);
    put_stringpl(msg, ptrlen_from_strbuf(kb0));
    put_stringz(msg, "test-ed25519-0");
    put_stringpl(msg, ptrlen_from_strbuf(kb1));
    put_stringz(msg, "test-ed25519-1");
    strbuf_free(kb0);
    strbuf_free(kb1);
    strbuf_finalise_agent_query(msg);
    return msg;
}

static void harness_init_ex(UserauthHarness *h, bool with_bind_info,
                            bool change_username, const SeatVtable *seat_vt)
{
    memset(h, 0, sizeof(*h));
    h->seat.vt = seat_vt;
    bufchain_init(&h->in_raw);
    bufchain_init(&h->out_raw);
    h->bpp = ssh2_bpp_new(NULL, &h->stats, false);
    h->bpp->pls = &h->pls;
    h->bpp->in_raw = &h->in_raw;
    h->bpp->out_raw = &h->out_raw;

    Conf *conf = conf_new();
    conf_set_str(conf, CONF_ssh_rekey_data, "1G");
    conf_set_int(conf, CONF_ssh_rekey_time, 60);
    h->transport = ssh2_transport_new(
        conf, "example.com", 22, "example.com",
        "SSH-2.0-test-client", "SSH-2.0-test-server",
        &h->shgss, &h->stats, make_dummy_ppl(&dummy_higher_vt), NULL);
    conf_free(conf);

    struct ssh2_transport_state *ts =
        container_of(h->transport, struct ssh2_transport_state, ppl);
    ts->got_session_id = true;
    memcpy(ts->session_id, TEST_SESSID, 32);
    ts->session_id_len = 32;
    if (with_bind_info) {
        ts->initial_hostkey_blob = strbuf_dup(PTRLEN_LITERAL(TEST_HOSTKEY));
        ts->initial_kex_sig = strbuf_dup(PTRLEN_LITERAL(TEST_SIG));
    }

    Filename *fn_empty = filename_from_str("");
    h->userauth = ssh2_userauth_new(
        make_dummy_ppl(&dummy_conn_vt),
        "example.com", 22, "example.com",
        fn_empty, fn_empty,
        false, true, false,
        "alice", change_username,
        false, false, false, false, &h->shgss, "");
    filename_free(fn_empty);

    h->ic_in.fn = noop_ic;
    h->ic_in.ctx = h;
    h->ic_out.fn = noop_ic;
    h->ic_out.ctx = h;
    pq_in_init(&h->in_pq);
    h->in_pq.pqb.ic = &h->ic_in;
    pq_out_init(&h->out_pq);
    h->out_pq.pqb.ic = &h->ic_out;

    h->userauth->bpp = h->bpp;
    h->userauth->seat = &h->seat;
    h->interactor.vt = &harness_itr_vt;
    h->userauth->interactor = &h->interactor;
    ssh_ppl_setup_queues(h->userauth, &h->in_pq, &h->out_pq);
    ssh2_userauth_set_transport_layer(h->userauth, h->transport);
}

static void harness_init(UserauthHarness *h, bool with_bind_info)
{
    harness_init_ex(h, with_bind_info, false, &mock_seat_vt);
}

static void harness_free(UserauthHarness *h)
{
    delete_callbacks_for_context(h);
    ssh_ppl_free(h->userauth);
    ssh_ppl_free(h->transport);
    ssh_bpp_free(h->bpp);
    bufchain_clear(&h->in_raw);
    bufchain_clear(&h->out_raw);
    pq_in_clear(&h->in_pq);
    pq_out_clear(&h->out_pq);
}

/* ----------------------------------------------------------------------
 * Helpers & Tests
 */
static void assert_is_session_bind_frame(
    ptrlen frame, ptrlen exp_hostkey, ptrlen exp_sessid, ptrlen exp_sig,
    bool exp_forwarding)
{
    BinarySource src[1];
    BinarySource_BARE_INIT_PL(src, frame);

    uint32_t msglen = get_uint32(src);
    assert(!get_err(src));
    assert(msglen == frame.len - 4);
    assert(get_byte(src) == SSH2_AGENTC_EXTENSION);
    assert(ptrlen_eq_string(get_string(src), "session-bind@openssh.com"));
    assert(ptrlen_eq_ptrlen(get_string(src), exp_hostkey));
    assert(ptrlen_eq_ptrlen(get_string(src), exp_sessid));
    assert(ptrlen_eq_ptrlen(get_string(src), exp_sig));
    assert(get_bool(src) == exp_forwarding);
    assert(!get_err(src));
    assert(get_avail(src) == 0);
}

static void test_build_session_bind(void)
{
    ptrlen hk = PTRLEN_LITERAL(TEST_HOSTKEY);
    ptrlen sid = PTRLEN_LITERAL(TEST_SESSID);
    ptrlen sig = PTRLEN_LITERAL(TEST_SIG);

    strbuf *auth_msg = ssh2_agent_build_session_bind(hk, sid, sig, false);
    assert(auth_msg != NULL);
    assert_is_session_bind_frame(
        ptrlen_from_strbuf(auth_msg), hk, sid, sig, false);
    strbuf_free(auth_msg);

    strbuf *fwd_msg = ssh2_agent_build_session_bind(hk, sid, sig, true);
    assert(fwd_msg != NULL);
    assert_is_session_bind_frame(
        ptrlen_from_strbuf(fwd_msg), hk, sid, sig, true);
    strbuf_free(fwd_msg);

    strbuf *huge_hk = strbuf_new();
    memset(strbuf_append(huge_hk, AGENT_MAX_MSGLEN), 'A', AGENT_MAX_MSGLEN);
    assert(ssh2_agent_build_session_bind(
               ptrlen_from_strbuf(huge_hk), sid, sig, true) == NULL);
    strbuf_free(huge_hk);
}

static Channel *open_bound_channel(SshChannel *sc, LogContext *logctx,
                                   ptrlen hk, ptrlen sid, ptrlen sig)
{
    strbuf *req = ssh2_agent_build_session_bind(hk, sid, sig, true);
    assert(req != NULL);
    Channel *ch = agentf_new_bound(sc, logctx, ptrlen_from_strbuf(req));
    strbuf_free(req);
    return ch;
}

static void test_stream_bind_success(void)
{
    mock_sock_reset(NULL);
    MockSshChannel *msc = mock_sc_new(true);

    ptrlen hk = PTRLEN_LITERAL(TEST_HOSTKEY);
    ptrlen sid = PTRLEN_LITERAL(TEST_SESSID);
    ptrlen sig = PTRLEN_LITERAL(TEST_SIG);

    msc->chan = open_bound_channel(&msc->sc, NULL, hk, sid, sig);
    assert(msc->chan != NULL);
    assert(!mock_sock.closed);
    assert(mock_sock.written->len == 0);
    drain_callbacks();
    size_t bind_len = mock_sock.written->len;
    assert_is_session_bind_frame(
        ptrlen_from_strbuf(mock_sock.written), hk, sid, sig, true);

    /* Remote sends a request while bind reply is still pending */
    const unsigned char req[] = { 0, 0, 0, 1, SSH2_AGENTC_REQUEST_IDENTITIES };
    size_t backpressure = chan_send(msc->chan, false, req, sizeof(req));
    assert(backpressure == sizeof(req));
    assert(mock_sock.written->len == bind_len);

    /* Agent replies with SSH_AGENT_SUCCESS */
    const unsigned char ack[] = { 0, 0, 0, 1, SSH_AGENT_SUCCESS };
    plug_receive(mock_sock.plug, 0, (const char *)ack, sizeof(ack));
    drain_callbacks();

    /* Bind ACK must NOT leak to remote; buffered request must flush */
    assert(msc->received->len == 0);
    assert(!msc->close_initiated);
    assert(msc->unthrottle_calls == 1);
    assert(mock_sock.written->len == bind_len + sizeof(req));
    assert(memcmp(mock_sock.written->u + bind_len, req, sizeof(req)) == 0);

    /* Subsequent traffic flows transparently */
    const unsigned char ans[] = {
        0, 0, 0, 5, SSH2_AGENT_IDENTITIES_ANSWER, 0, 0, 0, 0
    };
    plug_receive(mock_sock.plug, 0, (const char *)ans, sizeof(ans));
    assert(msc->received->len == sizeof(ans));
    assert(memcmp(msc->received->u, ans, sizeof(ans)) == 0);

    mock_sc_free(msc);
}

static void test_stream_bind_legacy_failure(void)
{
    mock_sock_reset(NULL);
    MockSshChannel *msc = mock_sc_new(true);

    msc->chan = open_bound_channel(
        &msc->sc, NULL, PTRLEN_LITERAL(TEST_HOSTKEY),
        PTRLEN_LITERAL(TEST_SESSID), PTRLEN_LITERAL(TEST_SIG));
    assert(msc->chan != NULL);
    drain_callbacks();
    size_t bind_len = mock_sock.written->len;

    const unsigned char req[] = { 0, 0, 0, 1, SSH2_AGENTC_REQUEST_IDENTITIES };
    chan_send(msc->chan, false, req, sizeof(req));

    /* Legacy Pageant returns SSH_AGENT_FAILURE for unknown extension */
    const unsigned char nak[] = { 0, 0, 0, 1, SSH_AGENT_FAILURE };
    plug_receive(mock_sock.plug, 0, (const char *)nak, sizeof(nak));
    drain_callbacks();

    assert(!msc->close_initiated);
    assert(msc->received->len == 0);
    assert(mock_sock.written->len == bind_len + sizeof(req));

    mock_sc_free(msc);
}

static void test_stream_bind_ext_failure(void)
{
    mock_sock_reset(NULL);
    MockSshChannel *msc = mock_sc_new(true);

    msc->chan = open_bound_channel(
        &msc->sc, NULL, PTRLEN_LITERAL(TEST_HOSTKEY),
        PTRLEN_LITERAL(TEST_SESSID), PTRLEN_LITERAL(TEST_SIG));
    assert(msc->chan != NULL);
    drain_callbacks();
    size_t bind_len = mock_sock.written->len;

    const unsigned char req[] = { 0, 0, 0, 1, SSH2_AGENTC_REQUEST_IDENTITIES };
    chan_send(msc->chan, false, req, sizeof(req));

    /* Agent rejects session-bind with SSH_AGENT_EXTENSION_FAILURE */
    const unsigned char ext_fail[] = {
        0, 0, 0, 1, SSH_AGENT_EXTENSION_FAILURE
    };
    plug_receive(mock_sock.plug, 0, (const char *)ext_fail, sizeof(ext_fail));

    assert(msc->close_initiated);
    assert(mock_sock.closed);
    assert(mock_sock.written->len == bind_len);
    assert(msc->received->len == 0);

    mock_sc_free(msc);
}

static void test_stream_bind_edge_cases(void)
{
    /* 1. Fragmented 1-byte receipt + coalesced trailing reply + deferred EOF */
    mock_sock_reset(NULL);
    MockSshChannel *msc = mock_sc_new(true);
    msc->chan = open_bound_channel(
        &msc->sc, NULL, PTRLEN_LITERAL(TEST_HOSTKEY),
        PTRLEN_LITERAL(TEST_SESSID), PTRLEN_LITERAL(TEST_SIG));
    assert(msc->chan != NULL);
    drain_callbacks();

    const unsigned char req[] = { 0, 0, 0, 1, SSH2_AGENTC_REQUEST_IDENTITIES };
    chan_send(msc->chan, false, req, sizeof(req));
    chan_send_eof(msc->chan);
    assert(!mock_sock.eof_written);

    const unsigned char combined[] = {
        0, 0, 0, 1, SSH_AGENT_SUCCESS,
        0, 0, 0, 5, SSH2_AGENT_IDENTITIES_ANSWER, 0, 0, 0, 0
    };
    /* Feed first 4 bytes one by one */
    for (int i = 0; i < 4; i++) {
        plug_receive(mock_sock.plug, 0, (const char *)&combined[i], 1);
        assert(!mock_sock.eof_written);
    }
    /* Feed the ACK byte + coalesced next response */
    plug_receive(mock_sock.plug, 0,
                 (const char *)&combined[4], sizeof(combined) - 4);
    drain_callbacks();
    assert(!msc->close_initiated);
    assert(mock_sock.eof_written);
    assert(msc->received->len == sizeof(combined) - 5);
    assert(memcmp(msc->received->u, combined + 5, sizeof(combined) - 5) == 0);
    mock_sc_free(msc);

    /* 2. Malformed length (0) -> fail closed */
    mock_sock_reset(NULL);
    msc = mock_sc_new(true);
    msc->chan = open_bound_channel(
        &msc->sc, NULL, PTRLEN_LITERAL(TEST_HOSTKEY),
        PTRLEN_LITERAL(TEST_SESSID), PTRLEN_LITERAL(TEST_SIG));
    assert(msc->chan != NULL);
    drain_callbacks();
    const unsigned char zero_len[] = { 0, 0, 0, 0 };
    plug_receive(mock_sock.plug, 0, (const char *)zero_len, sizeof(zero_len));
    assert(msc->close_initiated);
    assert(mock_sock.closed);
    mock_sc_free(msc);

    /* 3. Overlong frame length -> fail closed */
    mock_sock_reset(NULL);
    msc = mock_sc_new(true);
    msc->chan = open_bound_channel(
        &msc->sc, NULL, PTRLEN_LITERAL(TEST_HOSTKEY),
        PTRLEN_LITERAL(TEST_SESSID), PTRLEN_LITERAL(TEST_SIG));
    assert(msc->chan != NULL);
    drain_callbacks();
    unsigned char huge_len[4];
    PUT_32BIT_MSB_FIRST(huge_len, AGENT_MAX_MSGLEN);
    plug_receive(mock_sock.plug, 0, (const char *)huge_len, sizeof(huge_len));
    assert(msc->close_initiated);
    assert(mock_sock.closed);
    mock_sc_free(msc);

    /* 4. Oversized chunk with invalid frame length -> fail closed before body copy */
    mock_sock_reset(NULL);
    msc = mock_sc_new(true);
    msc->chan = open_bound_channel(
        &msc->sc, NULL, PTRLEN_LITERAL(TEST_HOSTKEY),
        PTRLEN_LITERAL(TEST_SESSID), PTRLEN_LITERAL(TEST_SIG));
    assert(msc->chan != NULL);
    drain_callbacks();
    unsigned char bad_chunk[16];
    memset(bad_chunk, 0, sizeof(bad_chunk));
    PUT_32BIT_MSB_FIRST(bad_chunk, AGENT_MAX_MSGLEN);
    bad_chunk[4] = SSH_AGENT_SUCCESS;
    plug_receive(mock_sock.plug, 0,
                 (const char *)bad_chunk, sizeof(bad_chunk));
    assert(msc->close_initiated);
    assert(mock_sock.closed);
    mock_sc_free(msc);

    /* 5. Socket closes while bind reply is pending -> fail closed */
    mock_sock_reset(NULL);
    msc = mock_sc_new(true);
    msc->chan = open_bound_channel(
        &msc->sc, NULL, PTRLEN_LITERAL(TEST_HOSTKEY),
        PTRLEN_LITERAL(TEST_SESSID), PTRLEN_LITERAL(TEST_SIG));
    assert(msc->chan != NULL);
    drain_callbacks();
    plug_closing_normal(mock_sock.plug);
    assert(msc->close_initiated);
    assert(mock_sock.closed);
    mock_sc_free(msc);
}

static void test_agentf_unavailable_stream(void)
{
    mock_sock_reset("no named pipe");
    mock_queries_reset();

    MockSshChannel *msc = mock_sc_new(true);
    msc->chan = open_bound_channel(
        &msc->sc, NULL, PTRLEN_LITERAL(TEST_HOSTKEY),
        PTRLEN_LITERAL(TEST_SESSID), PTRLEN_LITERAL(TEST_SIG));
    assert(msc->chan == NULL);
    assert(mock_sock.closed);
    assert(mock_queries.nqueries == 0);
    assert(!msc->close_initiated);

    mock_sc_free(msc);
    mock_queries_reset();
}

static void test_userauth_legacy_skips_session_bind(void)
{
    mock_sock_reset("no named pipe");
    mock_queries_reset();

    /* Legacy agent_query returns empty identities answer */
    strbuf *empty_ans = strbuf_new_for_agent_query();
    put_byte(empty_ans, SSH2_AGENT_IDENTITIES_ANSWER);
    put_uint32(empty_ans, 0);
    strbuf_finalise_agent_query(empty_ans);
    mock_queries.custom_replies[0] = empty_ans;

    UserauthHarness h;
    harness_init(&h, true);

    ssh_ppl_process_queue(h.userauth);
    drain_callbacks();

    assert(mock_sock.closed);
    /* Must NOT send session-bind over agent_query(); first query must be REQUEST_IDENTITIES */
    assert(mock_queries.nqueries == 1);
    assert(mock_queries.queries[0]->len == 5);
    assert(mock_queries.queries[0]->u[4] == SSH2_AGENTC_REQUEST_IDENTITIES);

    harness_free(&h);
    mock_queries_reset();
}

static void test_userauth_stream_bind_and_reuse(void)
{
    mock_sock_reset(NULL);
    mock_queries_reset();

    UserauthHarness h;
    harness_init(&h, true);

    /* Step 1: userauth connects stream socket and sends session-bind */
    ssh_ppl_process_queue(h.userauth);
    assert(!mock_sock.closed);
    assert(mock_queries.nqueries == 0);
    assert_is_session_bind_frame(
        ptrlen_from_strbuf(mock_sock.written),
        PTRLEN_LITERAL(TEST_HOSTKEY), PTRLEN_LITERAL(TEST_SESSID),
        PTRLEN_LITERAL(TEST_SIG), false);

    size_t bind_len = mock_sock.written->len;

    /* Step 2: deliver SSH_AGENT_SUCCESS and run callbacks -> REQUEST_IDENTITIES on SAME socket */
    const unsigned char ack[] = { 0, 0, 0, 1, SSH_AGENT_SUCCESS };
    plug_receive(mock_sock.plug, 0, (const char *)ack, sizeof(ack));
    drain_callbacks();

    assert(!mock_sock.closed);
    assert(mock_queries.nqueries == 0);
    assert(mock_sock.written->len == bind_len + 5);
    assert(mock_sock.written->u[bind_len + 4] == SSH2_AGENTC_REQUEST_IDENTITIES);

    harness_free(&h);
    mock_queries_reset();
}

static void test_userauth_stream_bind_failures(void)
{
    /* 1. SSH_AGENT_EXTENSION_FAILURE -> closes stream, no REQUEST_IDENTITIES, no agent_query */
    mock_sock_reset(NULL);
    mock_queries_reset();
    UserauthHarness h;
    harness_init(&h, true);
    ssh_ppl_process_queue(h.userauth);
    size_t bind_len = mock_sock.written->len;

    const unsigned char ext_fail[] = {
        0, 0, 0, 1, SSH_AGENT_EXTENSION_FAILURE
    };
    plug_receive(mock_sock.plug, 0, (const char *)ext_fail, sizeof(ext_fail));
    drain_callbacks();

    assert(mock_sock.closed);
    assert(mock_sock.written->len == bind_len);
    assert(mock_queries.nqueries == 0);
    harness_free(&h);

    /* 2. Agent closes socket before replying -> closes stream, no fallback */
    mock_sock_reset(NULL);
    mock_queries_reset();
    harness_init(&h, true);
    ssh_ppl_process_queue(h.userauth);
    bind_len = mock_sock.written->len;

    plug_closing_normal(mock_sock.plug);
    drain_callbacks();

    assert(mock_sock.closed);
    assert(mock_sock.written->len == bind_len);
    assert(mock_queries.nqueries == 0);
    harness_free(&h);

    /* 3. Truncated frame header + EOF -> malformed / no response -> no fallback */
    mock_sock_reset(NULL);
    mock_queries_reset();
    harness_init(&h, true);
    ssh_ppl_process_queue(h.userauth);
    bind_len = mock_sock.written->len;

    const unsigned char trunc_hdr[] = { 0, 0, 0, 100, SSH_AGENT_SUCCESS };
    plug_receive(mock_sock.plug, 0, (const char *)trunc_hdr, sizeof(trunc_hdr));
    plug_closing_normal(mock_sock.plug);
    drain_callbacks();

    assert(mock_sock.closed);
    assert(mock_sock.written->len == bind_len);
    assert(mock_queries.nqueries == 0);
    harness_free(&h);

    mock_queries_reset();
}

static void test_userauth_mid_auth_disconnect_no_fallback(void)
{
    mock_sock_reset(NULL);
    mock_queries_reset();

    UserauthHarness h;
    harness_init(&h, true);

    /* 1. session-bind */
    ssh_ppl_process_queue(h.userauth);
    size_t off = mock_sock.written->len;
    const unsigned char ack[] = { 0, 0, 0, 1, SSH_AGENT_SUCCESS };
    plug_receive(mock_sock.plug, 0, (const char *)ack, sizeof(ack));
    drain_callbacks();

    /* 2. REQUEST_IDENTITIES -> feed 1 Ed25519 key */
    assert(mock_sock.written->len == off + 5);
    assert(mock_sock.written->u[off + 4] == SSH2_AGENTC_REQUEST_IDENTITIES);
    off = mock_sock.written->len;

    strbuf *id_ans = make_identities_answer_1_ed25519();
    plug_receive(mock_sock.plug, 0, id_ans->s, id_ans->len);
    strbuf_free(id_ans);
    drain_callbacks();

    /* userauth has sent SSH2_MSG_USERAUTH_REQUEST ("none") */
    PktOut *pkt = pq_pop(&h.out_pq);
    assert(pkt != NULL && pkt->type == SSH2_MSG_USERAUTH_REQUEST);
    ssh_free_pktout(pkt);

    /* 3. Server rejects "none", advertises "publickey" -> userauth offers key */
    strbuf *fail_pl = strbuf_new();
    put_stringz(fail_pl, "publickey");
    put_bool(fail_pl, false);
    push_pktin(&h, SSH2_MSG_USERAUTH_FAILURE, fail_pl->u, fail_pl->len);
    strbuf_free(fail_pl);

    ssh_ppl_process_queue(h.userauth);
    drain_callbacks();

    pkt = pq_pop(&h.out_pq);
    assert(pkt != NULL && pkt->type == SSH2_MSG_USERAUTH_REQUEST);
    ssh_free_pktout(pkt);

    /* 4. Agent socket dies before PK_OK / SIGN_REQUEST */
    plug_closing_normal(mock_sock.plug);
    assert(mock_sock.closed);

    strbuf *pk_ok_pl = strbuf_new();
    put_stringz(pk_ok_pl, "ssh-ed25519");
    strbuf *kblob = make_ed25519_pubblob();
    put_stringpl(pk_ok_pl, ptrlen_from_strbuf(kblob));
    strbuf_free(kblob);
    push_pktin(&h, SSH2_MSG_USERAUTH_PK_OK, pk_ok_pl->u, pk_ok_pl->len);
    strbuf_free(pk_ok_pl);

    ssh_ppl_process_queue(h.userauth);
    drain_callbacks();

    /* CRITICAL: must NOT fall back to agent_query() or write any more to dead socket */
    assert(mock_queries.nqueries == 0);
    assert(mock_sock.written->len == off);
    assert(pq_pop(&h.out_pq) == NULL);

    harness_free(&h);
    mock_queries_reset();
}

static void test_stream_bind_deferred_send_and_early_free(void)
{
    mock_sock_reset(NULL);
    MockSshChannel *msc = mock_sc_new(true);

    msc->chan = open_bound_channel(
        &msc->sc, NULL, PTRLEN_LITERAL(TEST_HOSTKEY),
        PTRLEN_LITERAL(TEST_SESSID), PTRLEN_LITERAL(TEST_SIG));
    assert(msc->chan != NULL);
    assert(mock_sock.written->len == 0);
    assert(!mock_sock.closed);

    /* Free channel before callback runs: must cancel callback and close socket cleanly */
    mock_sc_free(msc);
    drain_callbacks();

    assert(mock_sock.written->len == 0);
    assert(mock_sock.closed);
}

static void test_userauth_zero_keys_closes_stream(void)
{
    mock_sock_reset(NULL);
    mock_queries_reset();

    UserauthHarness h;
    harness_init(&h, true);

    ssh_ppl_process_queue(h.userauth);
    size_t off = mock_sock.written->len;
    const unsigned char ack[] = { 0, 0, 0, 1, SSH_AGENT_SUCCESS };
    plug_receive(mock_sock.plug, 0, (const char *)ack, sizeof(ack));
    drain_callbacks();

    assert(mock_sock.written->len == off + 5);
    assert(mock_sock.written->u[off + 4] == SSH2_AGENTC_REQUEST_IDENTITIES);

    const unsigned char zero_ans[] = {
        0, 0, 0, 5, SSH2_AGENT_IDENTITIES_ANSWER, 0, 0, 0, 0
    };
    plug_receive(mock_sock.plug, 0, (const char *)zero_ans, sizeof(zero_ans));
    drain_callbacks();

    assert(mock_sock.closed);
    assert(mock_queries.nqueries == 0);

    harness_free(&h);
    mock_queries_reset();
}

static void test_userauth_change_username_keeps_dead_stream(void)
{
    mock_sock_reset(NULL);
    mock_queries_reset();

    UserauthHarness h;
    harness_init_ex(&h, true, true, &mock_prompt_seat_vt);

    /* 1. session-bind */
    ssh_ppl_process_queue(h.userauth);
    size_t off = mock_sock.written->len;
    const unsigned char ack[] = { 0, 0, 0, 1, SSH_AGENT_SUCCESS };
    plug_receive(mock_sock.plug, 0, (const char *)ack, sizeof(ack));
    drain_callbacks();

    /* 2. REQUEST_IDENTITIES -> feed 2 Ed25519 keys */
    assert(mock_sock.written->len == off + 5);
    assert(mock_sock.written->u[off + 4] == SSH2_AGENTC_REQUEST_IDENTITIES);
    off = mock_sock.written->len;

    strbuf *id_ans = make_identities_answer_2_ed25519();
    plug_receive(mock_sock.plug, 0, id_ans->s, id_ans->len);
    strbuf_free(id_ans);
    drain_callbacks();

    PktOut *pkt = pq_pop(&h.out_pq);
    assert(pkt != NULL && pkt->type == SSH2_MSG_USERAUTH_REQUEST);
    ssh_free_pktout(pkt);

    /* 3. Server offers publickey + password -> key #0 offered */
    strbuf *fail_pl = strbuf_new();
    put_stringz(fail_pl, "publickey,password");
    put_bool(fail_pl, false);
    push_pktin(&h, SSH2_MSG_USERAUTH_FAILURE, fail_pl->u, fail_pl->len);
    ssh_ppl_process_queue(h.userauth);
    drain_callbacks();

    pkt = pq_pop(&h.out_pq);
    assert(pkt != NULL && pkt->type == SSH2_MSG_USERAUTH_REQUEST);
    ssh_free_pktout(pkt);

    /* 4. Agent socket dies before PK_OK -> falls back to password auth */
    plug_closing_normal(mock_sock.plug);
    assert(mock_sock.closed);

    strbuf *pk_ok_pl = strbuf_new();
    put_stringz(pk_ok_pl, "ssh-ed25519");
    strbuf *kblob = make_ed25519_pubblob();
    put_stringpl(pk_ok_pl, ptrlen_from_strbuf(kblob));
    strbuf_free(kblob);
    push_pktin(&h, SSH2_MSG_USERAUTH_PK_OK, pk_ok_pl->u, pk_ok_pl->len);
    strbuf_free(pk_ok_pl);

    ssh_ppl_process_queue(h.userauth);
    drain_callbacks();

    /* Userauth sends password packet next */
    pkt = pq_pop(&h.out_pq);
    assert(pkt != NULL && pkt->type == SSH2_MSG_USERAUTH_REQUEST);
    ssh_free_pktout(pkt);

    /* 5. Server rejects password -> change_username restarts outer loop and sends "none" */
    push_pktin(&h, SSH2_MSG_USERAUTH_FAILURE, fail_pl->u, fail_pl->len);
    strbuf_free(fail_pl);
    ssh_ppl_process_queue(h.userauth);
    drain_callbacks();

    pkt = pq_pop(&h.out_pq);
    assert(pkt != NULL && pkt->type == SSH2_MSG_USERAUTH_REQUEST);
    ssh_free_pktout(pkt);

    /* 6. Server rejects "none" with "publickey" -> must NOT retry key #1 on dead stream */
    strbuf *pub_only_pl = strbuf_new();
    put_stringz(pub_only_pl, "publickey");
    put_bool(pub_only_pl, false);
    push_pktin(&h, SSH2_MSG_USERAUTH_FAILURE, pub_only_pl->u, pub_only_pl->len);
    strbuf_free(pub_only_pl);

    ssh_ppl_process_queue(h.userauth);
    drain_callbacks();

    assert(pq_pop(&h.out_pq) == NULL);
    assert(mock_queries.nqueries == 0);
    assert(mock_sock.written->len == off);

    harness_free(&h);
    mock_queries_reset();
}

static void test_stream_bind_reentrant_close_during_flush(void)
{
    mock_sock_reset(NULL);
    MockSshChannel *msc = mock_sc_new(true);

    msc->chan = open_bound_channel(
        &msc->sc, NULL, PTRLEN_LITERAL(TEST_HOSTKEY),
        PTRLEN_LITERAL(TEST_SESSID), PTRLEN_LITERAL(TEST_SIG));
    assert(msc->chan != NULL);
    drain_callbacks();

    unsigned char chunk[700];
    memset(chunk, 'A', sizeof(chunk));
    chan_send(msc->chan, false, chunk, sizeof(chunk));
    chan_send(msc->chan, false, chunk, sizeof(chunk));
    chan_send_eof(msc->chan);

    mock_sock.error_on_write = "sync write error";
    mock_sock.close_on_write_after = 0;

    const unsigned char ack[] = { 0, 0, 0, 1, SSH_AGENT_SUCCESS };
    plug_receive(mock_sock.plug, 0, (const char *)ack, sizeof(ack));
    drain_callbacks();

    assert(msc->close_initiated);
    assert(mock_sock.closed);
    assert(!mock_sock.eof_written);

    mock_sc_free(msc);
}

static void test_stream_bind_pending_buffer_overflow(void)
{
    mock_sock_reset(NULL);
    MockSshChannel *msc = mock_sc_new(true);

    msc->chan = open_bound_channel(
        &msc->sc, NULL, PTRLEN_LITERAL(TEST_HOSTKEY),
        PTRLEN_LITERAL(TEST_SESSID), PTRLEN_LITERAL(TEST_SIG));
    assert(msc->chan != NULL);
    drain_callbacks();

    strbuf *big = strbuf_new();
    memset(strbuf_append(big, AGENT_MAX_MSGLEN), 'B', AGENT_MAX_MSGLEN);
    chan_send(msc->chan, false, big->s, big->len);
    assert(!msc->close_initiated);

    const unsigned char extra = 'X';
    chan_send(msc->chan, false, &extra, 1);
    assert(msc->close_initiated);
    assert(mock_sock.closed);

    strbuf_free(big);
    mock_sc_free(msc);
}

static void test_stream_bind_malformed_reply_len(void)
{
    const unsigned char codes[] = { SSH_AGENT_SUCCESS, SSH_AGENT_FAILURE };
    for (size_t i = 0; i < lenof(codes); i++) {
        mock_sock_reset(NULL);
        MockSshChannel *msc = mock_sc_new(true);
        msc->chan = open_bound_channel(
            &msc->sc, NULL, PTRLEN_LITERAL(TEST_HOSTKEY),
            PTRLEN_LITERAL(TEST_SESSID), PTRLEN_LITERAL(TEST_SIG));
        assert(msc->chan != NULL);
        drain_callbacks();

        const unsigned char bad_reply[] = { 0, 0, 0, 2, codes[i], 0x42 };
        plug_receive(mock_sock.plug, 0,
                     (const char *)bad_reply, sizeof(bad_reply));
        drain_callbacks();

        assert(msc->close_initiated);
        assert(mock_sock.closed);
        mock_sc_free(msc);
    }
}

static void test_stream_bind_done_error_closes_socket(void)
{
    mock_sock_reset(NULL);
    MockSshChannel *msc = mock_sc_new(true);

    msc->chan = open_bound_channel(
        &msc->sc, NULL, PTRLEN_LITERAL(TEST_HOSTKEY),
        PTRLEN_LITERAL(TEST_SESSID), PTRLEN_LITERAL(TEST_SIG));
    assert(msc->chan != NULL);
    drain_callbacks();

    const unsigned char ack[] = { 0, 0, 0, 1, SSH_AGENT_SUCCESS };
    plug_receive(mock_sock.plug, 0, (const char *)ack, sizeof(ack));
    drain_callbacks();
    assert(!msc->close_initiated);

    plug_closing_error(mock_sock.plug, "agent died");
    assert(msc->close_initiated);
    assert(mock_sock.closed);

    mock_sc_free(msc);
}

static void test_userauth_strict_receive_and_malformed_len(void)
{
    /* (a) session-bind reply with msglen == 2 -> fail closed */
    mock_sock_reset(NULL);
    mock_queries_reset();
    UserauthHarness h;
    harness_init(&h, true);
    ssh_ppl_process_queue(h.userauth);
    size_t bind_len = mock_sock.written->len;

    const unsigned char bad_len[] = { 0, 0, 0, 2, SSH_AGENT_SUCCESS, 0x99 };
    plug_receive(mock_sock.plug, 0, (const char *)bad_len, sizeof(bad_len));
    drain_callbacks();
    assert(mock_sock.closed);
    assert(mock_sock.written->len == bind_len);
    assert(mock_queries.nqueries == 0);
    harness_free(&h);

    /* (b) session-bind reply with trailing bytes -> fail closed */
    mock_sock_reset(NULL);
    mock_queries_reset();
    harness_init(&h, true);
    ssh_ppl_process_queue(h.userauth);
    bind_len = mock_sock.written->len;

    const unsigned char trailing[] = {
        0, 0, 0, 1, SSH_AGENT_SUCCESS, 0x00, 0x00, 0x00
    };
    plug_receive(mock_sock.plug, 0, (const char *)trailing, sizeof(trailing));
    drain_callbacks();
    assert(mock_sock.closed);
    assert(mock_sock.written->len == bind_len);
    assert(mock_queries.nqueries == 0);
    harness_free(&h);

    /* (c) unsolicited data when no query pending -> close stream */
    mock_sock_reset(NULL);
    mock_queries_reset();
    harness_init(&h, true);
    ssh_ppl_process_queue(h.userauth);
    const unsigned char ack[] = { 0, 0, 0, 1, SSH_AGENT_SUCCESS };
    plug_receive(mock_sock.plug, 0, (const char *)ack, sizeof(ack));
    drain_callbacks();

    strbuf *id_ans = make_identities_answer_1_ed25519();
    plug_receive(mock_sock.plug, 0, id_ans->s, id_ans->len);
    strbuf_free(id_ans);
    drain_callbacks();
    size_t off = mock_sock.written->len;

    /* Idle state: feed unsolicited bytes -> must close stream */
    const unsigned char noise[] = { 0, 0, 0, 1, SSH_AGENT_FAILURE };
    plug_receive(mock_sock.plug, 0, (const char *)noise, sizeof(noise));
    assert(mock_sock.closed);

    /* Next auth step must fail closed without falling back to agent_query */
    PktOut *pkt = pq_pop(&h.out_pq);
    assert(pkt != NULL && pkt->type == SSH2_MSG_USERAUTH_REQUEST);
    ssh_free_pktout(pkt);

    strbuf *fail_pl = strbuf_new();
    put_stringz(fail_pl, "publickey");
    put_bool(fail_pl, false);
    push_pktin(&h, SSH2_MSG_USERAUTH_FAILURE, fail_pl->u, fail_pl->len);
    strbuf_free(fail_pl);
    ssh_ppl_process_queue(h.userauth);
    drain_callbacks();

    assert(pq_pop(&h.out_pq) == NULL);
    assert(mock_queries.nqueries == 0);
    assert(mock_sock.written->len == off);

    harness_free(&h);
    mock_queries_reset();
}

int main(void)
{
    testrandom_init();
    testrandom_seed("test_session_bind");

    test_build_session_bind();
    test_stream_bind_success();
    test_stream_bind_legacy_failure();
    test_stream_bind_ext_failure();
    test_stream_bind_edge_cases();
    test_stream_bind_deferred_send_and_early_free();
    test_stream_bind_reentrant_close_during_flush();
    test_stream_bind_pending_buffer_overflow();
    test_stream_bind_malformed_reply_len();
    test_stream_bind_done_error_closes_socket();
    test_agentf_unavailable_stream();
    test_userauth_legacy_skips_session_bind();
    test_userauth_stream_bind_and_reuse();
    test_userauth_stream_bind_failures();
    test_userauth_zero_keys_closes_stream();
    test_userauth_mid_auth_disconnect_no_fallback();
    test_userauth_change_username_keeps_dead_stream();
    test_userauth_strict_receive_and_malformed_len();

    if (mock_sock.written)
        strbuf_free(mock_sock.written);

    testrandom_cleanup();
    printf("All session-bind tests passed\n");
    return 0;
}
