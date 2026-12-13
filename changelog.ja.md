# Changelog (`mod-d2ddw`)

## Overview
`putty-cac` (`master` / PuTTY 0.85 ベース `e950433`) から新規作成した `mod-d2ddw` ブランチに、`putty-d2ddw/patch/d2ddw.diff`（Direct2D / DirectWrite 描画対応等）を統合した。

## Changes
- **`d2ddw.diff` 機能の統合**:
  - Direct2D / DirectWrite 描画実装 (`windows/d2ddw.cpp`, `windows/d2ddw.h`, `windows/window.c`, `cmake/platforms/windows.cmake`)
  - ハイパーリンク表示対応 (`terminal/terminal.c`, `terminal/terminal.h`, `putty.h`)
  - ISO-2022 対応 (`iso2022.c`, `iso2022.h`)、ローカライズ (`windows/winl10n.c`, `windows/*.lng` Shift-JIS, `unix/uxl10n.c`)、INI 設定保存・背景/半透明関連拡張 (`windows/storage.c`, `windows/pageant.c`, `windows/config.c` 等)
  - ADB バックエンド追加 (`otherbackends/adb.c`, `otherbackends/CMakeLists.txt`, `be_list.c`)
  - ※ `putty-cac` に存在しない `doc/licence.but` の変更は除外。
- **PuTTY-CAC / PuTTY 0.85 とのマージ・互換性修正**:
  - `CMakeLists.txt`, `putty.h`, `terminal/terminal.c`, `windows/dialog.c`, `windows/pageant.c`, `windows/platform.h`, `windows/window.c` のコンフリクトを解消し、`#ifdef PUTTY_CAC`（CAC/CAPI/PKCS/FIDO/PuTTYtab 等）と `d2ddw` 拡張を共存させた。
  - `code/putty.h`: PuTTY 0.85 の `ATTR_ACTCURS` / `ATTR_PASCURS` / `ATTR_RIGHTCURS` を維持しつつ、`TDATTR_MASK` を `0x80000000ULL` として `TATTR_URLMASK` (64bit) と両立。
  - `code/windows/window.c`: `wintw_draw_cursor` の `ATTR_PASCURS` / `ATTR_ACTCURS` に D2D 描画および `#ifndef D2D` 分岐を適用し、`IMR_DOCUMENTFEED` の廃止メンバー `dispcursx` / `dispcursy` を `curs.x` / `curs.y - disptop`（範囲ガード付き）へ更新。
  - `code/windows/tab/terminaltext.h`: `<commdlg.h>` を事前インクルードし、`platform.h` 読み込み後に l10n/Win32 再定義マクロ（`MessageBoxA`, `CreateWindowExA`, `DialogBoxParamA`, `CreateDialogParamA`, `sprintf`, `_vsnprintf`, `vsnprintf`, `GetOpenFileNameA`, `GetSaveFileNameA`）を `#undef` して `puttytab` (C++) との干渉を解消。
- **履歴・ADR**:
  - `mod-ranvis` から `.agent_history.md` を取り込み、`d2ddw.diff` 統合時の知見を追記。

## `mod-ranvis` (`ranvis2`) 未適用機能の統合
- **UI・色設定拡張**:
  - カラー設定のサンプルテキストプレビュー (`windows/config-sample-text.h`)、HSL 色空間ユーティリティ (`utils/colourspace.h`)、遅延初期化コントロール (`windows/controls-lazy.h`)、および関連ダイアログ・コントロール拡張 (`dialog.c`, `windows/controls.c`, `windows/dialog.c`, `windows/putty-common.rc2`, `windows/puttygen.c`, `windows/puttygen.rc`) を統合。
- **Pageant / PSCP / PSFTP / SSH**:
  - Pageant の `-reencrypt_on` / `--reencrypt-on`、リクエスト確認メニュー (`IDM_CONFIRM_REQUEST`)、確認遅延設定 (`windows/pageant.c`, `pageant.c`, `pageant.h`) を統合し、`PUTTY_CAC` 固有メニュー ID (`0x0100`..`0x01A0`) と共存。
  - PSCP / PSFTP の転送帯域制限 (`ssh/xferlimit.c`, `ssh/xferlimit.h`, `pscp.c`, `psftp.c`, `ssh/sftp.c`)、`ssh_connection_sharing_ask`、`no_dbackspace` 3状態化、`query_end` を統合。
