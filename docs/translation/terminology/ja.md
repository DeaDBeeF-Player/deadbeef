# Terminology: Japanese (ja)

The Japanese translation of the terms in [en.md](en.md). The sections and the terms are in the same order as in
`en.md`. Use these translations in every UI string, in every form and context.

## Style rules

- Use the polite form (です・ます) in sentences and messages, e.g. "終了しますか？", "保存に失敗しました。".
  Do not use the plain form (だ・である) or the honorific "お...ください" beyond the usual "...してください".
- Buttons, menu items and labels use the noun or dictionary form without a sentence ending: "追加", "保存", "ファイルを開く".
- Do not address the user ("あなた") unless the sentence is unclear without it.
- Keep mnemonic underscores in the GTK style: `ファイル(_F)`, with the ASCII letter of the source in parentheses
  (the same letter as in the source). Keep format specifiers (`%s`, `%d`) as in the source.
- Take the trailing punctuation from the source: the ellipsis is the character `…` there, not three ASCII dots, and so
  it is in the translation; a trailing `:` stays an ASCII colon. Sentences end with "。" and questions with "？" (full-width).
- Use a half-width space between Latin words or numbers and Japanese text only where the existing text does so
  (e.g. "DSP プリセット", "8 bit"). Do not add spaces between Japanese words.
- Katakana loanwords drop the final long vowel mark "ー" (the style already used in this catalog):
  "プレーヤ", "イコライザ", "エンコーダ", "コンバータ", "ユーザ", "サーバ", "ブラウザ", "フォルダ".
  Exceptions are words where dropping it is unnatural (e.g. "プレイリスト", "ツールバー", "ステータスバー", "シークバー").
- "再生" for playback and "演奏時間" only for the duration of a track.
- Use "有効にする / 無効にする" for enable / disable (not "オンにする").
- Use "除去" when an item is only taken out of a list, and "削除" when data is destroyed (from disk, tags).
- Use "選択" for choosing from a dialog or a list, and "選択範囲" for the selection of tracks in a playlist.
- Use "カラム" for a playlist column; avoid "列" and "欄".
- Use "フォルダ" for a folder; avoid "ディレクトリ" and "フォルダー".
- Do not translate product and format names: DeaDBeeF, DSP, ReplayGain, ID3v1/ID3v2, APEv2, FLAC, MP3, URL, HTTP.

## Player and playback

| English | 日本語 | Notes |
|---|---|---|
| playback | 再生 | |
| play | 再生 | button / menu verb |
| pause | 一時停止 | state: "一時停止中"; not "ポーズ" |
| stop | 停止 | state: "停止中" |
| previous | 前へ | |
| next | 次へ | |
| shuffle | シャッフル | |
| random | ランダム | |
| repeat | リピート | |
| playback queue | 再生キュー | "Play Next" - "次に再生", "Play Later" - "後で再生" |
| seek | シーク | |
| seekbar | シークバー | |
| volume | 音量 | |
| volume bar | 音量バー | |
| playing | 再生中 | |
| current | 現在の | |
| player | プレーヤ | |
| equalizer | イコライザ | |
| preamp | プリアンプ | |
| band | バンド | an EQ band; "Zero Bands" - "バンドをゼロに" |
| gain | ゲイン | |
| spectrum | スペクトラム | |
| oscilloscope | オシロスコープ | |
| visualization | ビジュアライゼーション | |

## Media and metadata

| English | 日本語 | Notes |
|---|---|---|
| track | トラック | not "曲" except in strings that already say "曲" (e.g. "最大の曲長") |
| album | アルバム | |
| artist | アーティスト | |
| album artist | アルバムアーティスト | not "アルバムのアーティスト" |
| title | タイトル | |
| track number | トラック番号 | |
| disc number | ディスク番号 | |
| year | 年 | |
| date | 日付 | |
| genre | ジャンル | |
| composer | 作曲者 | |
| comment | コメント | |
| duration | 演奏時間 | |
| length | 長さ | "演奏時間" when it means the duration of a track |
| bitrate | ビットレート | |
| sample rate | サンプルレート | |
| bit depth | ビット深度 | |
| channels | チャンネル | |
| codec | コーデック | |
| album art | アルバムアート | "Cover art" - "カバーアート" |
| tag | タグ | |
| metadata | メタデータ | |
| field | フィールド | |
| value | 値 | |
| properties | プロパティ | |
| ReplayGain | ReplayGain | not translated |
| scan | スキャン | verb: "スキャンする" |

## Playlist and files

