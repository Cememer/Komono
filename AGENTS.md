# AGENTS.md
Komono: [KonomiTV](https://github.com/tsukumijima/KonomiTV)のクライアントをNintendo Switch 1/2 (HomeBrew環境)で実装し、Switchでテレビを見れるようにするプロジェクト。

## Coding
現在はSwitch 1/2向けに構築しているが、将来的に他プラットフォームに対応することを念頭に実装する。

また、一つのソースファイルが肥大化・冗長化しすぎないように実装する。

FFmpegはGPL3.0ライセンスなので注意。ビルドオプションや同封などによって、ライセンスが波及しないようにする。

ただし、このプロジェクトのライセンスは現時点では未定。GPL3.0のコードを使用したい場合は必ず尋ねる。

KonomiTVにはブラウザ版同様SSL/httpsでアクセスする。

## Git / Commit
コミットメッセージには"Conventional Commits"を使用する。長すぎず短すぎず、人間に実装が分かるようにコメントを書く。

変更の大きなコミットは極力作成しない。こまめにコミットする。
