/*
 * SSH agent forwarding.
 */

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

#include "putty.h"
#include "ssh.h"
#include "pageant.h"
#include "channel.h"

typedef struct agentf {
    SshChannel *c;
    bufchain inbuffer;
    agent_pending_query *pending;
    bool input_wanted;
    bool rcvd_eof;

    Channel chan;
} agentf;

static void agentf_got_response(agentf *af, void *reply, int replylen)
{
    af->pending = NULL;

    if (!reply) {
        /* The real agent didn't send any kind of reply at all for
         * some reason, so fake an SSH_AGENT_FAILURE. */
        reply = "\0\0\0\1\5";
        replylen = 5;
    }

    sshfwd_write(af->c, reply, replylen);
}

static void agentf_callback(void *vctx, void *reply, int replylen);

static void agentf_try_forward(agentf *af)
{
    size_t datalen, length;
    strbuf *message;
    unsigned char msglen[4];
    void *reply;
    int replylen;

    /*
     * Don't try to parallelise agent requests. Wait for each one to
     * return before attempting the next.
     */
    if (af->pending)
        return;

    /*
     * If the outgoing side of the channel connection is currently
     * throttled, don't submit any new forwarded requests to the real
     * agent. This causes the input side of the agent forwarding not
     * to be emptied, exerting the required back-pressure on the
     * remote client, and encouraging it to read our responses before
     * sending too many more requests.
     */
    if (!af->input_wanted)
        return;

    while (1) {
        /*
         * Try to extract a complete message from the input buffer.
         */
        datalen = bufchain_size(&af->inbuffer);
        if (datalen < 4)
            break;         /* not even a length field available yet */

        bufchain_fetch(&af->inbuffer, msglen, 4);
        length = GET_32BIT_MSB_FIRST(msglen);

        if (length > AGENT_MAX_MSGLEN-4) {
            /*
             * If the remote has sent a message that's just _too_
             * long, we should reject it in advance of seeing the rest
             * of the incoming message, and also close the connection
             * for good measure (which avoids us having to faff about
             * with carefully ignoring just the right number of bytes
             * from the overlong message).
             */
            agentf_got_response(af, NULL, 0);
            sshfwd_write_eof(af->c);
            return;
        }

        if (length > datalen - 4)
            break;          /* a whole message is not yet available */

        bufchain_consume(&af->inbuffer, 4);

        message = strbuf_new_for_agent_query();
        bufchain_fetch_consume(
            &af->inbuffer, strbuf_append(message, length), length);
        af->pending = agent_query(
            message, &reply, &replylen, agentf_callback, af);
        strbuf_free(message);

        if (af->pending)
            return;   /* agent_query promised to reply in due course */

        /*
         * If the agent gave us an answer immediately, pass it
         * straight on and go round this loop again.
         */
        agentf_got_response(af, reply, replylen);
        sfree(reply);
    }

    /*
     * If we get here (i.e. we left the above while loop via 'break'
     * rather than 'return'), that means we've determined that the
     * input buffer for the agent forwarding connection doesn't
     * contain a complete request.
     *
     * So if there's potentially more data to come, we can return now,
     * and wait for the remote client to send it. But if the remote
     * has sent EOF, it would be a mistake to do that, because we'd be
     * waiting a long time. So this is the moment to check for EOF,
     * and respond appropriately.
     */
    if (af->rcvd_eof)
        sshfwd_write_eof(af->c);
}

static void agentf_callback(void *vctx, void *reply, int replylen)
{
    agentf *af = (agentf *)vctx;

    agentf_got_response(af, reply, replylen);
    sfree(reply);

    /*
     * Now try to extract and send further messages from the channel's
     * input-side buffer.
     */
    agentf_try_forward(af);
}

static void agentf_free(Channel *chan);
static size_t agentf_send(Channel *chan, bool is_stderr, const void *, size_t);
static void agentf_send_eof(Channel *chan);
static char *agentf_log_close_msg(Channel *chan);
static void agentf_set_input_wanted(Channel *chan, bool wanted);

