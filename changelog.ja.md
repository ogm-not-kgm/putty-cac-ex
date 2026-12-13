# Changelog (`mod-ranvis`)

## Overview
`putty-cac` (PuTTY 0.85 ベース / `e950433`) の `mod-ranvis` ブランチに、`ranvis-puty` (`ranvis2` ブランチ、`a3cce3a4..17868b58`) の拡張パッチを統合した。

## Changes
- **ranvis-puty (`ranvis2`) 機能の統合**:
  - ISO-2022 エンコーディング・自動判別対応 (`utils/iso2022.c`, `utils/iso2022.h`, `utils/iso2022_wc.c`, `stubs/no-iso2022.c`)
  - ローカライズ (`windows/winl10n.c`, `windows/winl10n.h`, `windows/lang/0411/*.lng`, `stubs/nol10n.c`)
  - INI ファイル設定保存 (`windows/ini.c`, `windows/ini.h`, `windows/putty_sample.ini`, `stubs/no-ini.c`)
  - 背景壁紙・半透明・ウィンドウ拡張 (`windows/winwallp.c`, `windows/winwallp.h`, `windows/wtrans.c`, `windows/wtrans.h`, `windows/controls-lazy.h`, `windows/config-sample-text.h`)
  - SFTP 転送帯域制限 (`ssh/xferlimit.c`, `ssh/xferlimit.h`)、IME 状態別カーソル色設定、確認ダイアログ・フォント・UI 改善等
- **PuTTY-CAC 機能とのマージ調整**:
  - `CMakeLists.txt`, `windows/CMakeLists.txt`, `LICENCE`, `settings.c`, `utils/buildinfo.c`, `windows/installer.wxs`, `windows/pageant.c`, `windows/pageant.rc` のコンフリクトを解消し、`#ifdef PUTTY_CAC`（CAC/CAPI/PKCS/FIDO/PuTTYtab 等）と `ranvis-puty` 拡張を共存させた。
- **C++ / Win32 互換性修正**:
  - `code/windows/utils/get_module_filename.c`: `platform.h` で宣言されていた `safeGetModuleFileNameW` を実装。
  - `code/putty.h`: `iso2022_*` プロトタイプの仮引数名 `this` を `data` に変更（C++ 予約語衝突回避）。
  - `code/windows/tab/terminaltext.h`: `<commdlg.h>` を事前インクルードし、`platform.h` 読み込み後に Win32/CRT 再定義マクロ（`GetModuleFileName*`, `CreateWindowEx*`, `MessageBoxA`, `sprintf` 等）を `#undef` して `puttytab` の非 `utils` リンク構成と両立。
- **ビルド構成・履歴**:
  - `.agent_history.md` を作成し、`puttyimp.exe`（`cbor.lib` LTCG バージョン不一致）を YAGNI 原則に基づきビルド対象外とする ADR およびビルド知見を記録。

## 0.85rv20260820tsf2026111801 (2026-11-18)
- **TSF (Text Services Framework) IME 対応とインラインプリエディット**:
  - `code/windows/tsf.h`, `code/windows/tsf.cpp` を追加し、`TsfHostCallbacks` を介した TSF テキストストア・キーフィルタ・候補ウィンドウ位置通知を実装（`CMakeLists.txt` の `LANGUAGES C CXX` 化、`windows/CMakeLists.txt` への `tsf` OBJECT ライブラリ追加、`UseTSF` 設定項目および日本語訳追加）。
  - `code/putty.h`, `code/terminal/terminal.c`: `ATTR_PREEDIT_DOT` / `ATTR_PREEDIT_SOLID` / `ATTR_PREEDIT_TARGET` と `term_set_preedit_text_w()` を追加し、`do_paint()` の空プリエディット・右端 `UCSWIDE` 境界処理を修正。
  - `code/windows/win-gui-seat.h`, `code/windows/window.c`: `WinGuiSeat::tsf` 追加、`tsf_host_*` コールバック・メッセージハンドラ統合、`do_text_internal()` での GDI プリエディット下線描画（点線・実線・太線）を実装。
  - `code/test/test_terminal.c`: `test_preedit` 単体テストとモック実装を追加。
