# Terminology: Traditional Chinese, Taiwan (zh_TW)

The Traditional Chinese (Taiwan) translation of the terms in [en.md](en.md). The sections and the terms are in the
same order as in `en.md`. Use these translations in every UI string.

## Style rules

- Use Taiwan vocabulary (as in Microsoft / Apple / GNOME zh_TW), not Mainland or Hong Kong wording:
  "檔案", "資料夾", "軟體", "視窗", "選單", "目前" (not "当前/當前"), "使用者", "連接埠", "快速鍵", "命令列",
  "中繼資料", "預設", "字型", "網路", "伺服器". Do not use Cantonese forms such as "揀選".
- Address the user neutrally. Avoid "你/您" where possible; if needed use "您".
- No spaces are inserted between Chinese text and Latin letters or digits in new strings, except where the source
  has a space, around product names, and around `%` specifiers, e.g. "DSP 預設集", "%d 個曲目".
- Labels that end in a colon keep a colon. Existing strings use the full-width colon "：" (and full-width
  parentheses and commas) as is normal in Chinese typography; `po_tool.py check` reports these as
  "trailing ':' missing" and that is accepted. Do not rewrite them. Take the ellipsis from the
  source: it is the character `…` there, not three ASCII dots, and so it is in the translation.
- Keep mnemonic underscores and accelerators in the Taiwan form "檔案 (_F)", with the same letter as the source.
- Buttons and menu items are short verb phrases without "請" or "吧": "加入", "儲存", "開啟".
- Status states: "已暫停", "已停止".
- Error messages "Failed to ..." are translated as "無法 ..." (not "未能 ...", not "不能 ...").
- Confirmations: "確定要 ... 嗎？".
- Use "加入" for adding to a list or playlist and "新增" for creating something new ("新增播放清單").
- Use "移除" when an item is only taken out of a list and "刪除" when data is destroyed (from disk, tags).
- Use "選取" for choosing from a dialog or a list, and "選取項目" for the tracks selected in a playlist.
- "預設" means default; a saved set of parameters (preset) is "預設集", never "預設值". "預設值" is only for a
  default value.
- Do not translate product and format names: DeaDBeeF, DSP, ReplayGain, ID3v1/ID3v2, APEv2, FLAC, MP3, URL, HTTP.

## Player and playback

| English | 繁體中文 (臺灣) | Notes |
|---|---|---|
| playback | 播放 | "Playback" menu "播放"; "Scroll Follows Playback" "隨播放捲動" |
| play | 播放 | button / menu verb |
| pause | 暫停 | state: "已暫停" |
| stop | 停止 | state: "已停止" |
| previous | 上一首 | |
| next | 下一首 | |
| shuffle | 隨機排序 | mode name; not "跳躍" |
| random | 隨機 | mode name; "Random Tracks" "隨機曲目" |
| repeat | 重複播放 | mode name; not "重播" |
| playback queue | 播放佇列 | "Play Next" - "接著播放", "Play Later" - "稍後播放" |
| seek | 快轉 | the position jump; "Seek 1s Forward" "快進 1 秒", "Seek 1s Backward" "倒轉 1 秒" |
| seekbar | 進度條 | not "進度列" |
| volume | 音量 | |
| volume bar | 音量條 | |
| playing | 播放中 | "Playing Track" - "播放中的曲目" |
| current | 目前 | "目前曲目"; not "當前" |
| player | 播放器 | |
| equalizer | 等化器 | |
| preamp | 前級放大 | |
| band | 頻段 | an EQ band; "Zero Bands" - "頻段歸零" |
| gain | 增益 | |
| spectrum | 頻譜 | |
| oscilloscope | 示波器 | |
| visualization | 視覺化 | |

## Media and metadata

| English | 繁體中文 (臺灣) | Notes |
|---|---|---|
| track | 曲目 | not "音軌", "歌曲", "單曲" |
| album | 專輯 | |
| artist | 藝人 | |
| album artist | 專輯藝人 | |
| title | 標題 | the title of a track; for other things the generic "名稱" is used |
| track number | 曲目編號 | |
| disc number | 碟號 | |
| year | 年份 | |
| date | 日期 | |
| genre | 曲風 | not "種類", which is ambiguous with "類型" |
| composer | 作曲者 | |
| comment | 註解 | not "評語" |
| duration | 長度 | |
| length | 長度 | same as duration |
| bitrate | 位元率 | |
| sample rate | 取樣率 | |
| bit depth | 位元深度 | |
| channels | 聲道 | |
| codec | 編解碼器 | not "編碼解碼器" |
| album art | 專輯封面 | "Cover art" - "封面" |
| tag | 標籤 | |
| metadata | 中繼資料 | not "元數據" |
| field | 欄位 | a metadata field |
| value | 值 | |
| properties | 屬性 | |
| ReplayGain | ReplayGain | not translated; not "音量標準化" |
| scan | 掃描 | |

## Playlist and files