static const ChannelVtable agentf_channelvt = {
    .free = agentf_free,
    .open_confirmation = chan_remotely_opened_confirmation,
    .open_failed = chan_remotely_opened_failure,
    .send = agentf_send,
    .send_eof = agentf_send_eof,
    .set_input_wanted = agentf_set_input_wanted,
    .log_close_msg = agentf_log_close_msg,
    .want_close = chan_default_want_close,
    .rcvd_exit_status = chan_no_exit_status,
    .rcvd_exit_signal = chan_no_exit_signal,
    .rcvd_exit_signal_numeric = chan_no_exit_signal_numeric,
    .run_shell = chan_no_run_shell,
    .run_command = chan_no_run_command,
    .run_subsystem = chan_no_run_subsystem,
    .enable_x11_forwarding = chan_no_enable_x11_forwarding,
    .enable_agent_forwarding = chan_no_enable_agent_forwarding,
    .allocate_pty = chan_no_allocate_pty,
    .set_env = chan_no_set_env,
    .send_break = chan_no_send_break,
    .send_signal = chan_no_send_signal,
    .change_window_size = chan_no_change_window_size,
    .request_response = chan_no_request_response,
};

Channel *agentf_new(SshChannel *c)
{
    agentf *af = snew(agentf);
    af->c = c;
    af->chan.vt = &agentf_channelvt;
    af->chan.initial_fixed_window_size = 0;
    af->rcvd_eof = false;
    bufchain_init(&af->inbuffer);
    af->pending = NULL;
    af->input_wanted = true;
    return &af->chan;
}

static void agentf_free(Channel *chan)
{
    assert(chan->vt == &agentf_channelvt);
    agentf *af = container_of(chan, agentf, chan);

    if (af->pending)
        agent_cancel_query(af->pending);
    bufchain_clear(&af->inbuffer);
    sfree(af);
}

static size_t agentf_send(Channel *chan, bool is_stderr,
                          const void *data, size_t length)
{
    assert(chan->vt == &agentf_channelvt);
    agentf *af = container_of(chan, agentf, chan);
    bufchain_add(&af->inbuffer, data, length);
    agentf_try_forward(af);

    /*
     * We exert back-pressure on an agent forwarding client if and
     * only if we're waiting for the response to an asynchronous agent
     * request. This prevents the client running out of window while
     * receiving the _first_ message, but means that if any message
     * takes time to process, the client will be discouraged from
     * sending an endless stream of further ones after it.
     */
    return (af->pending ? bufchain_size(&af->inbuffer) : 0);
}

static void agentf_send_eof(Channel *chan)
{
    assert(chan->vt == &agentf_channelvt);
    agentf *af = container_of(chan, agentf, chan);

    af->rcvd_eof = true;

    /* Call try_forward, which will respond to the EOF now if
     * appropriate, or wait until the queue of outstanding requests is
     * dealt with if not. */
    agentf_try_forward(af);
}

static char *agentf_log_close_msg(Channel *chan)
{
    return dupstr("Agent-forwarding connection closed");
}

static void agentf_set_input_wanted(Channel *chan, bool wanted)
{
    assert(chan->vt == &agentf_channelvt);
    agentf *af = container_of(chan, agentf, chan);

    af->input_wanted = wanted;

    /* Agent forwarding channels are buffer-managed by not asking the
     * agent questions if the SSH channel isn't accepting input. So if
     * it's started again, we should ask a question if we have one
     * pending.. */
    if (wanted)
        agentf_try_forward(af);
}

#ifdef PUTTY_CAC
/* ----------------------------------------------------------------------
 * Stream-only agent forwarding channel that prepends OpenSSH
 * session-bind@openssh.com before forwarding traffic transparently.
 */