- **IME / ローカライズ / 高 DPI 改善**:
  - `code/windows/window.c`: `VK_PROCESSKEY` / `VK_PACKET` 再送時の上位スキャンコード保持（`~(LPARAM)0x2000`）と `GetMessageTime()` / `GetMessagePos()` 補完、サロゲートペア処理共通化、`wndproc_document_feed()` の範囲・長さ計算修正。
  - `code/windows/winl10n.c`: リネーム実行時対策として `appname` へフォールバックする `find_lng_for_name()` を追加。
  - `code/windows/controls.c`: `ChooseFont` の DPI 取得を `GetDpiForWindow` / `GetDpiForSystem` 対応へ更新。
  - `code/version.h`: バージョンを `0.85rv20260820tsf2026111801` に更新。
- **ドキュメント更新 (`README.md`, `README.ja.md`)**:
  - `README.ja.md` を新規作成し、`README.md` と合わせて PuTTY CAC Ex（`mod-ranvis` / `mod-d2ddw` ブランチ構成、ライセンス、動作要件、ビルド手順）向けに内容を刷新。
- **バージョン更新 (`0.85.3+rv20260820.p1`)**:
  - `code/version.h`: `TEXTVER` を `Release 0.85.3+rv20260820.p1`、`BINARY_VERSION` を `0,85,3,1` に更新（`SSHVER` は upstream PuTTY CAC 準拠の `-Release-0.85-3` を維持）。

## `0.85.3+rv20260820.p2` (2026-11-21)
- **upstream (`NoMoreFood/putty-cac`) の変更取り込み (`45ca036..85786e6`, 2026-11-17〜11-19)**:
  - **証明書・FIDO2 / PKCS#11 / CAPI / SSH 認証**:
    - `code/contrib/libfido2/lib/*/cbor.lib` を更新し、`puttyimp` のビルド・UAC マニフェスト埋め込み (`code/windows/puttyimp.rc`) およびプラットフォーム別 MSI コンポーネント GUID (`code/windows/installer.wxs`) を修正。
    - FIDO2 資格情報キャッシュの同期更新・Credential ID による削除・デバイス ID 解析・ポータブル設定エクスポートの競合を修正 (`code/cert/cert_fido.c`, `code/cert/cert_portable.c`, `code/windows/puttyimp.c`, `code/config.c`)。
    - PKCS#11 楕円曲線鍵検索、プロバイダ PIN キャッシュ、X.509v3 / Raw Public Key ネゴシエーションと署名処理を整理・修正 (`code/cert/cert_pkcs.c`, `code/cert/cert_capi.c`, `code/cert/cert_common.c`, `code/crypto/ecc-ssh.c`, `code/crypto/rsa.c`, `code/ssh/userauth2-client.c`, `code/ssh/transport2.c`)。
  - **Pageant**:
    - プロバイダ登録をローカル管理チャネル (`PAGEANT_PROVIDER_COPYDATA_ID`) に制限し、記憶プロバイダ永続化・鍵表示・クリップボードコピー処理を整理 (`code/pageant.c`, `code/pageant.h`, `code/windows/pageant.c`, `code/windows/agent-client.c`)。
  - **PuTTYTab**:
    - 検索ショートカットおよび URL クリック・DBCS 検索オフセット処理を修正 (`code/windows/tab/puttytab.cpp`, `code/windows/tab/puttytab.rc`, `code/windows/tab/search.h`, `code/windows/tab/terminaltext.h`)。
  - **その他**:
    - `code/settings.c` の冗長な証明書設定代入を削除、`packager/build.cmd`・テストスクリプト (`tools/Test-PuTTYCAC*.ps1`, `code/test/sclog/CMakeLists.txt`) を更新。
- **バージョン更新 (`0.85.3+rv20260820.p2`)**:
  - `code/version.h`: `RELEASE` / `TEXTVER` を `0.85.3+rv20260820.p2`、`BINARY_VERSION` を `0,85,3,2` に更新。

