# Changelog (`feat/session-bind`)

## Overview
`upstream-master` (`85786e6`) をベースにした `feat/session-bind` ブランチへ、OpenSSH エージェントプロトコル拡張 `session-bind@openssh.com` のクライアント側実装（`sshclient` 層）を追加した。

## Changes
- **鍵交換層〜認証層・接続層への配管**:
  - `code/ssh/transport2.h`, `code/ssh/kex2-client.c`, `code/ssh/transport2.c`, `code/ssh/ppl.h`: 非 GSSAPI の初回鍵交換における `ssh_key_verify()` 成功直後に `initial_hostkey_blob`（`ssh_key_public_blob(s->hkey, ...)`）と `initial_kex_sig`（`strbuf_dup(s->sigdata)`）を不変フィールドとして保存し、`ssh2_transport_free()` での解放と `ssh2_transport_get_session_bind_info()` を実装。
  - `code/ssh/connection2.h`, `code/ssh/connection2.c`, `code/ssh/ssh.c`: `ssh2_connection_set_transport_layer()` を追加し、`ssh_no_userauth` 有効時も含め接続層から初回 KEX 情報を参照できるよう配線。
- **メッセージビルダーと認証時の送信**:
  - `code/ssh.h`, `code/ssh/common.c`: `SSH_AGENT_SESSION_BIND_EXT`（`"session-bind@openssh.com"`）および `ssh2_agent_build_session_bind()` を追加。
  - `code/ssh/userauth2-client.c`: `list-extended` や `SSH2_AGENTC_REQUEST_IDENTITIES` より前に `is_forwarding = false` で送信し、`SSH_AGENT_SUCCESS` (`6`) と従来 Pageant 互換の `SSH_AGENT_FAILURE` (`5`) は続行、`SSH_AGENT_EXTENSION_FAILURE` (`28`) 等の明示拒否時はエージェント認証を無効化（フェイルクローズ）。
- **エージェント転送チャネル対応**:
  - `code/ssh/agentf.c`, `code/ssh/connection2-client.c`: 名前付きパイプのストリーム経路（`agent_connect()`）と `agent_query()` フォールバック経路の双方に対応した `agentf_new_bound()` を追加。チャネル先頭で `is_forwarding = true` を送信して応答を消費するまでバックプレッシャ付きでバッファリングし、`SSH_AGENT_EXTENSION_FAILURE`・不正長フレーム・バインド完了前切断時は `sshfwd_initiate_close()` でフェイルクローズ。既存の `agentf_new()` は SSH-1 / `sshserver` 互換のため維持。
- **単体テスト・検証**:
  - `code/test/test_session_bind.c`, `code/CMakeLists.txt`: ワイヤエンコード、ストリーム/フォールバック状態機械、分割/結合受信、遅延 EOF、フェイルクローズを検証する `test_session_bind` を追加し、`test_session_bind`, `test_bpp`, `test_conf`, `plink`, `pscp`, `psftp`, `putty`, `sshserver` のビルドおよび Oracle Linux 10（`OpenSSH_9.9p1`）対向 E2E 検証を実施。
- **認証フェーズにおける SSH エージェント接続の永続化**:
  - `code/ssh/userauth2-client.c`: 接続単位でバインドを保持する標準 OpenSSH `ssh-agent` 系とも完全に互換動作させるため、`session-bind@openssh.com`・`list-extended`・`SSH2_AGENTC_REQUEST_IDENTITIES`・`SSH2_AGENTC_SIGN_REQUEST` を単一の `agent_connect()` ストリームソケット上で連続実行するよう改善。`WM_COPYDATA` のみの環境や拡張受信時に即切断する非準拠エージェントに対しては自動的に `agent_query()` へフォールバックし、認証完了・拒否・解放時にソケットを確実にクローズする。OL10（`OpenSSH_9.9p1`）対向の `conn-strict` / `drop-on-bind` E2E テストで検証済み。