typedef enum {
    AFB_PENDING = 0,
    AFB_DONE,
    AFB_FAILED
} AgentfBoundState;

typedef struct agentf_bound {
    SshChannel *c;
    LogContext *logctx;
    Socket *s;
    Plug plug;
    bufchain inbuffer;
    strbuf *bind_reply;
    strbuf *bind_req;
    AgentfBoundState state;
    bool input_wanted;
    bool rcvd_eof;

    Channel chan;
} agentf_bound;

/*
 * Close the channel due to a session-bind failure. Callers must not
 * dereference 'afb' after this returns because sshfwd_initiate_close()
 * may free the channel synchronously.
 */
static void agentf_bound_fail_close(agentf_bound *afb, const char *reason)
{
    delete_callbacks_for_context(afb);
    afb->state = AFB_FAILED;
    if (afb->s) {
        sk_close(afb->s);
        afb->s = NULL;
    }
    if (afb->bind_reply) {
        strbuf_free(afb->bind_reply);
        afb->bind_reply = NULL;
    }
    if (afb->bind_req) {
        strbuf_free(afb->bind_req);
        afb->bind_req = NULL;
    }
    sshfwd_initiate_close(afb->c, reason);
}

static void agentf_bound_flush_cb(void *vctx);

static void agentf_bound_plug_closing(Plug *plug, PlugCloseType type,
                                      const char *error_msg)
{
    agentf_bound *afb = container_of(plug, agentf_bound, plug);

    if (afb->state == AFB_FAILED)
        return;

    if (afb->state == AFB_PENDING) {
        logeventf(afb->logctx,
                  "Agent closed connection during session-bind%s%s",
                  error_msg ? ": " : "", error_msg ? error_msg : "");
        agentf_bound_fail_close(
            afb, error_msg ? error_msg :
            "Agent closed connection during session-bind");
        return;
    }

    if (type != PLUGCLOSE_NORMAL) {
        agentf_bound_fail_close(afb, error_msg);
    } else {
        sshfwd_write_eof(afb->c);
    }
}

static void agentf_bound_plug_receive(Plug *plug, int urgent,
                                      const char *data, size_t len)
{
    agentf_bound *afb = container_of(plug, agentf_bound, plug);

    if (len == 0 || afb->state == AFB_FAILED)
        return;

    if (afb->state == AFB_DONE) {
        sshfwd_write(afb->c, data, len);
        return;
    }

    assert(afb->state == AFB_PENDING);
    if (afb->bind_reply->len < 4) {
        size_t need = 4 - afb->bind_reply->len;
        size_t take = len < need ? len : need;
        put_data(afb->bind_reply, data, take);
        data += take;
        len -= take;
        if (afb->bind_reply->len < 4)
            return;
    }

    uint32_t msglen = GET_32BIT_MSB_FIRST(afb->bind_reply->u);
    if (msglen == 0 || msglen > AGENT_MAX_MSGLEN - 4) {
        logevent(afb->logctx,
                 "Agent returned malformed session-bind@openssh.com frame "
                 "length; closing channel");
        agentf_bound_fail_close(afb, "Agent session-bind protocol error");
        return;
    }

    size_t frame_len = 4 + (size_t)msglen;
    if (afb->bind_reply->len < frame_len) {
        size_t need = frame_len - afb->bind_reply->len;
        size_t take = len < need ? len : need;
        put_data(afb->bind_reply, data, take);
        data += take;
        len -= take;
        if (afb->bind_reply->len < frame_len)
            return;
    }

    unsigned char reply_type = afb->bind_reply->u[4];
    if (reply_type != SSH_AGENT_SUCCESS && reply_type != SSH_AGENT_FAILURE) {
        logeventf(afb->logctx,
                  "Agent rejected session-bind@openssh.com on forwarded "
                  "channel (code %u); closing channel",
                  (unsigned)reply_type);
        agentf_bound_fail_close(afb, "Agent rejected session-bind");
        return;
    }
    if (msglen != 1) {
        logeventf(afb->logctx,
                  "Agent returned malformed session-bind@openssh.com "
                  "reply length (%u); closing channel",
                  (unsigned)msglen);
        agentf_bound_fail_close(afb, "Agent session-bind protocol error");
        return;
    }

    if (reply_type == SSH_AGENT_SUCCESS) {
        logevent(afb->logctx,
                 "Bound forwarded SSH agent channel to host key");
    } else {
        logevent(afb->logctx,
                 "Agent does not support session-bind@openssh.com on "
                 "forwarded channel; continuing");
    }

    afb->state = AFB_DONE;
    strbuf_free(afb->bind_reply);
    afb->bind_reply = NULL;

    queue_toplevel_callback(agentf_bound_flush_cb, afb);

    if (len > 0)
        sshfwd_write(afb->c, data, len);
}

