# AGENTS.md
Komono: [KonomiTV](https://github.com/tsukumijima/KonomiTV)のクライアントをNintendo Switch 1/2 (HomeBrew環境)で実装し、Switchでテレビを見れるようにするプロジェクト。

## Coding
現在はSwitch 1/2向けに構築しているが、将来的に他プラットフォームに対応することを念頭に実装する。

また、一つのソースファイルが肥大化・冗長化しすぎないように実装する。

FFmpeg / libmpvは、Switch 1/2向けではGPL構成でビルドする(FFmpegは`--enable-gpl --enable-version3`、TLSはmbedTLS)。静的リンクするSwitch版のNROは全体がGPLv3になるため、一緒にリンクするライブラリはGPLv3と両立するものを選ぶ。他プラットフォーム向けのビルド構成は別途決める。

このプロジェクト自体のライセンスは現時点では未定。GPL3.0のコードをKomonoのソースに取り込みたい場合は必ず尋ねる。

KonomiTVにはブラウザ版同様SSL/httpsでアクセスする。

## Git / Commit
コミットメッセージには"Conventional Commits"を使用する。長すぎず短すぎず、人間に実装が分かるようにコメントを書く。

変更の大きなコミットは極力作成しない。こまめにコミットする。
