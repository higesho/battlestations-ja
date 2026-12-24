# Battlestations シリーズ 日本語化プロジェクト

太平洋戦争を舞台にした海空戦ゲーム「Battlestations」シリーズを日本語で遊べるようにする、非公式のファンメイド日本語化プロジェクトです。どのパッチも、ゲームのフォルダにファイルを置くだけで日本語になり、消せば英語に戻ります。
開発元・販売元とは関係ありません。

- サイト（作品の紹介・入れ方）: https://higesho.github.io/battlestations-ja/
- ダウンロード: [リリース](https://github.com/higesho/battlestations-ja/releases)

## 作品一覧

| 作品 | 状態 | ダウンロード |
|---|---|---|
| [Battlestations: Midway](https://higesho.github.io/battlestations-ja/midway/)（バトルステーションズ ミッドウェイ、2007年） | 公開中 | [BattlestationsMidway_JP.zip](https://github.com/higesho/battlestations-ja/releases/tag/midway-v1.0) |
| [Battlestations: Pacific](https://higesho.github.io/battlestations-ja/pacific/)（バトルステーションズ パシフィック、2009年） | 公開中 | [BattlestationsPacific_JP.zip](https://github.com/higesho/battlestations-ja/releases/tag/pacific-v1.0) |

入れ方と外し方は、サイトをご覧ください。
パッチはゲームのファイルを書き換えません。配布物には原作のプログラムやデータは入っていません。

## ソース

`src/pacific/dll/` は、Battlestations: Pacific の日本語化 DLL（`winmm.dll`）のソースです。Visual Studio 2022 の `build.bat` でビルドします。プログラムの中の位置は固定値で持たず、起動のたびにパターンで探します。

`src/pacific/tools/` は、文章の取り出し、フォントの作成、訳文の変換に使った Python のスクリプトです。

`src/midway/` は、Battlestations: Midway の日本語化 DLL とスクリプトです。MinHook は `src/pacific/dll/minhook/` と同じものを使うので、`build.bat` がそこからコピーします。`bharness.bat` は、配布版の DLL を動かして確かめるときに使う試験用の DLL を作ります。

訳文（`text.tsv`、`names.tsv`）とフォントは入っていないので、ビルドしただけの DLL では日本語になりません。

## ご意見・誤訳の報告

誤訳や不自然な訳に気づいたら、Issues で教えてください。

## クレジット・権利

- ゲームの画像・文章の権利は原作の権利者にあります。
- 日本語の文字はBIZ UDPゴシック（SIL Open Font License 1.1）から作りました。
- DLL は MinHook（BSD 2-Clause License）を使っています。
