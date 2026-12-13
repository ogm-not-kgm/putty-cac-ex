# Changelog (`mod-d2ddw`)

## Overview
Integrated `putty-d2ddw/patch/d2ddw.diff` (Direct2D / DirectWrite rendering and related extensions) onto the `mod-d2ddw` branch based on `putty-cac` (`master` / PuTTY 0.85 base `e950433`) and `mod-ranvis`.

## Changes
- **Integration of `d2ddw.diff` features**:
  - Direct2D / DirectWrite rendering implementation (`windows/d2ddw.cpp`, `windows/d2ddw.h`, `windows/window.c`, `cmake/platforms/windows.cmake`)
  - Hyperlink display support (`terminal/terminal.c`, `terminal/terminal.h`, `putty.h`)
  - ISO-2022 support (`iso2022.c`, `iso2022.h`), localization (`windows/winl10n.c`, `windows/*.lng`, `unix/uxl10n.c`), INI configuration storage, and background/transparency extensions (`windows/storage.c`, `windows/pageant.c`, `windows/config.c`, etc.)
  - ADB backend (`otherbackends/adb.c`, `otherbackends/CMakeLists.txt`, `be_list.c`)
  - Note: Changes to `doc/licence.but` (absent in `putty-cac`) were excluded.
- **PuTTY-CAC / PuTTY 0.85 merge & compatibility fixes**:
  - Resolved conflicts across `CMakeLists.txt`, `putty.h`, `terminal/terminal.c`, `windows/dialog.c`, `windows/pageant.c`, `windows/platform.h`, and `windows/window.c` so `#ifdef PUTTY_CAC` (CAC/CAPI/PKCS/FIDO/PuTTYtab, etc.) coexists with `d2ddw` extensions.
  - `code/putty.h`: Preserved PuTTY 0.85 `ATTR_ACTCURS` / `ATTR_PASCURS` / `ATTR_RIGHTCURS` while setting `TDATTR_MASK` to `0x80000000ULL` for 64-bit compatibility with `TATTR_URLMASK`.
  - `code/windows/window.c`: Updated `wintw_draw_cursor` (`ATTR_PASCURS` / `ATTR_ACTCURS`) for D2D rendering and updated `IMR_DOCUMENTFEED` to use `curs.x` / `curs.y - disptop` (with bounds guards) instead of removed `dispcursx` / `dispcursy`.
  - `code/windows/tab/terminaltext.h`: Pre-included `<commdlg.h>` and `#undef`'d Win32/l10n redefinition macros (`MessageBoxA`, `CreateWindowExA`, `DialogBoxParamA`, `CreateDialogParamA`, `sprintf`, `_vsnprintf`, `vsnprintf`, `GetOpenFileNameA`, `GetSaveFileNameA`) after `platform.h` to avoid interference with `puttytab` (C++).
- **Integration of `mod-ranvis` (`ranvis2`) features**:
  - **UI & color settings**: Color sample text preview (`windows/config-sample-text.h`), HSL color space utilities (`utils/colourspace.h`), lazy controls (`windows/controls-lazy.h`), and related dialog/control extensions.
  - **Pageant / PSCP / PSFTP / SSH**: Pageant `-reencrypt_on` / `--reencrypt-on`, request confirmation menu (`IDM_CONFIRM_REQUEST`), confirmation delay settings, PSCP/PSFTP bandwidth limiting (`ssh/xferlimit.{c,h}`), `ssh_connection_sharing_ask`, 3-state `no_dbackspace`, and `query_end`.
  - **Modernized INI management & storage**: `windows/ini.{c,h}`, `stubs/no-ini.c`, `windows/utils/app_conf.c`, `-ini` / `-no-ini` options, JumpList and Host CA INI support (`putty_sample.ini` updated while preserving `d2ddw`-specific keys such as `pvkey_str`).
  - **UTF-16LE BOM localization & separated ISO-2022**: Replaced legacy Shift-JIS `.lng` and old `iso2022.{c,h}` with `windows/winl10n.{c,h}`, `windows/lang/0411/*.lng` (including 76 `d2ddw`/ADB/Hyperlink keys in `putty.lng`), and `utils/iso2022*` / `stubs/no-iso2022.c`.
  - **Window transparency, IME, and 3-way merge cleanup**: Integrated `windows/wtrans.{c,h}`, `switch_skip_min`, `query_end`, `wndproc_document_feed`, and resolved 3-way merge duplications.
