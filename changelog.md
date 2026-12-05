# Changelog (`feat/session-bind`)

## Overview
Implemented client-side support for the OpenSSH `session-bind@openssh.com` SSH agent protocol extension in the SSH-2 client layer (`sshclient`) on the `feat/session-bind` branch based on `upstream-master` (`85786e6`).

## Changes
- **KEX / transport / connection layer piping**:
  - `code/ssh/transport2.h`, `code/ssh/kex2-client.c`, `code/ssh/transport2.c`, `code/ssh/ppl.h`: Captured immutable `initial_hostkey_blob` (`ssh_key_public_blob(s->hkey, ...)`) and `initial_kex_sig` (`strbuf_dup(s->sigdata)`) immediately after `ssh_key_verify()` succeeds on the initial non-GSSAPI key exchange, freed them in `ssh2_transport_free()`, and exposed `ssh2_transport_get_session_bind_info()`.
  - `code/ssh/connection2.h`, `code/ssh/connection2.c`, `code/ssh/ssh.c`: Added `transport_layer` wiring via `ssh2_connection_set_transport_layer()` so agent forwarding channels can access initial KEX binding material even when `ssh_no_userauth` is enabled.
- **Shared extension builder & userauth sending**:
  - `code/ssh.h`, `code/ssh/common.c`: Defined `SSH_AGENT_SESSION_BIND_EXT` (`"session-bind@openssh.com"`) and `ssh2_agent_build_session_bind()`.
  - `code/ssh/userauth2-client.c`: Sent `session-bind@openssh.com` (`is_forwarding = false`) prior to `list-extended` and `SSH2_AGENTC_REQUEST_IDENTITIES`; handled `SSH_AGENT_SUCCESS` (`6`) and legacy `SSH_AGENT_FAILURE` (`5`) with fallback continuation, and failed closed (disabling agent authentication) on `SSH_AGENT_EXTENSION_FAILURE` (`28`) or unexpected rejection codes.
- **Agent forwarding channel support**:
  - `code/ssh/agentf.c`, `code/ssh/connection2-client.c`: Added `agentf_new_bound()` supporting both named-pipe stream forwarding (`agent_connect()`) and `agent_query()` fallback, injecting `session-bind@openssh.com` (`is_forwarding = true`) first, buffering incoming remote requests under back-pressure until the bind reply is consumed, and failing closed (`sshfwd_initiate_close()`) on `SSH_AGENT_EXTENSION_FAILURE`, malformed frames, or pre-bind socket closure. Preserved `agentf_new()` unchanged for SSH-1 and `sshserver` compatibility.
- **Unit tests & verification**:
  - `code/test/test_session_bind.c`, `code/CMakeLists.txt`: Added `test_session_bind` covering wire encoding, stream/fallback binding state machines, fragmented/coalesced replies, deferred EOF, and fail-closed rejection paths; verified `test_session_bind`, `test_bpp`, `test_conf`, `plink`, `pscp`, `psftp`, `putty`, `sshserver` builds and Oracle Linux 10 (`OpenSSH_9.9p1`) E2E tests.
- **Persistent SSH agent connection during userauth**:
  - `code/ssh/userauth2-client.c`: Kept a single `agent_connect()` stream socket across `session-bind@openssh.com`, `list-extended`, `SSH2_AGENTC_REQUEST_IDENTITIES`, and `SSH2_AGENTC_SIGN_REQUEST` for full compatibility with connection-scoped OpenSSH `ssh-agent` implementations, automatically falling back to `agent_query()` on `WM_COPYDATA`-only or disconnecting legacy agents and closing the socket cleanly on completion, rejection, or `ssh2_userauth_free()`; verified with OL10 (`OpenSSH_9.9p1`) `conn-strict` and `drop-on-bind` E2E tests.