## `0.85.3+rv20260820.p3` (2026-12-06)
- **`feat/session-bind` の取り込み（OpenSSH `session-bind@openssh.com` クライアント対応およびエージェント接続の永続化）**:
  - **鍵交換層〜認証層・接続層への配管**:
    - `code/ssh/transport2.h`, `code/ssh/kex2-client.c`, `code/ssh/transport2.c`, `code/ssh/ppl.h`: 非 GSSAPI の初回鍵交換における `ssh_key_verify()` 成功直後に `initial_hostkey_blob`（`ssh_key_public_blob(s->hkey, ...)`）と `initial_kex_sig`（`strbuf_dup(s->sigdata)`）を不変フィールドとして保存し、`ssh2_transport_free()` での解放と `ssh2_transport_get_session_bind_info()` を実装。
    - `code/ssh/connection2.h`, `code/ssh/connection2.c`, `code/ssh/ssh.c`: `ssh2_connection_set_transport_layer()` を追加し、`ssh_no_userauth` 有効時も含め接続層から初回 KEX 情報を参照できるよう配線。
  - **メッセージビルダー・認証時送信・エージェント接続の永続化**:
    - `code/ssh.h`, `code/ssh/common.c`: `SSH_AGENT_SESSION_BIND_EXT`（`"session-bind@openssh.com"`）および `ssh2_agent_build_session_bind()` を追加。
    - `code/ssh/userauth2-client.c`: `list-extended` や `SSH2_AGENTC_REQUEST_IDENTITIES` より前に `is_forwarding = false` で送信。さらに接続単位でバインドを保持する標準 OpenSSH `ssh-agent` 系とも完全互換動作するよう、`session-bind@openssh.com`・`list-extended`・`SSH2_AGENTC_REQUEST_IDENTITIES`・`SSH2_AGENTC_SIGN_REQUEST` を単一の `agent_connect()` ストリームソケット上で連続実行する永続接続化を実装（`WM_COPYDATA` のみの環境や拡張で即切断する非準拠エージェントは `agent_query()` へ自動フォールバック、`SSH_AGENT_EXTENSION_FAILURE` (`28`) 等の明示拒否時はフェイルクローズ）。
  - **エージェント転送チャネル対応**:
    - `code/ssh/agentf.c`, `code/ssh/connection2-client.c`: 名前付きパイプのストリーム経路（`agent_connect()`）と `agent_query()` フォールバック経路の双方に対応した `agentf_new_bound()` を追加。チャネル先頭で `is_forwarding = true` を送信して応答を消費するまでバックプレッシャ付きでバッファリングし、`SSH_AGENT_EXTENSION_FAILURE`・不正長フレーム・バインド完了前切断時は `sshfwd_initiate_close()` でフェイルクローズ。既存の `agentf_new()` は SSH-1 / `sshserver` 互換のため維持。
  - **単体テスト**:
    - `code/test/test_session_bind.c`, `code/CMakeLists.txt`: ワイヤエンコード、ストリーム/フォールバック状態機械、分割/結合受信、遅延 EOF、フェイルクローズを検証する `test_session_bind`（`stubs/no-iso2022.c` リンク付き）を追加。
- **FIDO2 同一 RP ID 複数鍵対応・暗号化鍵インポート・`puttyimp` 修正**:
  - `code/cert/cert_fido.h`, `code/cert/cert_portable.c`: `FIDO_REG_RPIDS`（`RpIds`）、`cert_fido_update_cache_ex()`、`cert_fido_resolve_rpid()` を追加し、同一 RP ID（`ssh:` 等）を共有する複数の FIDO2 資格情報を決定的な一意キー ID（`<rp_id> [<hash>]`）で分離管理しつつ、4 サブキー（`PubKeyBlobs`, `CredIdBlobs`, `UserVerification`, `RpIds`）の原子的更新・ロールバックを実装。
  - `code/cert/cert_fido.c`: `cert_fido_sign()` と `fido_delete_key()` で `RpIds` から実 RP ID を解決するよう修正、署名時の既定ユーザー検証ポリシーを `WEBAUTHN_USER_VERIFICATION_REQUIREMENT_PREFERRED` に調整、`fido_clear_keys()` に `FIDO_REG_RPIDS` の削除を追加。さらに `fido_import_openssh_key()` に `CredUIPromptForCredentialsW` によるパスフレーズ入力・リトライ処理を追加し、パスフレーズ保護された OpenSSH FIDO2 秘密鍵ファイルの取り込みに対応。
  - `code/windows/puttyimp.c`: `fido_cred_prot()`（`FIDO_CRED_PROT_UV_REQUIRED` / `FIDO_CRED_PROT_UV_OPTIONAL` / 既定）を `WEBAUTHN_USER_VERIFICATION_*` 定数へ変換してから `cert_fido_update_cache()` へ渡すよう修正。