- **Initialization / IME / Localization fixes**:
  - `code/windows/unicode.c`: Removed 13 duplicate entries from `cp_list`.
  - `code/terminal/terminal.c`: Removed duplicate `iso2022_settranschar(..., 1)` and shadowed `iso2022` initialization.
  - `code/windows/window.c`: Moved `d2d_init` / `init_fonts` before `term_init` in `WinMain` so `ucsdata` is initialized upfront; fixed `VK_PROCESSKEY`/`VK_PACKET` `TranslateMessage` handling (`~(LPARAM)0x2000` and `MSG` initialization), `wndproc_document_feed` bounds/length, and `WM_KEYUP` handling.
  - `code/windows/winl10n.c`: Updated `get_lng_file_path()` to fall back to `appname` (e.g., `PuTTY.lng`) when the executable is renamed.
- **TSF (Text Services Framework) IME support & inline preedit**:
  - `code/conf.h`, `code/windows/config.c`, `code/windows/lang/0411/putty.lng`: Added `CONF_use_tsf` (default `true`) with automatic fallback to IMM32.
  - `code/windows/tsf.{h,cpp}`, `code/windows/window.c`, `code/windows/win-gui-seat.h`, `code/windows/CMakeLists.txt`: Implemented `ITfThreadMgr` / `ITextStoreACP` / composition & keystroke sinks with IME ON/OFF sync, partial commit (`ShiftStart`), `GetTextExt` candidate positioning, and `puttytab` `WinGuiSeat` layout compatibility.
  - `code/putty.h`, `code/terminal/terminal.c`, `code/windows/d2ddw.cpp`, `code/test/test_terminal.c`: Added `term_set_preedit_text_w`, `ATTR_PREEDIT_MASK` inline underlines, boundary guards, and `test_preedit` unit test.
- **Complete removal of GDI terminal rendering & ARM64 build support**:
  - `code/windows/d2ddw.{cpp,h}`, `code/windows/window.c`: Migrated `dw_fontface` from `IDWriteGdiInterop::CreateFontFromLOGFONT` to `IDWriteFactory::GetSystemFontCollection` (with localized name and safe fallbacks) and `dw_init_with_metrics`; migrated strikethrough/manual underline (`d2d_draw_hline_fg`), `dw_char_width`, and `WM_PAINT` to D2D/DW; fixed WIC leak in `icon_create`.
  - `code/windows/controls.c`, `code/windows/sizetip.cpp`, `code/windows/CMakeLists.txt`: Applied `CF_TTONLY` and `GetDpiForWindow`/`GetDpiForSystem` in `ChooseFont`; replaced `sizetip.c` with self-contained D2D/DW `sizetip.cpp`.
  - `code/windows/window.c`, `code/windows/win-gui-seat.h`, `code/windows/winwallp.h`, `code/cmake/platforms/windows.cmake`: Removed `#ifdef D2D` / `#ifndef D2D`, legacy GDI rendering/wallpaper code, and `/DD2D`.
- **Titlebar font zoom UI, `Ctrl + Wheel` preview, & drag font eyedropper**:
  - `code/windows/fontzoom.{h,cpp}`, `code/windows/CMakeLists.txt`, `code/windows/d2ddw.{cpp,h}`: Added titlebar font-size input/spin overlay (`Ctrl + +/-/0/Up/Down/Enter/Esc`), `Ctrl + MouseWheel` translucent resize preview with `dw_measure_cell_for_pt`, and drag-and-drop font eyedropper (`PuTTYFontPickBtn`) using `RegisterWindowMessage` / `WM_COPYDATA`.
  - `code/windows/window.c`, `code/windows/win-gui-seat.h`, `code/windows/sizetip.cpp`: Added `font_zoom_delta` preservation on `IDM_DUPSESS`, `ShowFontTip` / `HideFontTip`, and `WinGuiSeat` tail integration.