- **INI 管理近代化とストレージ統合**:
  - `windows/ini.c` / `windows/ini.h` / `stubs/no-ini.c` / `windows/utils/app_conf.c` を導入し、`-ini` / `-no-ini` オプション・JumpList・Host CA の INI 読み書きを `windows/storage.c` / `windows/pageant.c` / `windows/plink.c` / `windows/sftp.c` / `windows/pterm.c` / `windows/putty.c` に統合（`putty_sample.ini` 更新、`d2ddw` 固有 `pvkey_str` 等の設定を保持）。
- **ローカライズ (UTF-16LE BOM) と ISO-2022 分離**:
  - 旧 Shift-JIS 形式の `code/windows/*.lng` および旧 `code/iso2022.{c,h}` を削除。
  - UTF-16LE BOM + CRLF 形式の `windows/winl10n.c` / `winl10n.h` / `windows/lang/0411/*.lng` を導入し、`code/windows/lang/0411/putty.lng` に `d2ddw` / ADB / Hyperlink 固有の 76 キーを統合。
  - `utils/iso2022.c` / `utils/iso2022.h` / `utils/iso2022_wc.c` / `stubs/no-iso2022.c` へ分離し、`terminal/terminal.c`・`ldisc.c`・`windows/unicode.c` を更新。
- **ウィンドウ半透明・壁紙・IME・タスク切替・競合解消**:
  - `windows/wtrans.{c,h}`（ウィンドウ透過）、`windows/winwallp.{c,h}`（壁紙）、`switch_skip_min`（Ctrl+Tab で最小化ウィンドウをスキップ）、`query_end`、`wndproc_document_feed` を `windows/window.c` に統合。
  - 3-way マージに伴う `conf.h` 重複 `CONF_OPTION` 整理、`putty.h` / `windows/platform.h` の旧宣言整理、`windows/CMakeLists.txt` の `winl10n.c` 重複およびリンク順修正、`window.c` 内の `wtrans_activate` 配置・`general_textout2`/`dw_general_textout2`・`ExtTextOutW2` 重複・コメント入れ子・`close_session(wgs)`/`logevent(wgs->logctx, ...)`、`tab/terminaltext.h` の `#undef` を修正し、`d2ddw` と `PUTTY_CAC` の全機能を共存。
  - `.agent_history.md` に 3-way マージ時の知見を 1 行追記。
- **クリーンアップ・初期化/IME修正・バージョン更新 (`0.85.3.0p2026111701`)**:
  - `code/version.h`: バージョン表記を `0.85.3.0p2026111701` へ更新。
  - `code/windows/unicode.c`: `cp_list` 内の重複していた 13 エントリ（`UTF-8 (CJK)` 等）を削除。
  - `code/terminal/terminal.c`: `term_input_data_from_unicode` 末尾の重複 `iso2022_settranschar(..., 1)` および `term_translate` 先頭のシャドウイングされていた不要な `iso2022` 初期化を削除。
  - `code/windows/window.c`: `WinMain` で `d2d_init` / `init_fonts` を `term_init` の前へ移動して `ucsdata` を事前初期化し、`VK_PROCESSKEY`/`VK_PACKET` の `TranslateMessage` 呼び出し（`~(LPARAM)0x2000` と `MSG` 初期化）・`wndproc_document_feed`（`term_dispcursy` 範囲ガードおよび `dwTargetStrLen`）・`WM_KEYUP` 処理（本家 PuTTY 0.85 準拠）を整備。
  - `code/windows/winl10n.c`: リネームされた実行ファイルでも `appname` ベース（`PuTTY.lng` 等）へフォールバックするよう `get_lng_file_path()` を修正。