static void agentf_bound_plug_sent(Plug *plug, size_t bufsize)
{
    agentf_bound *afb = container_of(plug, agentf_bound, plug);

    if (afb->state == AFB_DONE && bufchain_size(&afb->inbuffer) == 0)
        sshfwd_unthrottle(afb->c, bufsize);
}

static const PlugVtable agentf_bound_plugvt = {
    .log = nullplug_log,
    .closing = agentf_bound_plug_closing,
    .receive = agentf_bound_plug_receive,
    .sent = agentf_bound_plug_sent,
};

static const ChannelVtable agentf_bound_channelvt;

static void agentf_bound_free(Channel *chan)
{
    assert(chan->vt == &agentf_bound_channelvt);
    agentf_bound *afb = container_of(chan, agentf_bound, chan);

    delete_callbacks_for_context(afb);
    if (afb->s)
        sk_close(afb->s);
    if (afb->bind_reply)
        strbuf_free(afb->bind_reply);
    if (afb->bind_req)
        strbuf_free(afb->bind_req);
    bufchain_clear(&afb->inbuffer);
    sfree(afb);
}

static void agentf_bound_flush_cb(void *vctx)
{
    agentf_bound *afb = (agentf_bound *)vctx;

    if (afb->state != AFB_DONE || !afb->s)
        return;

    if (bufchain_size(&afb->inbuffer) > 0) {
        ptrlen chunk = bufchain_prefix(&afb->inbuffer);
        strbuf *copy = strbuf_dup(chunk);
        bufchain_consume(&afb->inbuffer, chunk.len);
        queue_toplevel_callback(agentf_bound_flush_cb, afb);
        sk_write(afb->s, copy->s, copy->len);
        strbuf_free(copy);
        return;
    }

    if (afb->rcvd_eof) {
        afb->rcvd_eof = false;
        queue_toplevel_callback(agentf_bound_flush_cb, afb);
        sk_write_eof(afb->s);
        return;
    }

    if (!afb->input_wanted && afb->s)
        sk_set_frozen(afb->s, true);
    sshfwd_unthrottle(afb->c, 0);
}

static size_t agentf_bound_send(Channel *chan, bool is_stderr,
                                const void *data, size_t length)
{
    assert(chan->vt == &agentf_bound_channelvt);
    agentf_bound *afb = container_of(chan, agentf_bound, chan);

    if (afb->state == AFB_FAILED)
        return 0;
    if (afb->state == AFB_PENDING || bufchain_size(&afb->inbuffer) > 0) {
        if (afb->state == AFB_PENDING &&
            (length > AGENT_MAX_MSGLEN ||
             bufchain_size(&afb->inbuffer) > AGENT_MAX_MSGLEN - length)) {
            logevent(afb->logctx,
                     "Forwarded agent data exceeded buffer limit during "
                     "session-bind; closing channel");
            agentf_bound_fail_close(afb, "Agent forwarding buffer overflow");
            return 0;
        }
        bufchain_add(&afb->inbuffer, data, length);
        return bufchain_size(&afb->inbuffer);
    }
    return afb->s ? sk_write(afb->s, data, length) : 0;
}