- **Direct2D / DirectWrite partial redraw optimization & transparent cursor color fix**:
  - `code/windows/d2ddw.{cpp,h}`, `code/windows/window.c`: Introduced retained offscreen `ID2D1BitmapRenderTarget` (`d2dBRT`) to eliminate full-screen clears and full-screen `ATTR_INVALID` loops on every update, performing `d2d_invalidate()` only on resize, wallpaper/palette/font/focus-alpha changes, and `WM_DISPLAYCHANGE`, and fast `d2d_present()` (`DrawBitmap`) on `WM_PAINT` expose.
  - `code/windows/d2ddw.{cpp,h}`, `code/windows/window.c`: Added per-run `PushAxisAlignedClip`, non-combining cell/run background clear + `wp_draw_impl(..., false)` + `ETO_OPAQUE` fill (saving/restoring `d2dSCBbg`), `BG_FILE_DESKTOP` origin fix, `ALPHA_CURSOR` for active block cursors, cursor stroke boundary clamping, and differential `ATTR_INVALID` for URL hover.
  - `code/windows/d2ddw.cpp`: Fixed `wlen = 256` per-call buffer reallocation and `GetGlyphs` capacity mismatch, and fixed `IDWriteColorGlyphRunEnumerator1` COM leak.
- **Dead GDI-era code cleanup**:
  - `code/windows/window.c`, `code/windows/win-gui-seat.h`, `code/windows/d2ddw.{h,cpp}`: Removed unused `nfont`, `xoffset`, `und_mode == UND_LINE` branch, unused `FONT_*` macros, unreferenced `offset_width`/`offset_height` externs, commented-out legacy declarations, and unreachable code in `d2d_clear()` (keeping `VT_POORMAN` `lattr = LATTR_WIDE` and `WinGuiSeat.und_mode` for `puttytab` struct compatibility).
- **Documentation, Licensing, & Version (`0.85.3+rv20260820.d2ddw20250211.p1`)**:
  - Added `README.ja.md` and `changelog.ja.md`, and updated `README.md` and `changelog.md` in English.
  - Updated `code/LICENCE` with `iceiv` and `Hironori OGUMA`.
  - `code/version.h`: Updated `TEXTVER` to `Release 0.85.3+rv20260820.d2ddw20250211.p1` and `BINARY_VERSION` to `0,85,3,1`, while keeping `SSHVER` as `-Release-0.85-3` (matching upstream PuTTY CAC).