- **TSF (Text Services Framework) サポート導入・インライン変換対応 (`0.85.3.0p2026111702`)**:
  - `code/version.h`: バージョン表記を `0.85.3.0p2026111702` へ更新。
  - `code/conf.h`, `code/windows/config.c`, `code/windows/lang/0411/putty.lng`: `CONF_use_tsf`（既定 `true`）・Window/Behaviour チェックボックス・日本語訳を追加し、設定または TSF 初期化失敗時は IMM32 へ自動フォールバック。
  - `code/windows/tsf.h`, `code/windows/tsf.cpp`, `code/windows/window.c`, `code/windows/win-gui-seat.h`, `code/windows/CMakeLists.txt`: `ITfThreadMgr` / `ITextStoreACP` / `ITfContextOwnerCompositionSink` / `ITfTextEditSink` / `ITfCompartmentEventSink` / `ITfKeystrokeMgr` / `ITfDisplayAttributeMgr` を実装し、IME ON/OFF 同期・部分確定 (`ShiftStart`)・`GetTextExt` 候補窓追従・`VK_PROCESSKEY`/`VK_PACKET` 共存・`WM_IME_*` 排他制御・`puttytab` の `WinGuiSeat` レイアウト整合を維持。
  - `code/putty.h`, `code/terminal/terminal.c`, `code/windows/d2ddw.cpp`, `code/test/test_terminal.c`: `term_set_preedit_text_w` と `ATTR_PREEDIT_MASK`（点線/実線/太実線下線）による Direct2D インライン未確定描画、`preedit` 空文字・右端クランプ・`UCSWIDE` 境界ガード、および単体テスト `test_preedit` を追加。
- **GDI 描画コードからの完全脱却・ARM64 ビルド対応 (`0.85.3.0p2026111703`)**:
  - `code/version.h`: バージョン表記を `0.85.3.0p2026111703` へ更新。
  - `code/windows/d2ddw.cpp`, `code/windows/d2ddw.h`, `code/windows/window.c`: `dw_fontface` の `IDWriteGdiInterop::CreateFontFromLOGFONT` 依存を廃止し、`IDWriteFactory::GetSystemFontCollection` による DirectWrite ネイティブ取得（ローカライズ名およびフォールバック対応）と `dw_init_with_metrics` へ移行。取り消し線・手動下線 (`d2d_draw_hline_fg`)、文字幅判定 (`dw_char_width`)、および `WM_PAINT` 再描画を D2D/DW 化し、`icon_create` の WIC リーク修正・8-bit パレット処理整理・IMM32 用 `lfontw` グローバル廃止を実施。
  - `code/windows/controls.c`, `code/windows/sizetip.cpp` (`sizetip.c` 置換), `code/windows/CMakeLists.txt`: フォント選択ダイアログに `CF_TTONLY` と `GetDpiForWindow`/`GetDpiForSystem` を適用し、リサイズ時のサイズチップを Direct2D/DirectWrite 自己完結実装 (`sizetip.cpp`) へ刷新。
  - `code/windows/window.c`, `code/windows/win-gui-seat.h`, `code/windows/winwallp.h` (`winwallp.c` 削除), `code/cmake/platforms/windows.cmake`: `#ifdef D2D` / `#ifndef D2D`、旧 GDI 描画・壁紙 (`xtrans_*` / `bg_WndProc` / `ExtTextOutW2`) および `WinGuiSeat` の GDI フィールド、`/DD2D` マクロを削除し、RTF コピーのカラーテーブル生成を `wgs->colours[]` 参照へ変更。
  - `code/windows/tsf.cpp`: `#include <atlbase.h>` 依存を自前 `CComPtr` テンプレートに置き換え、`atls.lib` 未導入の ARM64 Windows 環境でのビルドに対応。
- **ATL (`<atlbase.h>`) 復元 (`0.85.3.0p2026111704`)**:
  - `code/version.h`: バージョン表記を `0.85.3.0p2026111704` へ更新。
  - `code/windows/tsf.cpp`: ARM64 用 `atls.lib` 導入に伴い、自前 `CComPtr` 互換コードを削除して標準の `<atlbase.h>` に復元。
  - `.agent_history.md`: ARM64 用 ATL 導入済み環境に関する記録を更新。
