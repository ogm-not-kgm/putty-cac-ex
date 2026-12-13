# Changelog (`master` / `mod-ranvis`)

## Overview
Integrated the `ranvis-puty` (`ranvis2` branch, `a3cce3a4..17868b58`) extension patches into `putty-cac` (PuTTY 0.85 base / `e950433`).

## Changes
- **Integration of `ranvis-puty` (`ranvis2`) features**:
  - ISO-2022 encoding and auto-detection support (`utils/iso2022.c`, `utils/iso2022.h`, `utils/iso2022_wc.c`, `stubs/no-iso2022.c`)
  - Localization (`windows/winl10n.c`, `windows/winl10n.h`, `windows/lang/0411/*.lng`, `stubs/nol10n.c`)
  - INI file configuration storage (`windows/ini.c`, `windows/ini.h`, `windows/putty_sample.ini`, `stubs/no-ini.c`)
  - Wallpaper, window transparency, and window/UI extensions (`windows/winwallp.c`, `windows/winwallp.h`, `windows/wtrans.c`, `windows/wtrans.h`, `windows/controls-lazy.h`, `windows/config-sample-text.h`)
  - SFTP bandwidth limiting (`ssh/xferlimit.c`, `ssh/xferlimit.h`), IME-state cursor color settings, confirmation dialogs, and font/UI improvements.
- **PuTTY-CAC compatibility & merge adjustments**:
  - Resolved conflicts in `CMakeLists.txt`, `windows/CMakeLists.txt`, `LICENCE`, `settings.c`, `utils/buildinfo.c`, `windows/installer.wxs`, `windows/pageant.c`, and `windows/pageant.rc` so `#ifdef PUTTY_CAC` (CAC/CAPI/PKCS/FIDO/PuTTYtab, etc.) coexists with `ranvis-puty` extensions.
- **C++ / Win32 compatibility fixes**:
  - `code/windows/utils/get_module_filename.c`: Implemented `safeGetModuleFileNameW` declared in `platform.h`.
  - `code/putty.h`: Renamed parameter `this` to `data` in `iso2022_*` prototypes to avoid C++ keyword collision.
  - `code/windows/tab/terminaltext.h`: Pre-included `<commdlg.h>` and `#undef`'d Win32/CRT redefinition macros (`GetModuleFileName*`, `CreateWindowEx*`, `MessageBoxA`, `sprintf`, etc.) after `platform.h` to stay compatible with `puttytab`'s non-`utils` link configuration.
- **Build configuration & history**:
  - Excluded `puttyimp.exe` from the build due to `cbor.lib` LTCG version mismatch (recorded in `.agent_history.md`).

## `0.85.3+rv20260820.p1` (2026-11-18)
- **TSF (Text Services Framework) IME support & inline preedit**:
  - Added `code/windows/tsf.h` and `code/windows/tsf.cpp`, implementing TSF text store, keystroke filtering, and candidate window positioning via `TsfHostCallbacks` (switched `CMakeLists.txt` to `LANGUAGES C CXX`, added `tsf` OBJECT library to `windows/CMakeLists.txt`, and added the `UseTSF` option with Japanese translation).
  - `code/putty.h`, `code/terminal/terminal.c`: Added `ATTR_PREEDIT_DOT` / `ATTR_PREEDIT_SOLID` / `ATTR_PREEDIT_TARGET` and `term_set_preedit_text_w()`, and fixed empty preedit and right-edge `UCSWIDE` boundary handling in `do_paint()`.
  - `code/windows/win-gui-seat.h`, `code/windows/window.c`: Added `WinGuiSeat::tsf`, `tsf_host_*` callbacks/message handlers, and GDI inline preedit underline rendering (dotted/solid/thick) in `do_text_internal()`.
  - `code/test/test_terminal.c`: Added `test_preedit` unit test and mock implementations.
- **IME / Localization / High-DPI improvements**:
  - `code/windows/window.c`: Preserved upper scan code bits (`~(LPARAM)0x2000`) and populated `GetMessageTime()` / `GetMessagePos()` on `VK_PROCESSKEY` / `VK_PACKET` re-dispatch, unified surrogate pair handling, and fixed bounds/length calculation in `wndproc_document_feed()`.
  - `code/windows/winl10n.c`: Added `find_lng_for_name()` to fall back to `appname` (e.g., `PuTTY.lng`) when the executable is renamed.
  - `code/windows/controls.c`: Updated `ChooseFont` DPI detection to use `GetDpiForWindow` / `GetDpiForSystem`.
- **Documentation & Licensing (`README.md`, `README.ja.md`, `code/LICENCE`)**:
  - Added `README.ja.md` and updated `README.md` for PuTTY CAC Ex (`mod-ranvis` / `mod-d2ddw` branch structure, licensing, prerequisites, and build instructions).
  - Updated `code/LICENCE` with `Hironori OGUMA`.
