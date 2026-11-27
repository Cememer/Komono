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