- **Direct2D / DirectWrite Rendering Pipeline Optimization, Natural Metrics Alignment, & Benchmarks (`0.85.3+rv20260820.d2ddw20261119.p1`)**:
  - `code/windows/d2ddw.h`: Disabled `D2DBG` (`WriteDebugInfo` synchronous `debug.log` file I/O) by default unless `D2DBG_ENABLE` is defined (guarded with `#ifndef D2DBG`), and fixed `va_list` reuse undefined behavior.
  - `code/windows/d2ddw.cpp`:
    - Introduced `ID2D1DeviceContext` (`d2dRTDC`) and optimized `d2d_present()` to copy `brtBitmap` in a single pass with `D2D1_PRIMITIVE_BLEND_COPY` without calling `d2dRT->Clear(0)`.
    - Added `d2d_cleared_in_frame` tracking to skip redundant per-run clears after full-frame clears and skip unnecessary `Clear(0)` / wallpaper redraws when the background is opaque (`alpha >= 1.0f`); added an early return in `dw_textout()` to skip `GetGlyphs()` / `DrawGlyphRun()` for whitespace-only sub-runs (`L' '` / `L'\x3000'`).
    - Replaced `GetGdiCompatibleMetrics` and `GetGdiCompatibleGlyphMetrics` with `GetMetrics` and `GetDesignGlyphMetrics` across `dw_init()`, `dw_getwidth()`, `dw_measure_cell_for_pt()`, and `dw_init_with_metrics()` to match `DWRITE_MEASURING_MODE_NATURAL`, and added a `+ 0.5f` rounding tolerance to `large_0` / `large_i` checks to prevent false-positive `SetTransform(Scale)` and per-glyph run splitting.
    - Reused `d2dSCBcol` via `SetColor()` (with `paletteIndex != 0xFFFF` check) and narrowed `TranslateColorGlyphRun` formats to `DWRITE_GLYPH_IMAGE_FORMATS_TRUETYPE | DWRITE_GLYPH_IMAGE_FORMATS_CFF`.
    - Fixed an `HRGN` leak in `bg_glass()` and restricted wallpaper regeneration in `d2d_resize()`.
  - `code/windows/window.c`: Restricted `GetCursorPos()` / `ScreenToClient()` in `do_text_internal()` to runs with `TATTR_URLMASK`.
  - `benchmark.ja.md`, `benchmark.md`: Added Japanese and English rendering performance benchmark reports comparing `master` (GDI) and `mod-d2ddw` (before and after optimization).
  - `packager/build.cmd`, `packager/build.ps1`, `README.ja.md`, `README.md`: Added dual-worktree (`master` + `mod-d2ddw`) `x64` / `arm64` release build, ZIP packaging, and hash generation script, and documented build instructions, `puttytab.exe` compatibility notes, and Architecture Decision Records (ADR) in `README.ja.md` and `README.md`.
  - `code/version.h`: Updated `TEXTVER` to `Release 0.85.3+rv20260820.d2ddw20261119.p1` and `BINARY_VERSION` to `0,85,3,2` (keeping `SSHVER` as `-Release-0.85-3`).

## `0.85.3+rv20260820.d2ddw20261121.p2` (2026-11-21)
- **Merged `master` (`0.85.3+rv20260820.p2`) with upstream (`NoMoreFood/putty-cac`, `45ca036..85786e6`) updates**:
  - **Certificates / FIDO2 / PKCS#11 / CAPI / SSH auth**:
    - Updated `code/contrib/libfido2/lib/*/cbor.lib` and fixed `puttyimp` builds, UAC manifest embedding (`code/windows/puttyimp.rc`), and platform-specific MSI component GUIDs (`code/windows/installer.wxs`).
    - Fixed FIDO2 credential cache synchronization, deletion by credential ID, device ID parsing, and concurrent portable settings exports (`code/cert/cert_fido.c`, `code/cert/cert_portable.c`, `code/windows/puttyimp.c`, `code/config.c`).
    - Simplified and fixed PKCS#11 EC key lookup, provider PIN caching, and X.509v3 / raw public key negotiation and signing (`code/cert/cert_pkcs.c`, `code/cert/cert_capi.c`, `code/cert/cert_common.c`, `code/crypto/ecc-ssh.c`, `code/crypto/rsa.c`, `code/ssh/userauth2-client.c`, `code/ssh/transport2.c`).
  - **Pageant**:
    - Restricted provider registration to local management (`PAGEANT_PROVIDER_COPYDATA_ID`), and simplified remembered provider persistence, key display, and clipboard handling (`code/pageant.c`, `code/pageant.h`, `code/windows/pageant.c`, `code/windows/agent-client.c`).
  - **PuTTYTab**:
    - Fixed find shortcuts, URL click handling, and DBCS search offset handling (`code/windows/tab/puttytab.cpp`, `code/windows/tab/puttytab.rc`, `code/windows/tab/search.h`, `code/windows/tab/terminaltext.h`).
  - **Other**:
    - Removed redundant certificate setting assignment in `code/settings.c`, and updated test scripts (`tools/Test-PuTTYCAC*.ps1`, `code/test/sclog/CMakeLists.txt`), while keeping `mod-d2ddw`'s `packager/build.cmd` wrapper for `build.ps1`.