- **Version update (`0.85.3+rv20260820.p1`)**:
  - `code/version.h`: Updated `TEXTVER` to `Release 0.85.3+rv20260820.p1` and `BINARY_VERSION` to `0,85,3,1`, while keeping `SSHVER` as `-Release-0.85-3` (matching upstream PuTTY CAC).

## `0.85.3+rv20260820.p2` (2026-11-21)
- **Merged upstream (`NoMoreFood/putty-cac`) updates (`45ca036..85786e6`, 2026-11-17–11-19)**:
  - **Certificates / FIDO2 / PKCS#11 / CAPI / SSH auth**:
    - Updated `code/contrib/libfido2/lib/*/cbor.lib` and fixed `puttyimp` builds, UAC manifest embedding (`code/windows/puttyimp.rc`), and platform-specific MSI component GUIDs (`code/windows/installer.wxs`).
    - Fixed FIDO2 credential cache synchronization, deletion by credential ID, device ID parsing, and concurrent portable settings exports (`code/cert/cert_fido.c`, `code/cert/cert_portable.c`, `code/windows/puttyimp.c`, `code/config.c`).
    - Simplified and fixed PKCS#11 EC key lookup, provider PIN caching, and X.509v3 / raw public key negotiation and signing (`code/cert/cert_pkcs.c`, `code/cert/cert_capi.c`, `code/cert/cert_common.c`, `code/crypto/ecc-ssh.c`, `code/crypto/rsa.c`, `code/ssh/userauth2-client.c`, `code/ssh/transport2.c`).
  - **Pageant**:
    - Restricted provider registration to local management (`PAGEANT_PROVIDER_COPYDATA_ID`), and simplified remembered provider persistence, key display, and clipboard handling (`code/pageant.c`, `code/pageant.h`, `code/windows/pageant.c`, `code/windows/agent-client.c`).
  - **PuTTYTab**:
    - Fixed find shortcuts, URL click handling, and DBCS search offset handling (`code/windows/tab/puttytab.cpp`, `code/windows/tab/puttytab.rc`, `code/windows/tab/search.h`, `code/windows/tab/terminaltext.h`).
  - **Other**:
    - Removed redundant certificate setting assignment in `code/settings.c`, and updated `packager/build.cmd` and test scripts (`tools/Test-PuTTYCAC*.ps1`, `code/test/sclog/CMakeLists.txt`).
- **Version update (`0.85.3+rv20260820.p2`)**:
  - `code/version.h`: Updated `RELEASE` / `TEXTVER` to `0.85.3+rv20260820.p2` and `BINARY_VERSION` to `0,85,3,2`.

## `0.85.3+rv20260820.p3` (2026-12-06)
- **Merged `feat/session-bind` (OpenSSH `session-bind@openssh.com` client support & persistent agent connection)**:
  - **KEX / transport / connection layer piping**:
    - `code/ssh/transport2.h`, `code/ssh/kex2-client.c`, `code/ssh/transport2.c`, `code/ssh/ppl.h`: Captured immutable `initial_hostkey_blob` (`ssh_key_public_blob(s->hkey, ...)`) and `initial_kex_sig` (`strbuf_dup(s->sigdata)`) immediately after `ssh_key_verify()` succeeds on the initial non-GSSAPI key exchange, freed them in `ssh2_transport_free()`, and exposed `ssh2_transport_get_session_bind_info()`.
    - `code/ssh/connection2.h`, `code/ssh/connection2.c`, `code/ssh/ssh.c`: Added `transport_layer` wiring via `ssh2_connection_set_transport_layer()` so agent forwarding channels can access initial KEX binding material even when `ssh_no_userauth` is enabled.
  - **Shared extension builder, userauth sending, & persistent agent connection**:
    - `code/ssh.h`, `code/ssh/common.c`: Defined `SSH_AGENT_SESSION_BIND_EXT` (`"session-bind@openssh.com"`) and `ssh2_agent_build_session_bind()`.
    - `code/ssh/userauth2-client.c`: Sent `session-bind@openssh.com` (`is_forwarding = false`) prior to `list-extended` and `SSH2_AGENTC_REQUEST_IDENTITIES`; kept a single `agent_connect()` stream socket across `session-bind@openssh.com`, `list-extended`, `SSH2_AGENTC_REQUEST_IDENTITIES`, and `SSH2_AGENTC_SIGN_REQUEST` for full compatibility with connection-scoped OpenSSH `ssh-agent` implementations, automatically falling back to `agent_query()` on `WM_COPYDATA`-only or disconnecting legacy agents, and failing closed (disabling agent authentication) on `SSH_AGENT_EXTENSION_FAILURE` (`28`).
  - **Agent forwarding channel support**:
    - `code/ssh/agentf.c`, `code/ssh/connection2-client.c`: Added `agentf_new_bound()` supporting both named-pipe stream forwarding (`agent_connect()`) and `agent_query()` fallback, injecting `session-bind@openssh.com` (`is_forwarding = true`) first, buffering incoming remote requests under back-pressure until the bind reply is consumed, and failing closed (`sshfwd_initiate_close()`) on `SSH_AGENT_EXTENSION_FAILURE`, malformed frames, or pre-bind socket closure. Preserved `agentf_new()` unchanged for SSH-1 and `sshserver` compatibility.
  - **Unit tests**:
    - `code/test/test_session_bind.c`, `code/CMakeLists.txt`: Added `test_session_bind` (linked with `stubs/no-iso2022.c`) covering wire encoding, stream/fallback binding state machines, fragmented/coalesced replies, deferred EOF, and fail-closed rejection paths.
