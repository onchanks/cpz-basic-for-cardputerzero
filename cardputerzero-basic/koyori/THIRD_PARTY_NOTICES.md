# 外部素材と依存関係

つくよみちゃんモデルはフリー素材キャラクター「つくよみちゃん」（© Rei Yumesaki）のプロジェクトが無料公開している[つくよみちゃんコーパス Vol.1](https://tyc.rei-yumesaki.net/material/corpus/)（CV. 夢前黎）を使用した非公式の研究成果です。録音データは含みません。利用規約の音声合成ソフトに関する第③項も参照してください。

- [tiny-voca-ja dataset, gachimoto (Satoshi Fujimoto)](https://huggingface.co/datasets/gachimoto/tiny-voca-ja/tree/926ef5bfcf9cd9737d2c50d92107fa939ece5a0f) の合成音声を選別し、音素境界と音響特徴を再計算して教師モデルを学習しました。合成音声の生成には Qwen3-TTS 1.7B VoiceDesign / Base（Apache-2.0）が使用されています。
- データセットの編集、独自の台本と付属注釈は [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/)。[Tatoeba](https://tatoeba.org/) の文は © 各投稿者、[CC BY 2.0 FR](https://creativecommons.org/licenses/by/2.0/fr/)。[使用した文の ID・出典 URL・ユーザー名](models/nano/tatoeba.tsv) を収録しています。ユーザー名は[日本語詳細データ](https://downloads.tatoeba.org/exports/per_language/jpn/jpn_sentences_detailed.tsv.bz2)（2026-12-17 取得）の掲載値で、未設定は「記載なし」としました。初回投稿者や全編集者を示すものではありません。Mozilla Common Voice の日本語台本は CC0 です。
- つくよみちゃんモデルの音響重みの出典は [モデルカード](models/nano/MODEL_CARD.md) を参照してください。モデルと出力の扱いは [models/LICENSE.md](models/LICENSE.md) に記載しています。

## 読みとアクセント

読み推定器の学習資料は [bennexx/WJTSentDiL](https://huggingface.co/datasets/bennexx/WJTSentDiL#licenses) 由来の Wikipedia 60万文と Tatoeba 20万文、追加の日本語 Wikipedia 20万文。Open JTalk の出力を教師にし、英字補正表は頻出6,000件から1,312件を採用しました。アクセント推定は同じ母集団から選んだ学習6万文で pyopenjtalk-plus の出力を使用しました。WJTSentDiL の表示は CC BY-SA 4.0 で、データカードは各原資料の条件も参照しています。音響モデル用の tatoeba.tsv は、この100万文の帰属一覧を兼ねません。追加資料は[日本語Wikipedia 20231101](https://huggingface.co/datasets/wikimedia/wikipedia/tree/b04c8d1ceb2f5cd4588862100d08de323dccfbaa/20231101.ja) の各記事執筆者によるものです（CC BY-SA 3.0 / GFDL）。読みの教師には [pyopenjtalk-plus](https://github.com/tsukumijima/pyopenjtalk-plus) を使用しました。補正表はブラウザ1,312組、C++ 1,311組です。システム辞書本体や学習用の原文一覧は含みません。使用した辞書の[権利表示](models/frontend/DICTIONARY-COPYING.txt)を添付します。

配布版の英字補正表のキーは ASCII で最長14文字です。漢字の読みは文字単位の語彙と推定器で処理します。学習資料に対する権利は各権利者に帰属します。原資料を再利用する場合は [CC BY-SA 4.0](https://creativecommons.org/licenses/by-sa/4.0/)・[CC BY-SA 3.0](https://creativecommons.org/licenses/by-sa/3.0/) など該当する条件を確認してください。

## WebAssembly

docs/assets/nano.js 内の WebAssembly は WASI SDK 25 でビルドしました。リンクマップで libc.a（dlmalloc を含む）、libc++.a、libc++abi.a を確認しました。[配布時に保持する権利表示とライセンス本文](WASM-NOTICES.txt)を添付しています。

## ビルドとテスト

| 依存関係 | 用途 |
| --- | --- |
| [M5Unified](https://github.com/m5stack/M5Unified)・[M5GFX](https://github.com/m5stack/M5GFX) 各 0.3.0 | 画面・音声入出力。MIT 本文を下記に収録 |
| [pioarduino](https://github.com/pioarduino/platform-espressif32)・[Arduino ESP32](https://github.com/espressif/arduino-esp32)・[ESP-DSP](https://github.com/espressif/esp-dsp) | ESP32-S3 のビルド環境、ランタイム、FFT |
| [WASI SDK 25](https://github.com/WebAssembly/wasi-sdk) | WebAssembly ビルド |
| [Playwright](https://github.com/microsoft/playwright) | ブラウザテスト |

バージョン指定は [platformio.ini](platformio.ini) と [Web ビルド手順](tools/web/README.md) を参照してください。バイナリ配布前には、実際にリンクしたランタイムと推移的依存関係のライセンス・表示義務も確認してください。

## M5Unified

~~~text
MIT License

Copyright (c) 2021 M5Stack

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
~~~

## M5GFX

~~~text
MIT License

Copyright (c) 2021 M5Stack

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
~~~
