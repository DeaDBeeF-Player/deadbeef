# Terminology: Simplified Chinese (zh_CN)

The Simplified Chinese translation of the terms in [en.md](en.md). The sections and the terms are in the same order as in
`en.md`. Use these translations in every UI string.

## Style rules

- Address the user formally, with "您" (e.g. "您确定要退出吗？").
- Chinese has no letter case. Keep format specifiers (`%s`, `%d`), `\n` and markup as in the source.
- Mnemonics use the Chinese convention: the label followed by the letter in parentheses, with the underscore before the
  letter: `_File` - `文件(_F)`, `Cu_t` - `剪切(_T)`. Pick a letter that is unique within the menu.
- Use Chinese full-width punctuation in sentences and labels: a trailing colon is `：` (not `:`), and `？`, `，`, `。`, `（）`
  in running text. Take the ellipsis from the source: it is the single character `…` there, not three ASCII dots, and so
  it is in the translation (not `……`). Leave a space between Chinese text and
  Latin words or numbers only where the existing text does it (e.g. `8 位`, `DSP 预设`, `ID3v2 版本`).
- Buttons and menu items use the bare verb: "添加", "保存", "打开".
- Progress messages: "正在加载…", "正在扫描…".
- The standard macOS menu items take Apple's wording ("前置全部窗口", "显示边栏"), but copy is always "复制", not "拷贝".
- Error messages "Failed to ..." are translated as "...失败" ("保存布局失败"), or "无法..." for a sentence.
- Use "加载" for load (not "载入"), "预设" for preset (not "预设置"), "内置" for built-in (not "内建").
- Do not use Traditional or Taiwan/Hong Kong forms (not "檔案", "資料夾", "播放清單", "軟體").
- Do not translate product and format names: DeaDBeeF, DSP, ReplayGain (and "RG"), ID3v1/ID3v2, APEv2, FLAC, MP3, MP4,
  OggVorbis, URL, HTTP, PipeWire, PulseAudio, ALSA, Last.fm, MusicBrainz.
- "标签" is only for a metadata tag; a UI tab is "标签页". Do not mix them.

## Player and playback

| English | 简体中文 | Notes |
|---|---|---|
| playback | 播放 | menu "Playback" - "播放"; not "回放" |
| play | 播放 | button / menu verb |
| pause | 暂停 | state: "已暂停" |
| stop | 停止 | state: "已停止" |
| previous | 上一曲 | for tracks; "上一个" for other items (album, genre, playlist) |
| next | 下一曲 | for tracks; "下一个" for other items |
| shuffle | 打乱顺序 | mode name; not "随机播放" (that is "random") |
| random | 随机 | mode name; "Play Random" - "随机播放"; "Random Tracks" - "随机音轨" |
| repeat | 重复 | mode name; "Repeat - Off" - "重复 - 关"; the cycling action is "循环切换" |
| playback queue | 播放队列 | "Play Next" - "下次播放", "Play Later" - "稍后播放"; not "播放列队" |
| seek | 跳转 | verb; "Seek 1s Forward" - "前进 1 秒" |
| seekbar | 进度条 | not "拖动条" |
| volume | 音量 | |
| volume bar | 音量条 | |
| playing | 正在播放 | "Playing Track" - "正在播放的音轨" |
| current | 当前 | |
| player | 播放器 | |
| equalizer | 均衡器 | |
| preamp | 前置放大 | not "预增益" |
| band | 频段 | an EQ band; "Zero Bands" - "清零频段"; "band" as a music group is "乐队" |
| gain | 增益 | |
| spectrum | 频谱 | |
| oscilloscope | 示波器 | not "波形" |
| visualization | 可视化 | "Spectrogram" - "声谱图" (not "频谱", that is spectrum), "Vectorscope" - "矢量示波器", its "Persistence" - "余辉" |

## Media and metadata

| English | 简体中文 | Notes |
|---|---|---|
| track | 音轨 | not "曲目", "歌曲", "轨迹"; counter word "条" or "个" |
| album | 专辑 | |
| artist | 艺人 | not "艺术家" |
| album artist | 专辑艺人 | |
| title | 标题 | |
| track number | 音轨号 | |
| disc number | 光盘号 | |
| year | 年份 | |
| date | 日期 | |
| genre | 流派 | |
| composer | 作曲 | the field name; "作曲家" for the person: "Previous Composer" - "上一位作曲家" |
| comment | 注释 | |
| duration | 时长 | |
| length | 长度 | "时长" for a track's duration, "长度" for a buffer or song length setting |
| bitrate | 比特率 | not "码率" |
| sample rate | 采样率 | |
| bit depth | 位深度 | |
| channels | 声道 | |
| codec | 编解码器 | |
| album art | 专辑封面 | "Cover art" - "封面"; "Artwork" - "封面" |
| tag | 标签 | metadata only; a UI tab is "标签页" |
| metadata | 元数据 | |
| field | 字段 | |
| value | 值 | |
| properties | 属性 | |
| ReplayGain | ReplayGain | not translated; not "回放增益" |
| scan | 扫描 | |

## Playlist and files