- **Version update (`0.85.3+rv20260820.d2ddw20261121.p2`)**:
  - `code/version.h`: Updated `RELEASE` / `TEXTVER` to `0.85.3+rv20260820.d2ddw20261121.p2` and `BINARY_VERSION` to `0,85,3,3` (keeping `SSHVER` as `-Release-0.85-3`).

## `0.85.3+rv20260820.d2ddw20261206.p3` (2026-12-06)
- **OpenSSH `session-bind@openssh.com` client support & persistent agent connection**:
  - **KEX / transport / connection layer piping**:
    - `code/ssh/transport2.h`, `code/ssh/kex2-client.c`, `code/ssh/transport2.c`, `code/ssh/ppl.h`: Captured immutable `initial_hostkey_blob` (`ssh_key_public_blob(s->hkey, ...)`) and `initial_kex_sig` (`strbuf_dup(s->sigdata)`) immediately after `ssh_key_verify()` succeeds on the initial non-GSSAPI key exchange, freed them in `ssh2_transport_free()`, and exposed `ssh2_transport_get_session_bind_info()`.
    - `code/ssh/connection2.h`, `code/ssh/connection2.c`, `code/ssh/ssh.c`: Added `transport_layer` wiring via `ssh2_connection_set_transport_layer()` so agent forwarding channels can access initial KEX binding material even when `ssh_no_userauth` is enabled.
  - **Shared extension builder, userauth sending, & persistent agent connection**:
    - `code/ssh.h`, `code/ssh/common.c`: Defined `SSH_AGENT_SESSION_BIND_EXT` (`"session-bind@openssh.com"`) and `ssh2_agent_build_session_bind()`.
    - `code/ssh/userauth2-client.c`: Sent `session-bind@openssh.com` (`is_forwarding = false`) prior to `list-extended` and `SSH2_AGENTC_REQUEST_IDENTITIES`; kept a single `agent_connect()` stream socket across `session-bind@openssh.com`, `list-extended`, `SSH2_AGENTC_REQUEST_IDENTITIES`, and `SSH2_AGENTC_SIGN_REQUEST` for full compatibility with connection-scoped OpenSSH `ssh-agent` implementations, automatically falling back to `agent_query()` on `WM_COPYDATA`-only or disconnecting legacy agents, and failing closed (disabling agent authentication) on `SSH_AGENT_EXTENSION_FAILURE` (`28`).
  - **Agent forwarding channel support**:
    - `code/ssh/agentf.c`, `code/ssh/connection2-client.c`: Added `agentf_new_bound()` supporting both named-pipe stream forwarding (`agent_connect()`) and `agent_query()` fallback, injecting `session-bind@openssh.com` (`is_forwarding = true`) first, buffering incoming remote requests under back-pressure until the bind reply is consumed, and failing closed (`sshfwd_initiate_close()`) on `SSH_AGENT_EXTENSION_FAILURE`, malformed frames, or pre-bind socket closure. Preserved `agentf_new()` unchanged for SSH-1 and `sshserver` compatibility.
  - **Unit tests**:
    - `code/test/test_session_bind.c`, `code/CMakeLists.txt`: Added `test_session_bind` (linked with `stubs/no-iso2022.c` on `mod-d2ddw`) covering wire encoding, stream/fallback binding state machines, fragmented/coalesced replies, deferred EOF, and fail-closed rejection paths.