| English | 繁體中文 (臺灣) | Notes |
|---|---|---|
| playlist | 播放清單 | |
| playlist tabs | 播放清單分頁 | |
| file | 檔案 | |
| CUE sheet | CUE 曲目表 | |
| folder | 資料夾 | not "目錄" |
| location | 位置 | a URL is "網址" |
| add | 加入 | |
| remove | 移除 | out of a list |
| delete | 刪除 | from disk; "Delete from Disk" - "從磁碟刪除" |
| clear | 清除 | |
| open | 開啟 | |
| load | 載入 | |
| save | 儲存 | |
| rename | 重新命名 | |
| new | 新增 | |
| edit | 編輯 | |
| copy | 複製 | |
| cut | 剪下 | |
| paste | 貼上 | |
| crop | 只保留選取項目 | not "剪裁" |
| select | 選取 | choosing from a dialog or a list |
| selection | 選取項目 | tracks in a playlist |
| select all | 全選 | |
| deselect all | 取消全選 | not "反向全選" |
| invert selection | 反向選取 | |
| sort | 排序 | |
| group by | 分組依據 | |
| ascending | 遞增 | not "順序" |
| descending | 遞減 | not "逆序" |
| search | 搜尋 | |
| find | 尋找 | |
| import | 匯入 | |
| export | 匯出 | |
| media library | 媒體庫 | |
| supported formats | 支援的格式 | |
| symlink | 符號連結 | |

## Settings and dialogs

| English | 繁體中文 (臺灣) | Notes |
|---|---|---|
| preferences | 偏好設定 | the main window and menu item in GTKUI |
| settings | 設定 | a plugin or a dialog; the main window and menu item in CocoaUI |
| configure | 設定 | verb, same word as "settings" |
| configuration | 組態 | |
| default | 預設 | |
| reset to defaults | 重設為預設值 | |
| preset | 預設集 | not "預設值" |
| plugin | 外掛程式 | not "外掛" alone, not "插件" |
| output | 輸出 | "Output plugin" - "輸出外掛程式" |
| input | 輸入 | |
| device | 裝置 | not "設備" |
| enable | 啟用 | |
| disable | 停用 | not "禁用" |
| disabled | 已停用 | |
| on | 開啟 | |
| off | 關閉 | |
| custom | 自訂 | |
| built-in | 內建 | |
| override | 覆蓋 | not "取代", not "置換" |
| apply | 套用 | |
| ok | 確定 | |
| cancel | 取消 | |
| close | 關閉 | |
| quit | 結束 | not "退出" |
| help | 說明 | |
| about | 關於 | |
| changelog | 更新日誌 | |
| license | 授權條款 | |
| translators | 譯者 | |
| language | 語言 | |
| appearance | 外觀 | |
| color | 色彩 | |
| font | 字型 | |
| size | 大小 | |
| bold | 粗體 | |
| italic | 斜體 | |
| alignment | 對齊 | |
| left | 靠左 | alignment |
| right | 靠右 | alignment |
| center | 置中 | alignment |
| icon | 圖示 | |
| label | 標示 | a button / widget label only; not for tags ("標籤") |
| name | 名稱 | |
| type | 類型 | |
| format | 格式 | |
| hotkeys | 快速鍵 | not "快捷鍵" |
| key combination | 按鍵組合 | |
| action | 動作 | |
| proxy | 代理伺服器 | |
| server | 伺服器 | |
| network | 網路 | |
| username | 使用者名稱 | |
| password | 密碼 | |
| port | 連接埠 | |
| address | 位址 | |
| command line | 命令列 | |
| extension | 副檔名 | |
| thread | 執行緒 | |
| pixels | 像素 | |

## UI elements

| English | 繁體中文 (臺灣) | Notes |
|---|---|---|
| window | 視窗 | |
| menu | 選單 | not "清單" |
| button | 按鈕 | |
| tab | 分頁 | not "頁籤" |
| column | 資料欄 | a playlist column; "field" is "欄位" |
| status bar | 狀態列 | not "狀態欄" |
| title bar | 標題列 | |
| system tray | 系統匣 | not "工具列" |
| tray | 系統匣 | |
| layout | 版面配置 | "UI layout" - "介面版面配置" |
| design mode | 設計模式 | |
| widget | 元件 | |
| splitter | 分隔器 | |
| box | 容器 | "HBox" - "水平容器", "VBox" - "垂直容器" |
| log | 日誌 | |
| drag and drop | 拖放 | |
| toolbar | 工具列 | |

## Conversion and processing

| English | 繁體中文 (臺灣) | Notes |
|---|---|---|
| converter | 轉檔器 | |
| convert | 轉檔 | |
| encoder | 編碼器 | |
| DSP | DSP | not translated |
| chain | 處理鏈 | not "連鎖" |
| pipe | 管道 | |
| temporary file | 暫存檔 | |
| source | 來源 | "來源檔案" for a source file |
| clipping | 削波 | not "爆音" |

## Common messages

| English | 繁體中文 (臺灣) | Notes |
|---|---|---|
| error | 錯誤 | |
| warning | 警告 | |
| info | 資訊 | |
| failed to ... | 無法 ... | |
| invalid value | 無效的值 | |
| nothing is selected | 未選取任何項目 | |
| do you really want to ...? | 確定要 ... 嗎？ | |
| loading... | 正在載入... | |
| saving... | 正在儲存... | |
| scanning... | 正在掃描... | |
| none | 無 | |
| all | 全部 | "All files" - "所有檔案" |
| single | 單一 | |
| multiple | 多個 | "Edit Multiple Tracks" - "編輯多個曲目" |
| untitled | 未命名 | |
| recommended | 建議 | |