| English | 简体中文 | Notes |
|---|---|---|
| playlist | 播放列表 | not "歌单", "播放清单" |
| playlist tabs | 播放列表标签页 | |
| file | 文件 | |
| CUE sheet | CUE 表 | |
| folder | 文件夹 | not "目录" |
| location | 位置 | a URL is "URL" |
| add | 添加 | |
| remove | 移除 | only out of a list |
| delete | 删除 | from disk; "Delete from Disk" - "从磁盘删除" |
| clear | 清空 | a playlist or the log; not "清除" |
| open | 打开 | |
| load | 加载 | not "载入" |
| save | 保存 | |
| rename | 重命名 | |
| new | 新建 | "New Playlist" - "新建播放列表" |
| edit | 编辑 | |
| copy | 复制 | |
| cut | 剪切 | |
| paste | 粘贴 | |
| crop | 仅保留所选 | not "剪切" (that is "cut") |
| select | 选择 | choosing from a dialog or a list |
| selection | 选中项 | tracks selected in a playlist |
| select all | 全选 | |
| deselect all | 取消全选 | |
| invert selection | 反选 | |
| sort | 排序 | |
| group by | 分组依据 | |
| ascending | 升序 | |
| descending | 降序 | |
| search | 搜索 | |
| find | 查找 | |
| import | 导入 | |
| export | 导出 | |
| media library | 媒体库 | not "音乐库" |
| supported formats | 支持的格式 | |
| symlink | 符号链接 | not "软链接" |

## Settings and dialogs

| English | 简体中文 | Notes |
|---|---|---|
| preferences | 偏好设置 | the main window and menu item in GTKUI |
| settings | 设置 | a plugin or a dialog; the main window and menu item in CocoaUI |
| configure | 配置 | |
| configuration | 配置 | |
| default | 默认 | |
| reset to defaults | 恢复默认值 | |
| preset | 预设 | not "预设置" |
| plugin | 插件 | |
| output | 输出 | |
| input | 输入 | |
| device | 设备 | |
| enable | 启用 | |
| disable | 禁用 | |
| disabled | 已禁用 | |
| on | 开 | |
| off | 关 | |
| custom | 自定义 | |
| built-in | 内置 | not "内建" |
| override | 覆盖 | |
| apply | 应用 | |
| ok | 确定 | |
| cancel | 取消 | |
| close | 关闭 | |
| quit | 退出 | |
| help | 帮助 | |
| about | 关于 | |
| changelog | 更新日志 | not "更新记录" |
| license | 许可证 | |
| translators | 翻译者 | |
| language | 语言 | |
| appearance | 外观 | |
| color | 颜色 | |
| font | 字体 | |
| size | 大小 | "尺寸" for image/icon dimensions |
| bold | 粗体 | |
| italic | 斜体 | |
| alignment | 对齐 | |
| left | 左对齐 | alignment |
| right | 右对齐 | alignment |
| center | 居中 | alignment |
| icon | 图标 | |
| label | 文字 | a button / widget label only; not "标签" (that is a tag) |
| name | 名称 | "名" only in "文件名", "用户名" |
| type | 类型 | |
| format | 格式 | |
| hotkeys | 快捷键 | not "热键" |
| key combination | 按键组合 | |
| action | 操作 | not "动作" |
| proxy | 代理 | |
| server | 服务器 | |
| network | 网络 | |
| username | 用户名 | |
| password | 密码 | |
| port | 端口 | |
| address | 地址 | |
| command line | 命令行 | |
| extension | 扩展名 | file extension; not "后缀名" |
| thread | 线程 | |
| pixels | 像素 | |

## UI elements

| English | 简体中文 | Notes |
|---|---|---|
| window | 窗口 | |
| menu | 菜单 | |
| button | 按钮 | |
| tab | 标签页 | not "标签" |
| column | 列 | |
| status bar | 状态栏 | |
| title bar | 标题栏 | |
| system tray | 系统托盘 | |
| tray | 托盘 | |
| layout | 布局 | "UI layout" - "界面布局" |
| design mode | 设计模式 | |
| widget | 部件 | |
| splitter | 分隔条 | not "分割线" |
| box | 框 | "HBox" - "水平框", "VBox" - "垂直框" |
| log | 日志 | |
| drag and drop | 拖放 | |
| toolbar | 工具栏 | |

## Conversion and processing

| English | 简体中文 | Notes |
|---|---|---|
| converter | 转换器 | |
| convert | 转换 | |
| encoder | 编码器 | |
| DSP | DSP | not translated |
| chain | 链 | |
| pipe | 管道 | encoder input method only; "PipeWire" is a product name and is not translated |
| temporary file | 临时文件 | |
| source | 源 | "源文件" for a source file |
| clipping | 削波 | |

## Common messages

| English | 简体中文 | Notes |
|---|---|---|
| error | 错误 | |
| warning | 警告 | |
| info | 信息 | |
| failed to ... | ...失败 | "Failed to save the layout" - "保存布局失败" |
| invalid value | 无效的值 | |
| nothing is selected | 未选择任何项目 | |
| do you really want to ...? | 您确定要...吗？ | |
| loading... | 正在加载… | |
| saving... | 正在保存… | |
| scanning... | 正在扫描… | |
| none | 无 | |
| all | 所有 | "所有文件"; "全部" in a menu item such as "Repeat - All" |
| single | 单个 | "Single Value" - "单个值" |
| multiple | 多个 | "Edit Multiple Tracks" - "编辑多个音轨" |
| untitled | 未命名 | |
| recommended | 推荐 | |