- **FIDO2 multi-credential support, encrypted key import, & `puttyimp` fixes**:
  - `code/cert/cert_fido.h`, `code/cert/cert_portable.c`: Added `FIDO_REG_RPIDS` (`RpIds`), `cert_fido_update_cache_ex()`, and `cert_fido_resolve_rpid()` so multiple FIDO2 credentials sharing the same RP ID (e.g., `ssh:`) are stored under deterministic unique cache key IDs (`<rp_id> [<hash>]`) with atomic 4-subkey rollback (`PubKeyBlobs`, `CredIdBlobs`, `UserVerification`, `RpIds`).
  - `code/cert/cert_fido.c`: Resolved real RP IDs from `RpIds` in `cert_fido_sign()` and `fido_delete_key()`, updated default assertion user verification to `WEBAUTHN_USER_VERIFICATION_REQUIREMENT_PREFERRED`, cleared `FIDO_REG_RPIDS` in `fido_clear_keys()`, and added passphrase prompting (`CredUIPromptForCredentialsW`) with retry handling in `fido_import_openssh_key()` for encrypted OpenSSH FIDO2 key files.
  - `code/windows/puttyimp.c`: Mapped `fido_cred_prot()` (`FIDO_CRED_PROT_UV_REQUIRED` / `FIDO_CRED_PROT_UV_OPTIONAL` / default) to `WEBAUTHN_USER_VERIFICATION_*` constants before calling `cert_fido_update_cache()`.
  - `packager/build.ps1`: Added `puttyimp` / `puttyimp.exe` to `$MasterTargets` and `$ExpectedExeNames`.
- **Version update (`0.85.3+rv20260820.d2ddw20261206.p3`)**:
  - `code/version.h`: Updated `RELEASE` / `TEXTVER` to `0.85.3+rv20260820.d2ddw20261206.p3` and `BINARY_VERSION` to `0,85,3,4` (keeping `SSHVER` as `-Release-0.85-3`).

## `0.85.3+rv20260820.d2ddw20261207.p4` (2026-12-07)
- **Upstream `#ifdef PUTTY_CAC` guard alignment for `session-bind@openssh.com`**:
  - Wrapped all `session-bind@openssh.com` client/forwarding/test additions across `code/CMakeLists.txt` (`if(PUTTY_CAC)`), `code/ssh.h`, `code/ssh/common.c`, `code/ssh/transport2.{h,c}`, `code/ssh/kex2-client.c`, `code/ssh/ppl.h`, `code/ssh/connection2.{h,c}`, `code/ssh/connection2-client.c`, `code/ssh/ssh.c`, `code/ssh/agentf.c`, and `code/ssh/userauth2-client.c` inside `#ifdef PUTTY_CAC` / `if(PUTTY_CAC)` so `PUTTY_CAC=OFF` matches upstream PuTTY behavior.
- **SEI CERT C hardening for `session-bind@openssh.com`**:
  - `code/ssh/agentf.c`: Validated exact frame length (`replylen == 4 + msglen`) in `agentf_handle_bind_reply()`, bounded `bind_reply` allocation using header-first streaming in `agentf_plug_receive()`, extracted `agentf_try_bind()` to keep `agentf_try_forward()` `void`, and normalized comment formatting.
  - `code/ssh/userauth2-client.c`: Validated exact `msglen` / response length for `session-bind` replies, bounded `agent_sock_reply` header-first streaming in `ssh2_userauth_agent_receive()`, enforced `5 <= req->len <= AGENT_MAX_MSGLEN` before `sk_write()` in `ssh2_userauth_agent_query()`, and extracted `ssh2_userauth_send_session_bind()` so no locals cross `crWaitUntilV`.
  - `code/ssh/transport2.c`, `code/ssh/connection2.c`: Added NULL parameter guards in `ssh2_transport_get_session_bind_info()` and `assert(conn && conn->vt == &ssh2_connection_vtable)` in `ssh2_connection_set_transport_layer()`.
  - `code/test/test_session_bind.c`: Normalized byte arrays to `unsigned char`, removed `g_` prefixes, and added tests for malformed oversized stream chunks and truncated/trailing fallback replies.
- **Version update (`0.85.3+rv20260820.d2ddw20261207.p4`)**:
  - `code/version.h`: Updated `RELEASE` / `TEXTVER` to `0.85.3+rv20260820.d2ddw20261207.p4` and `BINARY_VERSION` to `0,85,3,5` (keeping `SSHVER` as `-Release-0.85-3`).