- **タイトルバー フォントサイズ調整 UI ＆ `Ctrl + ホイール` プレビュー**:
  - `code/windows/fontzoom.h`, `code/windows/fontzoom.cpp`, `code/windows/CMakeLists.txt`: タイトルバー右上（最小化ボタンの左）に追従オーバーレイ（`pt` 入力ボックス＋スピンボタン）を配置し、フォーカス時の `Ctrl + +` / `-` / `0` / `↑↓` / `Enter` / `Esc` 操作および最大化時の無効化を実装。
  - `code/windows/fontzoom.cpp`, `code/windows/d2ddw.cpp`, `code/windows/d2ddw.h`: ホバー時の `Ctrl + マウスホイール` で OS 選択枠風の半透明プレビュー枠を表示し、`Ctrl` キー解放時に行・列数を維持したままフォント変更とウィンドウリサイズを確定する機構（および描画用フォントを破壊しないセル計測 `dw_measure_cell_for_pt`）を追加。
- **ドラッグ型フォントスポイト機能 ＆ `Duplicate Session` フォントズーム引き継ぎ**:
  - `code/windows/fontzoom.h`, `code/windows/fontzoom.cpp`: タイトルバー右上のフォントサイズ入力ボックスの左隣にドラッグ型スポイトボタン（`PuTTYFontPickBtn`）を追加し、同クラスの別 PuTTY ウィンドウ上での青枠ハイライトとドロップによるフォント取得を実装。
  - `code/windows/window.c`, `code/windows/win-gui-seat.h`: `RegisterWindowMessage` と `WM_COPYDATA` により、同一バージョン間で `CONF_font` / `CONF_widefont` / `CONF_altfont` および D2D/DirectWrite 拡張項目（`font_quality`, `rendering_mode`, `gamma`, `enhanced_contrast`, `cleartype_level`, `line_gap`, `baseline_offset`, `baseline_offset_fw`, `bold_style`, `font_zoom_delta`）を吸い出して即時反映する処理を実装。また、`IDM_DUPSESS` の共有メモリ引き継ぎに `font_zoom_delta` を含め、`Duplicate Session` 時も現在のフォントサイズを引き継ぐよう修正。
  - `code/windows/sizetip.cpp`, `code/windows/platform.h`, `code/windows/window.c`, `code/windows/win-gui-seat.h`: サイズ変更時の自動消去付きフォントサイズツールチップ（`ShowFontTip` / `HideFontTip`）と `WinGuiSeat` 末尾への `font_zoom_delta` / `font_zoom` 統合を追加。
- **Direct2D / DirectWrite 差分描画・パフォーマンス改善・透過時カーソル色修正**:
  - `code/windows/d2ddw.cpp`, `code/windows/d2ddw.h`, `code/windows/window.c`: オフスクリーン保持用 `ID2D1BitmapRenderTarget`（`d2dBRT`）を導入し、毎フレームの全画面クリア・全セル `ATTR_INVALID` 化を撤廃して変更セル／ランのみの差分描画へ移行（リサイズ・壁紙/パレット/フォント/フォーカス透過率変更・`WM_DISPLAYCHANGE` 時のみ `d2d_invalidate()` による全画面再描画を実施、`WM_PAINT` 再露出時は保持ビットマップを `d2d_present()` で 1 回 `DrawBitmap` 転送）。
  - `code/windows/d2ddw.cpp`, `code/windows/window.c`: `dw_textout()` でサブラン矩形へ `PushAxisAlignedClip` 適用、結合文字（`TATTR_COMBINING`）を除くセル／ラン単位の透過背景クリア＋`wp_draw_impl()`（角丸なし）＋`ETO_OPAQUE` 塗りつぶし（`d2dSCBbg` 退避復元付き）、`BG_FILE_DESKTOP` オフセット修正、アクティブブロックカーソルへの `ALPHA_CURSOR` 適用、カーソル描画境界補正（1px はみ出し防止）、URL ホバー時の差分 `ATTR_INVALID` 化を実装。
  - `code/windows/d2ddw.cpp`: `dw_textout()` の `wlen = 256` 毎フレームリセットによる配列再確保および `GetGlyphs` との容量不整合を修正し、カラー絵文字描画の `IDWriteColorGlyphRunEnumerator1` COM リークを解消。