static void agentf_bound_send_eof(Channel *chan)
{
    assert(chan->vt == &agentf_bound_channelvt);
    agentf_bound *afb = container_of(chan, agentf_bound, chan);

    if (afb->state == AFB_FAILED)
        return;
    if (afb->state == AFB_DONE && afb->s &&
        bufchain_size(&afb->inbuffer) == 0) {
        sk_write_eof(afb->s);
        return;
    }
    afb->rcvd_eof = true;
}

static void agentf_bound_set_input_wanted(Channel *chan, bool wanted)
{
    assert(chan->vt == &agentf_bound_channelvt);
    agentf_bound *afb = container_of(chan, agentf_bound, chan);

    afb->input_wanted = wanted;
    if (afb->state == AFB_DONE && afb->s)
        sk_set_frozen(afb->s, !wanted);
}

static char *agentf_bound_log_close_msg(Channel *chan)
{
    return dupstr("Agent-forwarding connection closed");
}

static const ChannelVtable agentf_bound_channelvt = {
    .free = agentf_bound_free,
    .open_confirmation = chan_remotely_opened_confirmation,
    .open_failed = chan_remotely_opened_failure,
    .send = agentf_bound_send,
    .send_eof = agentf_bound_send_eof,
    .set_input_wanted = agentf_bound_set_input_wanted,
    .log_close_msg = agentf_bound_log_close_msg,
    .want_close = chan_default_want_close,
    .rcvd_exit_status = chan_no_exit_status,
    .rcvd_exit_signal = chan_no_exit_signal,
    .rcvd_exit_signal_numeric = chan_no_exit_signal_numeric,
    .run_shell = chan_no_run_shell,
    .run_command = chan_no_run_command,
    .run_subsystem = chan_no_run_subsystem,
    .enable_x11_forwarding = chan_no_enable_x11_forwarding,
    .enable_agent_forwarding = chan_no_enable_agent_forwarding,
    .allocate_pty = chan_no_allocate_pty,
    .set_env = chan_no_set_env,
    .send_break = chan_no_send_break,
    .send_signal = chan_no_send_signal,
    .change_window_size = chan_no_change_window_size,
    .request_response = chan_no_request_response,
};

static void agentf_bound_send_bind_cb(void *vctx)
{
    agentf_bound *afb = (agentf_bound *)vctx;

    if (afb->state != AFB_PENDING || !afb->bind_req || !afb->s)
        return;

    strbuf *req = afb->bind_req;
    afb->bind_req = NULL;
    sk_write(afb->s, req->s, req->len);
    strbuf_free(req);
}

Channel *agentf_new_bound(
    SshChannel *c, LogContext *logctx, ptrlen bind_req)
{
    assert(bind_req.len >= 5 && bind_req.len <= AGENT_MAX_MSGLEN);

    agentf_bound *afb = snew(agentf_bound);
    memset(afb, 0, sizeof(*afb));
    afb->plug.vt = &agentf_bound_plugvt;

    Socket *skt = agent_connect(&afb->plug);
    const char *err = sk_socket_error(skt);
    if (err) {
        logeventf(logctx,
                  "Unable to open stream connection to agent (%s); "
                  "refusing agent forwarding", err);
        sk_close(skt);
        sfree(afb);
        return NULL;
    }

    afb->c = c;
    afb->logctx = logctx;
    afb->s = skt;
    afb->state = AFB_PENDING;
    afb->bind_reply = strbuf_new();
    afb->bind_req = strbuf_dup(bind_req);
    bufchain_init(&afb->inbuffer);
    afb->input_wanted = true;
    afb->chan.vt = &agentf_bound_channelvt;
    afb->chan.initial_fixed_window_size = 0;

    queue_toplevel_callback(agentf_bound_send_bind_cb, afb);
    return &afb->chan;
}
#endif
