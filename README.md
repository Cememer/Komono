# Komono
Nintendo Switch 1/2 (HomeBrew)向け、KonomiTVクライアントアプリ。

## 初期バージョンで実装予定の機能
- 本家KonomiTVに似た操作感のある、SwitchライクのUI
  - UIライブラリにはBorealisを使用
- 各チャンネルのライブストリーミング
  - 端末で使用可能な場合、MPEG 2 / H.264 / HEVCのハードウェアデコードに対応する

### 今後実装機能の機能
- 録画ビデオ再生
- キャプチャ取得
- 番組表
- "弾幕"対応
- クロスプラットフォーム対応

### 実装するか未定の機能
- データ放送
  - Switchのブラウザアプレットの流用は困難なため、独自実装またはブラウザエンジンを移植する必要

## 技術スタック（仮）
- Borealis
  - SwitchライクのUIにする
- libmpv / FFmpeg (Switch対応)

## Credits (参考アプリ)
ハードウェアデコードやUIの処理は、既存のSwitchメディアアプリを参考にしています。

- [dragonflylee/Switchfin](https://github.com/dragonflylee/switchfin)
  - JellyfinのSwitch版クライアント
  - FFmpeg/libmpvの実装

## 開発環境
Docker / Docker Composeでビルド環境を用意しています。ベースは [devkitpro/devkita64](https://hub.docker.com/r/devkitpro/devkita64) です。

```sh
# ビルド環境の作成
docker compose build

# コンテナのシェルに入る (リポジトリは /workspace にマウントされる)
docker compose run --rm switch

# コマンドを直接実行する
docker compose run --rm switch make
```

ベースイメージのタグを固定したい場合は、環境変数 `DEVKITA64_TAG` で指定できます。

FFmpeg / libmpvは、ハードウェアデコード対応とライセンス(LGPL構成)を考慮して別途ビルドする予定のため、現時点のイメージには含まれていません。