## `0.85.3+rv20260820.d2ddw20261209.p5` (2026-12-09)
- **Stream-only `session-bind@openssh.com` hardening (upstream review follow-up)**:
  - `code/ssh/common.c`: Added `AGENT_MAX_MSGLEN` overflow check in `ssh2_agent_build_session_bind()` returning `NULL`.
  - `code/ssh/agentf.c`, `code/ssh/connection2-client.c`, `code/ssh.h`: Separated stream-only `agentf_bound` (`agentf_new_bound(c, logctx, bind_req)`) returning `NULL` if `agent_connect()` fails, removed `agent_query()` `session-bind@openssh.com` fallback, refused oversized bind requests, and fell back to unbound `agentf_new(sc)` when stream connections are unavailable.
  - `code/ssh/userauth2-client.c`: Replaced boolean stream flag with explicit `UserauthAgentMode` (`AGENT_CONN_UNINIT`, `AGENT_CONN_STREAM`, `AGENT_CONN_STREAM_DEAD`, `AGENT_CONN_LEGACY_QUERY`) so `agent_query()` never sends `session-bind@openssh.com` or logs binding, and mid-authentication stream disconnect/error transitions to `AGENT_CONN_STREAM_DEAD` without falling back to unbound `agent_query()`. Guarded `list-extended` and `REQUEST_IDENTITIES` against dead streams.
  - `code/test/test_session_bind.c`, `code/CMakeLists.txt`: Linked `stubs/null-seat.c`, added `UserauthHarness`, and expanded unit tests covering legacy non-stream skipping, stream bind reuse, pre-bind/mid-auth fail-closed behavior, and unavailable-stream forwarding fallback.
- **Version update (`0.85.3+rv20260820.d2ddw20261209.p5`)**:
  - `code/version.h`: Updated `RELEASE` / `TEXTVER` to `0.85.3+rv20260820.d2ddw20261209.p5` and `BINARY_VERSION` to `0,85,3,6` (keeping `SSHVER` as `-Release-0.85-3`).

## `0.85.3+rv20260820.d2ddw20261213.p6` (2026-12-13)
- **Ported upstream `session-bind@openssh.com` security & memory-safety hardening**:
  - `code/ssh/connection2-client.c`: When host key signature is available (`ssh2_transport_get_session_bind_info()`), fail closed with `SSH2_OPEN_CONNECT_FAILED` if `agentf_new_bound()` cannot open a stream connection instead of falling back to unbound `agentf_new()`.
  - `code/ssh/agentf.c`: Deferred initial `bind_req` send and post-bind `inbuffer` / `eof` flushing via toplevel callbacks (`agentf_bound_send_bind_cb()`, `agentf_bound_flush_cb()`) to prevent synchronous reentrancy Use-After-Free across `sshfwd_initiate_close()`; capped `AFB_PENDING` `inbuffer` at `AGENT_MAX_MSGLEN`; required `msglen == 1` for `SSH_AGENT_SUCCESS`/`FAILURE`; unified `AFB_DONE` error closes on `agentf_bound_fail_close()`; logged `sk_socket_error()` diagnostics.
  - `code/ssh/userauth2-client.c`, `code/ssh/kex2-client.c`: Preserved `AGENT_CONN_STREAM_DEAD` across `change_username` retry loops; closed zero-key agent streams early; required `msglen == 1` for `SSH_AGENT_SUCCESS`/`FAILURE`; failed closed on unsolicited or trailing bytes on the userauth agent stream; logged `sk_socket_error()` accurately on `agent_connect()` failure; guarded initial KEX signature capture with `s->sigdata.len > 0`.
  - `code/CMakeLists.txt`, `code/test/test_session_bind.c`: Removed duplicate `stubs/null-seat.c` from `test_session_bind` (keeping `stubs/no-iso2022.c`) and expanded `test_session_bind` to 18 unit tests covering deferred send/flush reentrancy, buffer caps, malformed lengths, unsolicited/trailing receives, zero-key close, and `change_username` retries.
- **Version update (`0.85.3+rv20260820.d2ddw20261213.p6`)**:
  - `code/version.h`: Updated `RELEASE` / `TEXTVER` to `0.85.3+rv20260820.d2ddw20261213.p6` and `BINARY_VERSION` to `0,85,3,7` (keeping `SSHVER` as `-Release-0.85-3`).