- **不要 GDI 由来コード・デッドコード削除**:
  - `code/windows/window.c`: `do_text_internal()` から未使用の `nfont`（`switch (lattr)` / `ATTR_NARROW` / `CSET_OEMCP` 分岐含む）および `xoffset` を削除し、`init_fonts()` の `wgs->und_mode = UND_FONT` 代入と `wgs->und_mode == UND_LINE` の死に分岐を削除（`VT_POORMAN` 時の `lattr = LATTR_WIDE` は維持）。
  - `code/windows/win-gui-seat.h`, `code/windows/d2ddw.h`: 未使用の `FONT_*` マクロ・コメントアウトされた旧宣言群・未参照の `extern int offset_width, offset_height;` を削除（`puttytab` の構造体レイアウト互換のため `enum UnderlineMode` と `WinGuiSeat.und_mode` は維持）。
  - `code/windows/d2ddw.cpp`: `d2d_clear()` 内の `return;` 以降の到達不能な旧ボーダー／余白描画コードおよびファイル先頭のコメントアウトされた旧宣言群を削除。
- **ドキュメント更新 (`README.md`, `README.ja.md`)**:
  - `README.ja.md` を新規作成し、`README.md` と合わせて PuTTY CAC Ex（`mod-ranvis` / `mod-d2ddw` ブランチ構成、ライセンス、動作要件、ビルド手順）向けに内容を刷新。
- **バージョン更新 (`0.85.3+rv20260820.d2ddw20261119.p1`)**:
  - `code/version.h`: `TEXTVER` を `Release 0.85.3+rv20260820.d2ddw20261119.p1`、`BINARY_VERSION` を `0,85,3,2` に更新（`SSHVER` は `-Release-0.85-3` を維持）。

## `0.85.3+rv20260820.d2ddw20261121.p2` (2026-11-21)
- **`master` (`0.85.3+rv20260820.p2`) 経由で upstream (`NoMoreFood/putty-cac`, `45ca036..85786e6`) の変更を取り込み**:
  - **証明書・FIDO2 / PKCS#11 / CAPI / SSH 認証**:
    - `code/contrib/libfido2/lib/*/cbor.lib` を更新し、`puttyimp` のビルド・UAC マニフェスト埋め込み (`code/windows/puttyimp.rc`) およびプラットフォーム別 MSI コンポーネント GUID (`code/windows/installer.wxs`) を修正。
    - FIDO2 資格情報キャッシュの同期更新・Credential ID による削除・デバイス ID 解析・ポータブル設定エクスポートの競合を修正 (`code/cert/cert_fido.c`, `code/cert/cert_portable.c`, `code/windows/puttyimp.c`, `code/config.c`)。
    - PKCS#11 楕円曲線鍵検索、プロバイダ PIN キャッシュ、X.509v3 / Raw Public Key ネゴシエーションと署名処理を整理・修正 (`code/cert/cert_pkcs.c`, `code/cert/cert_capi.c`, `code/cert/cert_common.c`, `code/crypto/ecc-ssh.c`, `code/crypto/rsa.c`, `code/ssh/userauth2-client.c`, `code/ssh/transport2.c`)。
  - **Pageant**:
    - プロバイダ登録をローカル管理チャネル (`PAGEANT_PROVIDER_COPYDATA_ID`) に制限し、記憶プロバイダ永続化・鍵表示・クリップボードコピー処理を整理 (`code/pageant.c`, `code/pageant.h`, `code/windows/pageant.c`, `code/windows/agent-client.c`)。
  - **PuTTYTab**:
    - 検索ショートカットおよび URL クリック・DBCS 検索オフセット処理を修正 (`code/windows/tab/puttytab.cpp`, `code/windows/tab/puttytab.rc`, `code/windows/tab/search.h`, `code/windows/tab/terminaltext.h`)。
  - **その他**:
    - `code/settings.c` の冗長な証明書設定代入を削除、テストスクリプト (`tools/Test-PuTTYCAC*.ps1`, `code/test/sclog/CMakeLists.txt`) を更新（`packager/build.cmd` は `mod-d2ddw` の `build.ps1` ラッパーを維持）。
- **バージョン更新 (`0.85.3+rv20260820.d2ddw20261121.p2`)**:
  - `code/version.h`: `RELEASE` / `TEXTVER` を `0.85.3+rv20260820.d2ddw20261121.p2`、`BINARY_VERSION` を `0,85,3,3` に更新（`SSHVER` は `-Release-0.85-3` を維持）。