- **バージョン更新 (`0.85.3+rv20260820.p3`)**:
  - `code/version.h`: `RELEASE` / `TEXTVER` を `0.85.3+rv20260820.p3`、`BINARY_VERSION` を `0,85,3,4` に更新（`SSHVER` は `-Release-0.85-3` を維持）。

## `0.85.3+rv20260820.p4` (2026-12-07)
- **`session-bind@openssh.com` 実装の `#ifdef PUTTY_CAC` ガード統一**:
  - fork 元（`NoMoreFood/putty-cac`）の本家 PuTTY 追従方針に合わせ、`code/CMakeLists.txt`（`if(PUTTY_CAC)`）・`code/ssh.h`・`code/ssh/common.c`・`code/ssh/transport2.{h,c}`・`code/ssh/kex2-client.c`・`code/ssh/ppl.h`・`code/ssh/connection2.{h,c}`・`code/ssh/connection2-client.c`・`code/ssh/ssh.c`・`code/ssh/agentf.c`・`code/ssh/userauth2-client.c` の関連変更をすべて `#ifdef PUTTY_CAC` 内に統一し、`PUTTY_CAC=OFF` 時に本家と同一挙動となるよう整理。
- **`session-bind@openssh.com` の SEI CERT C 準拠ハードニング**:
  - `code/ssh/agentf.c`: `agentf_handle_bind_reply()` で実応答長との完全一致（`replylen == 4 + msglen`）を検証し、`agentf_plug_receive()` をヘッダ先読みによる上限付きフレーミングへ変更。`agentf_try_bind()` を分離して `agentf_try_forward()` を `void` のまま維持。
  - `code/ssh/userauth2-client.c`: `session-bind` 応答の `msglen`・実長一致検証を追加し、`ssh2_userauth_agent_receive()` をヘッダ先読みによる上限付きフレーミングへ変更、`ssh2_userauth_agent_query()` の永続ソケット送信前 `5 <= req->len <= AGENT_MAX_MSGLEN` チェックを追加。さらに `ssh2_userauth_send_session_bind()` を分離してコルーチン `crWaitUntilV` を跨ぐローカル変数を排除。
  - `code/ssh/transport2.c`, `code/ssh/connection2.c`: `ssh2_transport_get_session_bind_info()` の出力ポインタ NULL ガードおよび `ssh2_connection_set_transport_layer()` の vtable `assert` を追加。
  - `code/test/test_session_bind.c`: プロトコル配列を `unsigned char` に統一、テスト用変数の `g_` 接頭辞を除去し、不正長チャンク・切り詰め応答・余剰バイト応答のテストケースを追加。
- **バージョン更新 (`0.85.3+rv20260820.p4`)**:
  - `code/version.h`: `RELEASE` / `TEXTVER` を `0.85.3+rv20260820.p4`、`BINARY_VERSION` を `0,85,3,5` に更新（`SSHVER` は `-Release-0.85-3` を維持）。