| English | 日本語 | Notes |
|---|---|---|
| playlist | プレイリスト | |
| playlist tabs | プレイリストのタブ | |
| file | ファイル | |
| CUE sheet | CUEシート | |
| folder | フォルダ | not "ディレクトリ", "フォルダー" |
| location | 場所 | a URL is "URL" |
| add | 追加 | |
| remove | 除去 | out of a list; not "取り除く" |
| delete | 削除 | from disk; "Delete from Disk" - "ディスクから削除" |
| clear | クリア | |
| open | 開く | |
| load | 読み込み | "Load Playlist" - "プレイリストの読み込み"; not "ロード" |
| save | 保存 | |
| rename | 名前の変更 | |
| new | 新規 | |
| edit | 編集 | |
| copy | コピー | |
| cut | 切り取り | not "カット" |
| paste | 貼り付け | not "ペースト" |
| crop | 選択以外を除去 | |
| select | 選択 | choosing from a dialog or a list |
| selection | 選択範囲 | tracks in a playlist; "Selection Properties" - "選択範囲のプロパティ" |
| select all | すべて選択 | |
| deselect all | すべて選択解除 | |
| invert selection | 選択の反転 | |
| sort | 並べ替え | |
| group by | グループ化 | "Group By…" - "グループ化…" |
| ascending | 昇順 | |
| descending | 降順 | |
| search | 検索 | |
| find | 検索 | same as search |
| import | インポート | |
| export | エクスポート | |
| media library | メディアライブラリ | |
| supported formats | サポートされているフォーマット | |
| symlink | シンボリックリンク | |

## Settings and dialogs

| English | 日本語 | Notes |
|---|---|---|
| preferences | 環境設定 | the main window and menu item in GTKUI |
| settings | 設定 | a plugin or a dialog; the main window and menu item in CocoaUI |
| configure | 設定 | the same word as "settings"; the verb form is "設定する" |
| configuration | 構成 | |
| default | デフォルト | |
| reset to defaults | デフォルトに戻す | |
| preset | プリセット | also for EQ presets; not "イコライザ設定" |
| plugin | プラグイン | |
| output | 出力 | |
| input | 入力 | |
| device | デバイス | |
| enable | 有効にする | |
| disable | 無効にする | |
| disabled | 無効 | |
| on | オン | |
| off | オフ | |
| custom | カスタム | |
| built-in | 組み込み | |
| override | 上書き | "Override language" - "言語を上書き" |
| apply | 適用 | |
| ok | OK | |
| cancel | キャンセル | |
| close | 閉じる | |
| quit | 終了 | |
| help | ヘルプ | |
| about | バージョン情報 | "About DeaDBeeF %s" - "DeaDBeeF %s について" |
| changelog | 更新履歴 | |
| license | ライセンス | |
| translators | 翻訳者 | |
| language | 言語 | |
| appearance | 外観 | |
| color | 色 | |
| font | フォント | |
| size | サイズ | |
| bold | 太字 | |
| italic | 斜体 | |
| alignment | 配置 | |
| left | 左 | alignment |
| right | 右 | alignment |
| center | 中央 | alignment |
| icon | アイコン | |
| label | ラベル | |
| name | 名前 | |
| type | 形式 | |
| format | フォーマット | an audio format; "書式" for a format string ("Sort format:" - "並べ替えの書式:") |
| hotkeys | ホットキー | |
| key combination | キーの組み合わせ | |
| action | 動作 | |
| proxy | プロキシ | not "プロクシ" |
| server | サーバ | |
| network | ネットワーク | |
| username | ユーザ名 | |
| password | パスワード | |
| port | ポート | |
| address | アドレス | |
| command line | コマンドライン | |
| extension | 拡張子 | |
| thread | スレッド | |
| pixels | ピクセル | |

## UI elements

| English | 日本語 | Notes |
|---|---|---|
| window | ウィンドウ | |
| menu | メニュー | |
| button | ボタン | |
| tab | タブ | |
| column | カラム | not "列" |
| status bar | ステータスバー | |
| title bar | タイトルバー | |
| system tray | システムトレイ | |
| tray | トレイ | |
| layout | レイアウト | |
| design mode | デザインモード | |
| widget | ウィジェット | |
| splitter | 分割 | "Splitter (Top and Bottom)" - "上下分割" |
| box | ボックス | "HBox" and "VBox" are not translated |
| log | ログ | |
| drag and drop | ドラッグ＆ドロップ | |
| toolbar | ツールバー | |

## Conversion and processing

| English | 日本語 | Notes |
|---|---|---|
| converter | コンバータ | |
| convert | 変換 | |
| encoder | エンコーダ | |
| DSP | DSP | not translated |
| chain | チェイン | |
| pipe | パイプ | |
| temporary file | 一時ファイル | |
| source | 元 | "元のファイル" for a source file |
| clipping | クリッピング | |

## Common messages

| English | 日本語 | Notes |
|---|---|---|
| error | エラー | |
| warning | 警告 | |
| info | 情報 | |
| failed to ... | ...に失敗しました | "Failed to save the layout" - "レイアウトの保存に失敗しました" |
| invalid value | 不正な値 | |
| nothing is selected | 何も選択されていません | |
| do you really want to ...? | 本当に...しますか？ | |
| loading... | 読み込み中... | |
| saving... | 保存中... | |
| scanning... | スキャン中... | |
| none | なし | |
| all | すべて | |
| single | 単一 | |
| multiple | 複数 | |
| untitled | 無題 | |
| recommended | 推奨 | |