## `0.85.3+rv20260820.d2ddw20261206.p3` (2026-12-06)
- **OpenSSH `session-bind@openssh.com` クライアント対応およびエージェント接続の永続化**:
  - **鍵交換層〜認証層・接続層への配管**:
    - `code/ssh/transport2.h`, `code/ssh/kex2-client.c`, `code/ssh/transport2.c`, `code/ssh/ppl.h`: 非 GSSAPI の初回鍵交換における `ssh_key_verify()` 成功直後に `initial_hostkey_blob`（`ssh_key_public_blob(s->hkey, ...)`）と `initial_kex_sig`（`strbuf_dup(s->sigdata)`）を不変フィールドとして保存し、`ssh2_transport_free()` での解放と `ssh2_transport_get_session_bind_info()` を実装。
    - `code/ssh/connection2.h`, `code/ssh/connection2.c`, `code/ssh/ssh.c`: `ssh2_connection_set_transport_layer()` を追加し、`ssh_no_userauth` 有効時も含め接続層から初回 KEX 情報を参照できるよう配線。
  - **メッセージビルダー・認証時送信・エージェント接続の永続化**:
    - `code/ssh.h`, `code/ssh/common.c`: `SSH_AGENT_SESSION_BIND_EXT`（`"session-bind@openssh.com"`）および `ssh2_agent_build_session_bind()` を追加。
    - `code/ssh/userauth2-client.c`: `list-extended` や `SSH2_AGENTC_REQUEST_IDENTITIES` より前に `is_forwarding = false` で送信。さらに接続単位でバインドを保持する標準 OpenSSH `ssh-agent` 系とも完全互換動作するよう、`session-bind@openssh.com`・`list-extended`・`SSH2_AGENTC_REQUEST_IDENTITIES`・`SSH2_AGENTC_SIGN_REQUEST` を単一の `agent_connect()` ストリームソケット上で連続実行する永続接続化を実装（`WM_COPYDATA` のみの環境や拡張で即切断する非準拠エージェントは `agent_query()` へ自動フォールバック、`SSH_AGENT_EXTENSION_FAILURE` (`28`) 等の明示拒否時はフェイルクローズ）。
  - **エージェント転送チャネル対応**:
    - `code/ssh/agentf.c`, `code/ssh/connection2-client.c`: 名前付きパイプのストリーム経路（`agent_connect()`）と `agent_query()` フォールバック経路の双方に対応した `agentf_new_bound()` を追加。チャネル先頭で `is_forwarding = true` を送信して応答を消費するまでバックプレッシャ付きでバッファリングし、`SSH_AGENT_EXTENSION_FAILURE`・不正長フレーム・バインド完了前切断時は `sshfwd_initiate_close()` でフェイルクローズ。既存の `agentf_new()` は SSH-1 / `sshserver` 互換のため維持。
  - **単体テスト**:
    - `code/test/test_session_bind.c`, `code/CMakeLists.txt`: ワイヤエンコード、ストリーム/フォールバック状態機械、分割/結合受信、遅延 EOF、フェイルクローズを検証する `test_session_bind`（`mod-d2ddw` 用に `stubs/no-iso2022.c` をリンク）を追加。
- **FIDO2 同一 RP ID 複数鍵対応・暗号化鍵インポート・`puttyimp` 修正**:
  - `code/cert/cert_fido.h`, `code/cert/cert_portable.c`: `FIDO_REG_RPIDS`（`RpIds`）、`cert_fido_update_cache_ex()`、`cert_fido_resolve_rpid()` を追加し、同一 RP ID（`ssh:` 等）を共有する複数の FIDO2 資格情報を決定的な一意キー ID（`<rp_id> [<hash>]`）で分離管理しつつ、4 サブキー（`PubKeyBlobs`, `CredIdBlobs`, `UserVerification`, `RpIds`）の原子的更新・ロールバックを実装。
  - `code/cert/cert_fido.c`: `cert_fido_sign()` と `fido_delete_key()` で `RpIds` から実 RP ID を解決するよう修正、署名時の既定ユーザー検証ポリシーを `WEBAUTHN_USER_VERIFICATION_REQUIREMENT_PREFERRED` に調整、`fido_clear_keys()` に `FIDO_REG_RPIDS` の削除を追加。さらに `fido_import_openssh_key()` に `CredUIPromptForCredentialsW` によるパスフレーズ入力・リトライ処理を追加し、パスフレーズ保護された OpenSSH FIDO2 秘密鍵ファイルの取り込みに対応。
  - `code/windows/puttyimp.c`: `fido_cred_prot()`（`FIDO_CRED_PROT_UV_REQUIRED` / `FIDO_CRED_PROT_UV_OPTIONAL` / 既定）を `WEBAUTHN_USER_VERIFICATION_*` 定数へ変換してから `cert_fido_update_cache()` へ渡すよう修正。
  - `packager/build.ps1`: `$MasterTargets` と `$ExpectedExeNames` に `puttyimp` / `puttyimp.exe` を追加。
