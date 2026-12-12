# Tomb Raider: The Last Revelation 日本語化パッチ（非公式）

PC 版「Tomb Raider: The Last Revelation」（GOG 版）のメニュー・アイテム名・レベル名・設定画面などを日本語で表示し、イベントシーンとムービーの台詞に日本語字幕を付ける非公式パッチと、そのビルド用のツールです。

- 配布物: [Releases](https://github.com/I-love-rings/TombRaiderTheLastRevelation-JP/releases) の `TombRaider4_JP_Patch_v*.zip`
- 利用者向けの説明: [dist_src/README.txt](dist_src/README.txt)（配布 zip の README.txt の元）

## 使い方（要約）

1. zip を展開し、`日本語化パッチを適用.bat` を実行する（ゲームのフォルダが見つからないときは、tomb4.exe があるフォルダをウィンドウにドラッグする）
2. ゲームを起動する

元に戻すときは `日本語化パッチを元に戻す.bat`。一時的に英語に戻すときは、ゲームのフォルダの `tr4jp.ini` で `Enable=0` にします。

## 内容

- 画面の文字 358 項目と、イベントシーン・ムービーの字幕 425 枚（64 場面）を日本語化。ゲームには字幕がもともとないため、英語の音声を書き起こして訳しました。音声は英語のまま
- 翻訳は Claude で行い、人物ごとの口調（話者の性別に合っているか）、用語、表記揺れを確認しています（[text/用語集.md](text/用語集.md)）
- 文字は Windows に入っている BIZ UDPゴシック（なければ 游ゴシック、ＭＳ ゴシック）で描きます。フォントは同梱していません
- 日本語の禁則処理と、長い文の自動の折り返し
- Xbox 型コントローラー（XInput）を設定なしで使えます。メニューの決定・戻るも使えます
- GOG 版に入っている DDrawCompat v0.4.0 は、新しい Windows 11 で起動の途中に止まることがあるため、DDrawCompat v0.7.2 を同梱しています
- tomb4.exe と English.dat は書き換えません

## しくみ

| 項目 | 内容 |
|---|---|
| 読み込み | ゲームが読み込む `dinput.dll` の代わりに入り、本物の `dinput.dll` へ中継する。GOG 版の tomb4.exe（TimeDateStamp 0x385a10af）のときだけ動く |
| 文字列 | `ENGLISH.DAT` を開く処理（FileOpen 0x473ce0）で `TR4JP\JAPANESE.DAT`（CP932、XOR なし）を開かせ、XOR 復号ループ（0x451661）を飛ばす |
| 文字の描画 | PrintString（0x463b50）を置き換えて文字列をためておき、DXShowFrame（0x493f60）の直前にバックバッファへ GDI で描く。色はゲームのフォントの色表から取る |
| 設定画面 | 起動時の設定ダイアログ（DialogBoxParamA）の文字を Unicode で設定し、日本語のフォントにする |
| 字幕 | 音声トラック（S_CDPlay 0x46e180）は DirectSound バッファの再生時間、ムービー（0x49c3e0）は Bink の表示コマ数に合わせて `TR4JP\SUBTITLE.TXT` の字幕を描く |
| 折り返し | 行の幅をそろえ、句読点の後と文節の切れ目（ひらがなの後に漢字・カタカナ・「が続く位置）を優先する。カタカナ語の途中では切らない。行頭禁則・行末禁則あり（[tools/check_wrap.py](tools/check_wrap.py) で同じ規則を確かめる） |
| コントローラー | S_UpdateInput 内のキーボード読み取り（0x4778c5 の call）の直後に、XInput の入力を既定のキー（0x4b2bac の表）として足す。タイトル（DoTitle）・インベントリ・ムービーの間はボタンの役割を「決定・戻る」に切り替える |

## フォルダ構成

```
src/tr4jp.c               dinput.dll の本体
text/
  japanese.tsv            画面の文字の訳（番号<TAB>訳文。原文は含まない）
  subtitles_ja.txt        字幕の原稿（@音声ファイル名、開始秒<TAB>終了秒<TAB>訳文）
  用語集.md               訳語と人物ごとの口調
dist_src/                 配布 zip に入れる README・bat・tr4jp.ini の元（UTF-8。make_release.py が変換する）
third_party/DDrawCompat/  DDrawCompat v0.7.2 の ddraw.dll とライセンス（0BSD、https://github.com/narzoul/DDrawCompat）
tools/
  build_dll.py            src/tr4jp.c から build/dinput.dll を作る（clang -c ＋ minilink.py）
  minilink.py             小さな PE リンカー
  make_dat.py             text/japanese.tsv から build/TR4JP/JAPANESE.DAT を作る
  make_subs.py            字幕原稿を検査し、build/TR4JP/SUBTITLE.TXT を作る
  check_wrap.py           字幕の折り返しを確かめる（3 行以上・行末のぶら下がり）
  make_release.py         配布 zip を作る
  transcribe.py ほか      音声の書き起こしと解析に使った補助ツール
```

## ビルド手順

Windows で Python 3 と clang（`--target=i686-pc-windows-msvc` が使えるもの）を使います。

```
python tools/build_dll.py <clang.exe のパス>
python tools/make_dat.py
python tools/make_subs.py
python tools/check_wrap.py
python tools/make_release.py 1.1.0
```

`dist/TombRaider4_JP_Patch_v1.1.0.zip` ができます。`make_subs.py` はゲームのフォルダ（`GAME`）に音声ファイルがあるかも確かめます。

非公式パッチです。ゲームの開発元・販売元とは関係ありません。利用は自己責任でお願いします。Tomb Raider は各権利者の商標です。
