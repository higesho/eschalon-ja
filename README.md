# エスカロン シリーズ 日本語化パッチ

Steam 版「Eschalon」シリーズを日本語で遊べるようにする、非公式のファンメイド日本語化パッチです。
開発元・販売元とは関係ありません。

- サイト（紹介・入れ方）: https://higesho.github.io/eschalon-ja/
- 日本語化プロジェクトの一覧: https://higesho.github.io/ja/

| タイトル | サイト | ダウンロード |
| --- | --- | --- |
| エスカロン ブックI（Eschalon: Book I） | https://higesho.github.io/eschalon-ja/book1/ | [book1-v1.3](https://github.com/higesho/eschalon-ja/releases/tag/book1-v1.3) の `EschalonBook1_JP.zip` |
| エスカロン ブックII（Eschalon: Book II） | https://higesho.github.io/eschalon-ja/book2/ | [book2-v1.1](https://github.com/higesho/eschalon-ja/releases/tag/book2-v1.1) の `EschalonBook2_JP.zip` |
| エスカロン ブックIII（Eschalon: Book III） | https://higesho.github.io/eschalon-ja/book3/ | [book3-v1.1](https://github.com/higesho/eschalon-ja/releases/tag/book3-v1.1) の `EschalonBook3_JP.zip` |

## エスカロン ブックI

- Steam のストアページ: https://store.steampowered.com/app/25600/

1. `EschalonBook1_JP.zip` の中の `winmm.dll` と `Eschalon_JP` フォルダを、ゲームのフォルダ（Steam 版は `eschalon_book_1.exe`、GOG 版は `Eschalon Book I.exe` があるフォルダ）に置きます。
2. いつもどおり起動します。

訳文は `Eschalon_JP\text.txt`（UTF-8、「種類<TAB>英語<TAB>日本語」）に入っていて、書き換えると次の起動から反映されます。

確認した版: Steam 版（バージョン 1.05）、GOG 版（バージョン 1.06）

## エスカロン ブックII

- Steam のストアページ: https://store.steampowered.com/app/25620/

1. `EschalonBook2_JP.zip` の中の `winmm.dll` と `Eschalon_JP` フォルダを、ゲームのフォルダ（`book_2.exe` があるフォルダ）に置きます。
2. いつもどおり Steam から起動します。

訳文は `Eschalon_JP\text.txt`（UTF-8、「種類<TAB>英語<TAB>日本語」）に入っていて、書き換えると次の起動から反映されます。

確認した版: Steam 版（バージョン 1.05）、GOG 版（バージョン 1.06）

## エスカロン ブックIII

- Steam のストアページ: https://store.steampowered.com/app/257870/

1. `EschalonBook3_JP.zip` の中の `winmm.dll` と `Eschalon_JP` フォルダを、ゲームのフォルダ（`eschalon_book_3.exe` があるフォルダ）に置きます。
2. いつもどおり Steam から起動します。

訳文は `Eschalon_JP\text.txt`（UTF-8、「種類<TAB>英語<TAB>日本語」）に入っていて、書き換えると次の起動から反映されます。

確認した版: Steam 版（バージョン 1.021）

## 外し方

ゲームのフォルダから `winmm.dll` を消せば英語版に戻ります。
ゲームのファイルは書き換えません。配布物には原作のプログラムやデータは入っていません。

## ご意見・誤訳の報告

誤訳や不自然な訳に気づいたら、Issues で教えてください。

## クレジット・権利

- 日本語の表示に BIZ UDPゴシック（Copyright 2022 The BIZ UDGothic Project Authors）と Klee One（Copyright 2020 The Klee Project Authors）を使っています。どちらも SIL Open Font License 1.1 です。
- PNG の読み込みに stb_image（Sean Barrett、パブリックドメイン）を使っています。
- Eschalon は Basilisk Games の作品です。ゲームの画像・文章の権利は原作の権利者にあります。
- このリポジトリの自作のプログラム（`src/book1/`・`src/book2/`・`src/book3/`、`stb_image.h` を除く）は MIT License です。