- **バージョン更新 (`0.85.3+rv20260820.d2ddw20261206.p3`)**:
  - `code/version.h`: `RELEASE` / `TEXTVER` を `0.85.3+rv20260820.d2ddw20261206.p3`、`BINARY_VERSION` を `0,85,3,4` に更新（`SSHVER` は `-Release-0.85-3` を維持）。

## `0.85.3+rv20260820.d2ddw20261207.p4` (2026-12-07)
- **`session-bind@openssh.com` 実装の `#ifdef PUTTY_CAC` ガード統一**:
  - fork 元（`NoMoreFood/putty-cac`）の本家 PuTTY 追従方針に合わせ、`code/CMakeLists.txt`（`if(PUTTY_CAC)`）・`code/ssh.h`・`code/ssh/common.c`・`code/ssh/transport2.{h,c}`・`code/ssh/kex2-client.c`・`code/ssh/ppl.h`・`code/ssh/connection2.{h,c}`・`code/ssh/connection2-client.c`・`code/ssh/ssh.c`・`code/ssh/agentf.c`・`code/ssh/userauth2-client.c` の関連変更をすべて `#ifdef PUTTY_CAC` 内に統一し、`PUTTY_CAC=OFF` 時に本家と同一挙動となるよう整理。
- **`session-bind@openssh.com` の SEI CERT C 準拠ハードニング**:
  - `code/ssh/agentf.c`: `agentf_handle_bind_reply()` で実応答長との完全一致（`replylen == 4 + msglen`）を検証し、`agentf_plug_receive()` をヘッダ先読みによる上限付きフレーミングへ変更。`agentf_try_bind()` を分離して `agentf_try_forward()` を `void` のまま維持。
  - `code/ssh/userauth2-client.c`: `session-bind` 応答の `msglen`・実長一致検証を追加し、`ssh2_userauth_agent_receive()` をヘッダ先読みによる上限付きフレーミングへ変更、`ssh2_userauth_agent_query()` の永続ソケット送信前 `5 <= req->len <= AGENT_MAX_MSGLEN` チェックを追加。さらに `ssh2_userauth_send_session_bind()` を分離してコルーチン `crWaitUntilV` を跨ぐローカル変数を排除。
  - `code/ssh/transport2.c`, `code/ssh/connection2.c`: `ssh2_transport_get_session_bind_info()` の出力ポインタ NULL ガードおよび `ssh2_connection_set_transport_layer()` の vtable `assert` を追加。
  - `code/test/test_session_bind.c`: プロトコル配列を `unsigned char` に統一、テスト用変数の `g_` 接頭辞を除去し、不正長チャンク・切り詰め応答・余剰バイト応答のテストケースを追加。
- **バージョン更新 (`0.85.3+rv20260820.d2ddw20261207.p4`)**:
  - `code/version.h`: `RELEASE` / `TEXTVER` を `0.85.3+rv20260820.d2ddw20261207.p4`、`BINARY_VERSION` を `0,85,3,5` に更新（`SSHVER` は `-Release-0.85-3` を維持）。