- **FIDO2 multi-credential support, encrypted key import, & `puttyimp` fixes**:
  - `code/cert/cert_fido.h`, `code/cert/cert_portable.c`: Added `FIDO_REG_RPIDS` (`RpIds`), `cert_fido_update_cache_ex()`, and `cert_fido_resolve_rpid()` so multiple FIDO2 credentials sharing the same RP ID (e.g., `ssh:`) are stored under deterministic unique cache key IDs (`<rp_id> [<hash>]`) with atomic 4-subkey rollback (`PubKeyBlobs`, `CredIdBlobs`, `UserVerification`, `RpIds`).
  - `code/cert/cert_fido.c`: Resolved real RP IDs from `RpIds` in `cert_fido_sign()` and `fido_delete_key()`, updated default assertion user verification to `WEBAUTHN_USER_VERIFICATION_REQUIREMENT_PREFERRED`, cleared `FIDO_REG_RPIDS` in `fido_clear_keys()`, and added passphrase prompting (`CredUIPromptForCredentialsW`) with retry handling in `fido_import_openssh_key()` for encrypted OpenSSH FIDO2 key files.
  - `code/windows/puttyimp.c`: Mapped `fido_cred_prot()` (`FIDO_CRED_PROT_UV_REQUIRED` / `FIDO_CRED_PROT_UV_OPTIONAL` / default) to `WEBAUTHN_USER_VERIFICATION_*` constants before calling `cert_fido_update_cache()`.
- **Version update (`0.85.3+rv20260820.p3`)**:
  - `code/version.h`: Updated `RELEASE` / `TEXTVER` to `0.85.3+rv20260820.p3` and `BINARY_VERSION` to `0,85,3,4` (keeping `SSHVER` as `-Release-0.85-3`).

## `0.85.3+rv20260820.p4` (2026-12-07)
- **Upstream `#ifdef PUTTY_CAC` guard alignment for `session-bind@openssh.com`**:
  - Wrapped all `session-bind@openssh.com` client/forwarding/test additions across `code/CMakeLists.txt` (`if(PUTTY_CAC)`), `code/ssh.h`, `code/ssh/common.c`, `code/ssh/transport2.{h,c}`, `code/ssh/kex2-client.c`, `code/ssh/ppl.h`, `code/ssh/connection2.{h,c}`, `code/ssh/connection2-client.c`, `code/ssh/ssh.c`, `code/ssh/agentf.c`, and `code/ssh/userauth2-client.c` inside `#ifdef PUTTY_CAC` / `if(PUTTY_CAC)` so `PUTTY_CAC=OFF` matches upstream PuTTY behavior.
- **SEI CERT C hardening for `session-bind@openssh.com`**:
  - `code/ssh/agentf.c`: Validated exact frame length (`replylen == 4 + msglen`) in `agentf_handle_bind_reply()`, bounded `bind_reply` allocation using header-first streaming in `agentf_plug_receive()`, extracted `agentf_try_bind()` to keep `agentf_try_forward()` `void`, and normalized comment formatting.
  - `code/ssh/userauth2-client.c`: Validated exact `msglen` / response length for `session-bind` replies, bounded `agent_sock_reply` header-first streaming in `ssh2_userauth_agent_receive()`, enforced `5 <= req->len <= AGENT_MAX_MSGLEN` before `sk_write()` in `ssh2_userauth_agent_query()`, and extracted `ssh2_userauth_send_session_bind()` so no locals cross `crWaitUntilV`.
  - `code/ssh/transport2.c`, `code/ssh/connection2.c`: Added NULL parameter guards in `ssh2_transport_get_session_bind_info()` and `assert(conn && conn->vt == &ssh2_connection_vtable)` in `ssh2_connection_set_transport_layer()`.
  - `code/test/test_session_bind.c`: Normalized byte arrays to `unsigned char`, removed `g_` prefixes, and added tests for malformed oversized stream chunks and truncated/trailing fallback replies.
