# Koyori-TTS Nano 同梱について（CPZ BASIC stage 31）

音声合成エンジン Koyori-TTS Nano（開発: yossy、話者:
つくよみちゃん、非公式）を TALK コマンド用に同梱しています。
取得元は TalkJam（https://github.com/tomos2027/TalkJam、
IJM5Stack ベース）同梱の `ijm5stack/lib/KoyoriNano/` と
変換器 `talk_text.cpp/.h` です。公式リポジトリは
https://github.com/yossy79/Koyori-TTS-Nano です。

## ライセンス

- エンジン（src/）: Apache-2.0（LICENSE / NOTICE）
- 音声モデル（models/）: Koyori Model License 1.0
  （models/LICENSE.md）。音声利用条件は NOTICE.md
- 変換器 talk_text.cpp/.h: TalkJam の MIT（LICENSE-TalkJam）
- 第三者表示: THIRD_PARTY_NOTICES.md

個人利用・電子工作への組み込みだけなら生成音声の
クレジットは不要です。生成音声を含む動画・SNS 投稿等を
公開する場合は、ソフト名・開発者名・話者名の記載が
必要です。本ソフト／モデル自体を再配布する場合は
（無償でも）、利用者が必ず目にする場所に利用条件と
権利表示を置いてください（CPZ BASIC では README と
TALK 0 表示、本フォルダのライセンス文書で対応）。

表記例: 音声合成：Koyori-TTS Nano（開発：yossy）／話者：つくよみちゃん

## 改変点（モデルライセンスの明示条件）

- エンジン・モデル・変換器のソース自体は無改変で取り込み。
  ESP32 依存部（KOYORI_PSRAM_HEAP / KOYORI_ESP_DSP）は
  定義せず、malloc 経路と内蔵 FFT 経路でビルドしています。
- models/nano/tatoeba.tsv（例文表、実行時不使用）は同梱省略。
- CPZ BASIC 側の接続部は ../talk.cpp（新規）と ../sound.h の
  PCM リングバッファ追加、basic.h / tokens_v1.5.h の
  TALK キーワード追加です。