## `0.85.3+rv20260820.d2ddw20261209.p5` (2026-12-09)
- **上流レビュー指摘に基づく `session-bind@openssh.com` ストリーム限定・フェイルクローズ強化**:
  - `code/ssh/common.c`: `ssh2_agent_build_session_bind()` に `AGENT_MAX_MSGLEN` 超過時 `NULL` 返却チェックを追加。
  - `code/ssh/agentf.c`, `code/ssh/connection2-client.c`, `code/ssh.h`: ストリーム専用の `agentf_bound`（`agentf_new_bound(c, logctx, bind_req)`）を分離し、`agent_connect()` 失敗時は `NULL` を返却して `agent_query()` 経路への `session-bind@openssh.com` 送信フォールバックを撤去。過大リクエストは転送拒否し、ストリーム非対応エージェントではバインド無し `agentf_new(sc)` にフォールバック。
  - `code/ssh/userauth2-client.c`: `UserauthAgentMode`（`AGENT_CONN_UNINIT`, `AGENT_CONN_STREAM`, `AGENT_CONN_STREAM_DEAD`, `AGENT_CONN_LEGACY_QUERY`）を導入し、`agent_query()` 経路での `session-bind` 送信・バインド済みログ出力を抑止。認証途中のストリーム切断・エラー時は未バインド `agent_query()` へフォールバックせず `AGENT_CONN_STREAM_DEAD` へ遷移してフェイルクローズするよう修正（`list-extended` / `REQUEST_IDENTITIES` 経路も `!s->done_agent` で保護）。
  - `code/test/test_session_bind.c`, `code/CMakeLists.txt`: `stubs/null-seat.c` をリンクし、`UserauthHarness` を用いた非ストリーム時スキップ・ストリーム再利用・バインド前/認証途中切断時フェイルクローズ・転送フォールバックの単体テストを追加。
- **バージョン更新 (`0.85.3+rv20260820.d2ddw20261209.p5`)**:
  - `code/version.h`: `RELEASE` / `TEXTVER` を `0.85.3+rv20260820.d2ddw20261209.p5`、`BINARY_VERSION` を `0,85,3,6` に更新（`SSHVER` は `-Release-0.85-3` を維持）。

## `0.85.3+rv20260820.d2ddw20261213.p6` (2026-12-13)
- **上流向け `session-bind@openssh.com` セキュリティ・メモリ安全性強化の移植**:
  - `code/ssh/connection2-client.c`: ホスト鍵署名利用可能時に `agentf_new_bound()` が失敗した場合、非バインド `agentf_new()` へフォールバックせず `SSH2_OPEN_CONNECT_FAILED` でフェイルクローズするよう変更。
  - `code/ssh/agentf.c`: `sshfwd_initiate_close()` 同期解放に伴う Use-After-Free 再入を防ぐため、`bind_req` 初回送信 (`agentf_bound_send_bind_cb`) および `AFB_DONE` 遷移後の `inbuffer` / `eof` フラッシュ (`agentf_bound_flush_cb`) をトップレベルコールバックへ遅延化。また `AFB_PENDING` 中の `inbuffer` 上限を `AGENT_MAX_MSGLEN` に制限、`SSH_AGENT_SUCCESS`/`FAILURE` 応答の `msglen == 1` 必須化、`AFB_DONE` 異常切断時の `agentf_bound_fail_close()` 統一、および `sk_socket_error()` を含むエラーログ改善を実施。
  - `code/ssh/userauth2-client.c`, `code/ssh/kex2-client.c`: `change_username` 再試行ループで `AGENT_CONN_STREAM_DEAD` を維持するよう修正、鍵 0 件時の早期ソケットクローズ追加、`SSH_AGENT_SUCCESS`/`FAILURE` の `msglen == 1` チェック追加、待機外受信および余剰バイト付き応答時のフェイルクローズ化、`agent_connect()` 失敗時の `sk_socket_error()` ログ出力改善、および初回署名保存時の `s->sigdata.len > 0` ガードを追加。
  - `code/CMakeLists.txt`, `code/test/test_session_bind.c`: `test_session_bind` から重複する `stubs/null-seat.c` を削除（`stubs/no-iso2022.c` は維持）し、遅延送信／再入フラッシュ・バッファ上限・不正応答長・待機外／余剰バイト受信・鍵 0 件クローズ・`change_username` 再試行を含む全 18 項目の単体テストへ拡充。
- **バージョン更新 (`0.85.3+rv20260820.d2ddw20261213.p6`)**:
  - `code/version.h`: `RELEASE` / `TEXTVER` を `0.85.3+rv20260820.d2ddw20261213.p6`、`BINARY_VERSION` を `0,85,3,7` に更新（`SSHVER` は `-Release-0.85-3` を維持）。