- **Version update (`0.85.3+rv20260820.p4`)**:
  - `code/version.h`: Updated `RELEASE` / `TEXTVER` to `0.85.3+rv20260820.p4` and `BINARY_VERSION` to `0,85,3,5` (keeping `SSHVER` as `-Release-0.85-3`).

## `0.85.3+rv20260820.p5` (2026-12-09)
- **Stream-only `session-bind@openssh.com` hardening (upstream review follow-up)**:
  - `code/ssh/common.c`: Added `AGENT_MAX_MSGLEN` overflow check in `ssh2_agent_build_session_bind()` returning `NULL`.
  - `code/ssh/agentf.c`, `code/ssh/connection2-client.c`, `code/ssh.h`: Separated stream-only `agentf_bound` (`agentf_new_bound(c, logctx, bind_req)`) returning `NULL` if `agent_connect()` fails, removed `agent_query()` `session-bind@openssh.com` fallback, refused oversized bind requests, and fell back to unbound `agentf_new(sc)` when stream connections are unavailable.
  - `code/ssh/userauth2-client.c`: Replaced boolean stream flag with explicit `UserauthAgentMode` (`AGENT_CONN_UNINIT`, `AGENT_CONN_STREAM`, `AGENT_CONN_STREAM_DEAD`, `AGENT_CONN_LEGACY_QUERY`) so `agent_query()` never sends `session-bind@openssh.com` or logs binding, and mid-authentication stream disconnect/error transitions to `AGENT_CONN_STREAM_DEAD` without falling back to unbound `agent_query()`. Guarded `list-extended` and `REQUEST_IDENTITIES` against dead streams.
  - `code/test/test_session_bind.c`, `code/CMakeLists.txt`: Linked `stubs/null-seat.c`, added `UserauthHarness`, and expanded unit tests covering legacy non-stream skipping, stream bind reuse, pre-bind/mid-auth fail-closed behavior, and unavailable-stream forwarding fallback.
- **Version update (`0.85.3+rv20260820.p5`)**:
  - `code/version.h`: Updated `RELEASE` / `TEXTVER` to `0.85.3+rv20260820.p5` and `BINARY_VERSION` to `0,85,3,6` (keeping `SSHVER` as `-Release-0.85-3`).

## `0.85.3+rv20260820.p6` (2026-12-13)
- **Ported upstream `session-bind@openssh.com` security & memory-safety hardening**:
  - `code/ssh/connection2-client.c`: When host key signature is available (`ssh2_transport_get_session_bind_info()`), fail closed with `SSH2_OPEN_CONNECT_FAILED` if `agentf_new_bound()` cannot open a stream connection instead of falling back to unbound `agentf_new()`.
  - `code/ssh/agentf.c`: Deferred initial `bind_req` send and post-bind `inbuffer` / `eof` flushing via toplevel callbacks (`agentf_bound_send_bind_cb()`, `agentf_bound_flush_cb()`) to prevent synchronous reentrancy Use-After-Free across `sshfwd_initiate_close()`; capped `AFB_PENDING` `inbuffer` at `AGENT_MAX_MSGLEN`; required `msglen == 1` for `SSH_AGENT_SUCCESS`/`FAILURE`; unified `AFB_DONE` error closes on `agentf_bound_fail_close()`; logged `sk_socket_error()` diagnostics.
  - `code/ssh/userauth2-client.c`, `code/ssh/kex2-client.c`: Preserved `AGENT_CONN_STREAM_DEAD` across `change_username` retry loops; closed zero-key agent streams early; required `msglen == 1` for `SSH_AGENT_SUCCESS`/`FAILURE`; failed closed on unsolicited or trailing bytes on the userauth agent stream; logged `sk_socket_error()` accurately on `agent_connect()` failure; guarded initial KEX signature capture with `s->sigdata.len > 0`.
  - `code/CMakeLists.txt`, `code/test/test_session_bind.c`: Removed duplicate `stubs/null-seat.c` from `test_session_bind` (keeping `stubs/no-iso2022.c`) and expanded `test_session_bind` to 18 unit tests covering deferred send/flush reentrancy, buffer caps, malformed lengths, unsolicited/trailing receives, zero-key close, and `change_username` retries.
- **Version update (`0.85.3+rv20260820.p6`)**:
  - `code/version.h`: Updated `RELEASE` / `TEXTVER` to `0.85.3+rv20260820.p6` and `BINARY_VERSION` to `0,85,3,7` (keeping `SSHVER` as `-Release-0.85-3`).