## `0.85.3+rv20260820.p5` (2026-12-09)
- **上流レビュー指摘に基づく `session-bind@openssh.com` ストリーム限定・フェイルクローズ強化**:
  - `code/ssh/common.c`: `ssh2_agent_build_session_bind()` に `AGENT_MAX_MSGLEN` 超過時 `NULL` 返却チェックを追加。
  - `code/ssh/agentf.c`, `code/ssh/connection2-client.c`, `code/ssh.h`: ストリーム専用の `agentf_bound`（`agentf_new_bound(c, logctx, bind_req)`）を分離し、`agent_connect()` 失敗時は `NULL` を返却して `agent_query()` 経路への `session-bind@openssh.com` 送信フォールバックを撤去。過大リクエストは転送拒否し、ストリーム非対応エージェントではバインド無し `agentf_new(sc)` にフォールバック。
  - `code/ssh/userauth2-client.c`: `UserauthAgentMode`（`AGENT_CONN_UNINIT`, `AGENT_CONN_STREAM`, `AGENT_CONN_STREAM_DEAD`, `AGENT_CONN_LEGACY_QUERY`）を導入し、`agent_query()` 経路での `session-bind` 送信・バインド済みログ出力を抑止。認証途中のストリーム切断・エラー時は未バインド `agent_query()` へフォールバックせず `AGENT_CONN_STREAM_DEAD` へ遷移してフェイルクローズするよう修正（`list-extended` / `REQUEST_IDENTITIES` 経路も `!s->done_agent` で保護）。
  - `code/test/test_session_bind.c`, `code/CMakeLists.txt`: `stubs/null-seat.c` をリンクし、`UserauthHarness` を用いた非ストリーム時スキップ・ストリーム再利用・バインド前/認証途中切断時フェイルクローズ・転送フォールバックの単体テストを追加。
- **バージョン更新 (`0.85.3+rv20260820.p5`)**:
  - `code/version.h`: `RELEASE` / `TEXTVER` を `0.85.3+rv20260820.p5`、`BINARY_VERSION` を `0,85,3,6` に更新（`SSHVER` は `-Release-0.85-3` を維持）。

## `0.85.3+rv20260820.p6` (2026-12-13)
- **上流向け `session-bind@openssh.com` セキュリティ・メモリ安全性強化の移植**:
  - `code/ssh/connection2-client.c`: ホスト鍵署名利用可能時に `agentf_new_bound()` が失敗した場合、非バインド `agentf_new()` へフォールバックせず `SSH2_OPEN_CONNECT_FAILED` でフェイルクローズするよう変更。
  - `code/ssh/agentf.c`: `sshfwd_initiate_close()` 同期解放に伴う Use-After-Free 再入を防ぐため、`bind_req` 初回送信 (`agentf_bound_send_bind_cb`) および `AFB_DONE` 遷移後の `inbuffer` / `eof` フラッシュ (`agentf_bound_flush_cb`) をトップレベルコールバックへ遅延化。また `AFB_PENDING` 中の `inbuffer` 上限を `AGENT_MAX_MSGLEN` に制限、`SSH_AGENT_SUCCESS`/`FAILURE` 応答の `msglen == 1` 必須化、`AFB_DONE` 異常切断時の `agentf_bound_fail_close()` 統一、および `sk_socket_error()` を含むエラーログ改善を実施。
  - `code/ssh/userauth2-client.c`, `code/ssh/kex2-client.c`: `change_username` 再試行ループで `AGENT_CONN_STREAM_DEAD` を維持するよう修正、鍵 0 件時の早期ソケットクローズ追加、`SSH_AGENT_SUCCESS`/`FAILURE` の `msglen == 1` チェック追加、待機外受信および余剰バイト付き応答時のフェイルクローズ化、`agent_connect()` 失敗時の `sk_socket_error()` ログ出力改善、および初回署名保存時の `s->sigdata.len > 0` ガードを追加。
  - `code/CMakeLists.txt`, `code/test/test_session_bind.c`: `test_session_bind` から重複する `stubs/null-seat.c` を削除（`stubs/no-iso2022.c` は維持）し、遅延送信／再入フラッシュ・バッファ上限・不正応答長・待機外／余剰バイト受信・鍵 0 件クローズ・`change_username` 再試行を含む全 18 項目の単体テストへ拡充。
- **バージョン更新 (`0.85.3+rv20260820.p6`)**:
  - `code/version.h`: `RELEASE` / `TEXTVER` を `0.85.3+rv20260820.p6`、`BINARY_VERSION` を `0,85,3,7` に更新（`SSHVER` は `-Release-0.85-3` を維持）。
