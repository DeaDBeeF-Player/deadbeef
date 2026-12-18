# Linux build of the CocoaUI plugin on top of the ApeKitten AppKit/Foundation implementation (external/ApeKitten).

cocoaui_pdf_images = \
	images/btnBrowseTemplate.pdf \
	images/btnduplicateTemplate.pdf \
	images/btnKeyboardTemplate.pdf \
	images/btnnextTemplate.pdf \
	images/btnpauseTemplate.pdf \
	images/btnplayTemplate.pdf \
	images/btnprevTemplate.pdf \
	images/btnstopTemplate.pdf \
	images/bufferingTemplate.pdf \
	images/iconAppearanceTemplate.pdf \
	images/iconDSPTemplate.pdf \
	images/iconGUISettingsTemplate.pdf \
	images/iconLibraryTemplate.pdf \
	images/iconNetworkTemplate.pdf \
	images/iconPlaybackTemplate.pdf \
	images/iconPluginsTemplate.pdf \
	images/iconSoundTemplate.pdf

# EXTRA_DIST stays outside of the conditional: "make dist" must put these files into the tarball also when configured
# without CocoaUI. The sources in the _SOURCES lists below are distributed either way, headers have to be listed here.
cocoaui_headers = \
	AppDelegate.h \
	ConverterWindowController.h \
	CoverManager.h \
	DdbCocoaUI.h \
	DdbTabStrip/DdbTabStrip.h \
	DdbTabStrip/DdbTabStripViewController.h \
	DesignMode/DesignModeDefs.h \
	DesignMode/DesignModeDeps.h \
	DesignMode/DesignModeEventHandler.h \
	DesignMode/DesignModeState.h \
	DesignMode/LayoutManager.h \
	DesignMode/WidgetBase.h \
	DesignMode/WidgetFactory.h \
	DesignMode/WidgetMenuBuilder.h \
	DesignMode/WidgetSerializer.h \
	DesignMode/WidgetTopLevelView.h \
	DesignMode/Widgets/AlbumArt/AlbumArtWidget.h \
	DesignMode/Widgets/AlbumArt/AlbumArtWidgetViewController.h \
	DesignMode/Widgets/ChiptuneVoices/ChiptuneVoicesViewController.h \
	DesignMode/Widgets/ChiptuneVoices/ChiptuneVoicesWidget.h \
	DesignMode/Widgets/HolderWidget.h \
	DesignMode/Widgets/Lyrics/LyricsViewController.h \
	DesignMode/Widgets/Lyrics/LyricsWidget.h \
	DesignMode/Widgets/PlaceholderWidget.h \
	DesignMode/Widgets/PlaylistBrowser/PlaylistBrowserViewController.h \
	DesignMode/Widgets/PlaylistBrowserWidget.h \
	DesignMode/Widgets/PlaylistWidget.h \
	DesignMode/Widgets/PlaylistWithTabsWidget.h \
	DesignMode/Widgets/PluginWidget.h \
	DesignMode/Widgets/ScopeWidget.h \
	DesignMode/Widgets/SelectionPropertiesWidget.h \
	DesignMode/Widgets/SpectrogramWidget.h \
	DesignMode/Widgets/SpectrumAnalyzerWidget.h \
	DesignMode/Widgets/SplitterWidget.h \
	DesignMode/Widgets/Tabs/RenameTabViewController.h \
	DesignMode/Widgets/Tabs/TabsWidget.h \
	DesignMode/Widgets/VectorscopeWidget.h \
	EditColumnWindowController.h \
	EqualizerWindowController.h \
	GroupByCustomWindowController.h \
	HelpWindowController.h \
	KeyboardShortcuts/KeyboardShortcutConverter.h \
	KeyboardShortcuts/KeyboardShortcutEditorViewController.h \
	KeyboardShortcuts/KeyboardShortcutEditorWindowController.h \
	KeyboardShortcuts/KeyboardShortcutManager+ViewController.h \
	KeyboardShortcuts/KeyboardShortcutManager.h \
	KeyboardShortcuts/KeyboardShortcutTextField.h \
	KeyboardShortcuts/KeyboardShortcutViewItem.h \
	KeyboardShortcuts/keyboard_shortcut_serializer.h \
	KeyboardShortcuts/keyboard_shortcuts.h \
	LogWindowController.h \
	MainContentViewController.h \
	MainWindow.h \
	MainWindowController.h \
	MediaLibrary/MediaLibraryItem.h \
	MediaLibrary/MediaLibraryManager.h \
	MediaLibrary/MediaLibraryOutlineView.h \
	MediaLibrary/MediaLibraryOutlineViewController.h \
	NowPlayable/NowPlayable.h \
	Playlist/DdbListviewDelegate.h \
	Playlist/DdbPlayItemPasteboardSerializer.h \
	Playlist/PinnedGroupTitleView.h \
	Playlist/PlaylistContentView.h \
	Playlist/PlaylistDataModel.h \
	Playlist/PlaylistDropHandler.h \
	Playlist/PlaylistGroup.h \
	Playlist/PlaylistHeaderView.h \
	Playlist/PlaylistLocalDragDropHolder.h \
	Playlist/PlaylistView.h \
	Playlist/PlaylistViewController.h \
	Playlist/SearchViewController.h \
	Playlist/SearchWindowController.h \
	Preferences/AppearancePreferencesViewController.h \
	Preferences/DspPreferencesViewController.h \
	Preferences/GuiPreferencesWindowController.h \
	Preferences/MediaLibraryPreferencesViewController.h \
	Preferences/NetworkPreferencesViewController.h \
	Preferences/PlaybackPreferencesViewController.h \
	Preferences/PluginsPreferencesViewController.h \
	Preferences/PreferencesPluginEntry.h \
	Preferences/PreferencesWindowController.h \
	Preferences/SoundPreferencesViewController.h \
	PropertySheetContentView.h \
	PropertySheetViewController.h \
	QuickLook/QuickLookViewController.h \
	RelocateWindowController.h \
	ReplayGainScannerController.h \
	Scriptable/ScriptableErrorViewer.h \
	Scriptable/ScriptableNodeEditorViewController.h \
	Scriptable/ScriptableNodeEditorWindowController.h \
	Scriptable/ScriptablePropertySheetDataSource.h \
	Scriptable/ScriptableProtocols.h \
	Scriptable/ScriptableSelectViewController.h \
	Scriptable/ScriptableTableDataSource.h \
	SplitViewMainWindow/MainWindowSidebarViewController.h \
	SplitViewMainWindow/SidebarSplitViewController.h \
	SplitViewMainWindow/SidebarSplitViewItem.h \
	TrackProperties/AddField/AddNewFieldWindowController.h \
	TrackProperties/EditMultipleValues/EditMultipleValuesWindowController.h \
	TrackProperties/EditSingleValue/EditSingleValueWindowController.h \
	TrackProperties/TrackPropertiesListItem.h \
	TrackProperties/TrackPropertiesListViewController.h \
	TrackProperties/TrackPropertiesManager.h \
	TrackProperties/TrackPropertiesMultipleFieldsTableData.h \
	TrackProperties/TrackPropertiesNullFormatter.h \
	TrackProperties/TrackPropertiesSingleLineFormatter.h \
	TrackProperties/TrackPropertiesWindowController.h \
	Undo/DdbUndoBuffer.h \
	Undo/DdbUndoBufferRetainer.h \
	Undo/NSUndoManager+DdbUndoBuffer.h \
	Undo/UndoIntegration.h \
	Utility/AlbumArtImageView.h \
	Utility/BorderedTableRowView.h \
	Utility/BrowseButton.h \
	Utility/DdbShared.h \
	Utility/DdbTableViewRightClickActivate.h \
	Utility/DdbTitleFormattingHelpButton.h \
	Utility/DeletePlaylistConfirmationController.h \
	Utility/FlippedClipView.h \
	Utility/NSImage+Additions.h \
	Utility/NSMenu+ActionItems.h \
	Utility/PlaylistContextMenu.h \
	Utility/PluginActionMenuItem.h \
	Utility/RenamePlaylistViewController.h \
	Utility/SegmentedTabView.h \
	Utility/TableViewWithReturnAction.h \
	Utility/TrackContextMenu.h \
	Utility/TrackPositionFormatter.h \
	Utility/WeakRefWrapper.h \
	Utility/Weakify.h \
	Visualization/Scope/Models/ScopeSettings.h \
	Visualization/Scope/Preferences/ScopePreferencesViewController.h \
	Visualization/Scope/Preferences/ScopePreferencesWindowController.h \
	Visualization/Scope/ScopeVisualizationViewController.h \
	Visualization/Shared/MetalBufferLoop.h \
	Visualization/Shared/MetalView.h \
	Visualization/Shared/ScopeShaderTypes.h \
	Visualization/Shared/ShaderRenderer.h \
	Visualization/Shared/ShaderRendererTypes.h \
	Visualization/Shared/SpectrogramShaderTypes.h \
	Visualization/Shared/SpectrumShaderTypes.h \
	Visualization/Shared/VectorscopeShaderTypes.h \
	Visualization/Shared/VisualizationSettingsUtil.h \
	Visualization/Shared/VisualizationViewController.h \
	Visualization/Spectrogram/Models/SpectrogramSettings.h \
	Visualization/Spectrogram/Preferences/SpectrogramPreferencesViewController.h \
	Visualization/Spectrogram/SpectrogramHistory.h \
	Visualization/Spectrogram/SpectrogramLabelsView.h \
	Visualization/Spectrogram/SpectrogramVisualizationViewController.h \
	Visualization/SpectrumAnalyzer/Models/SpectrumAnalyzerSettings.h \
	Visualization/SpectrumAnalyzer/Preferences/SpectrumAnalyzerPreferencesViewController.h \
	Visualization/SpectrumAnalyzer/Preferences/SpectrumAnalyzerPreferencesWindowController.h \
	Visualization/SpectrumAnalyzer/SpectrumAnalyzerLabelsView.h \
	Visualization/SpectrumAnalyzer/SpectrumAnalyzerVisualizationViewController.h \
	Visualization/Vectorscope/Models/VectorscopeSettings.h \
	Visualization/Vectorscope/Preferences/VectorscopePreferencesViewController.h \
	Visualization/Vectorscope/VectorscopeOverlayView.h \
	Visualization/Vectorscope/VectorscopeRenderer.h \
	Visualization/Vectorscope/VectorscopeVisualizationViewController.h \
	cocoaui_api.h \
	widgets/CustomToolbarItem.h \
	widgets/DdbSeekBar.h \
	widgets/DdbVolumeBar.h \
	widgets/SeekbarOverlay.h

apekitten_headers = \
	../../external/ApeKitten/ApeKitten/AppKit/AppKit.h \
	../../external/ApeKitten/ApeKitten/AppKit/CRCassowary.h \
	../../external/ApeKitten/ApeKitten/AppKit/NSAlert.h \
	../../external/ApeKitten/ApeKitten/AppKit/NSAppKitCompat.h \
	../../external/ApeKitten/ApeKitten/AppKit/NSApplication.h \
	../../external/ApeKitten/ApeKitten/AppKit/NSBezierPath.h \
	../../external/ApeKitten/ApeKitten/AppKit/NSBox.h \
	../../external/ApeKitten/ApeKitten/AppKit/NSButton.h \
	../../external/ApeKitten/ApeKitten/AppKit/NSCell.h \
	../../external/ApeKitten/ApeKitten/AppKit/NSColor.h \
	../../external/ApeKitten/ApeKitten/AppKit/NSContainers.h \
	../../external/ApeKitten/ApeKitten/AppKit/NSControl.h \
	../../external/ApeKitten/ApeKitten/AppKit/NSControlsExtra.h \
	../../external/ApeKitten/ApeKitten/AppKit/NSEvent.h \
	../../external/ApeKitten/ApeKitten/AppKit/NSFont.h \
	../../external/ApeKitten/ApeKitten/AppKit/NSGraphicsContext.h \
	../../external/ApeKitten/ApeKitten/AppKit/NSImage.h \
	../../external/ApeKitten/ApeKitten/AppKit/NSImageView.h \
	../../external/ApeKitten/ApeKitten/AppKit/NSMenu.h \
	../../external/ApeKitten/ApeKitten/AppKit/NSPanels.h \
	../../external/ApeKitten/ApeKitten/AppKit/NSPasteboard.h \
	../../external/ApeKitten/ApeKitten/AppKit/NSProgressIndicator.h \
	../../external/ApeKitten/ApeKitten/AppKit/NSSlider.h \
	../../external/ApeKitten/ApeKitten/AppKit/NSStackView.h \
	../../external/ApeKitten/ApeKitten/AppKit/NSTableView.h \
	../../external/ApeKitten/ApeKitten/AppKit/NSTextField.h \
	../../external/ApeKitten/ApeKitten/AppKit/NSView.h \
	../../external/ApeKitten/ApeKitten/AppKit/NSViewController.h \
	../../external/ApeKitten/ApeKitten/AppKit/NSWindow.h \
	../../external/ApeKitten/ApeKitten/AppKit/_CRAppKitInternal.h \
	../../external/ApeKitten/ApeKitten/AppKit/gtk/_cr_backend.h \
	../../external/ApeKitten/ApeKitten/AppKit/gtk/_cr_gtk.h \
	../../external/ApeKitten/ApeKitten/Cocoa/Cocoa.h \
	../../external/ApeKitten/ApeKitten/CoreGraphics/CoreGraphics.h \
	../../external/ApeKitten/ApeKitten/CoreImage/CIFilter.h \
	../../external/ApeKitten/ApeKitten/CoreImage/CIFilterBuiltins.h \
	../../external/ApeKitten/ApeKitten/Foundation/Foundation.h \
	../../external/ApeKitten/ApeKitten/Foundation/NSArray.h \
	../../external/ApeKitten/ApeKitten/Foundation/NSCharacterSet.h \
	../../external/ApeKitten/ApeKitten/Foundation/NSData.h \
	../../external/ApeKitten/ApeKitten/Foundation/NSDictionary.h \
	../../external/ApeKitten/ApeKitten/Foundation/NSError.h \
	../../external/ApeKitten/ApeKitten/Foundation/NSExtra.h \
	../../external/ApeKitten/ApeKitten/Foundation/NSGeometry.h \
	../../external/ApeKitten/ApeKitten/Foundation/NSIndexSet.h \
	../../external/ApeKitten/ApeKitten/Foundation/NSKeyValueObserving.h \
	../../external/ApeKitten/ApeKitten/Foundation/NSKeyedArchiver.h \
	../../external/ApeKitten/ApeKitten/Foundation/NSNotification.h \
	../../external/ApeKitten/ApeKitten/Foundation/NSNumber.h \
	../../external/ApeKitten/ApeKitten/Foundation/NSObjCRuntime.h \
	../../external/ApeKitten/ApeKitten/Foundation/NSObject.h \
	../../external/ApeKitten/ApeKitten/Foundation/NSServices.h \
	../../external/ApeKitten/ApeKitten/Foundation/NSString.h \
	../../external/ApeKitten/ApeKitten/Foundation/NSTimer.h \
	../../external/ApeKitten/ApeKitten/Foundation/NSURL.h \
	../../external/ApeKitten/ApeKitten/Foundation/NSURLSession.h \
	../../external/ApeKitten/ApeKitten/MediaPlayer/MediaPlayer.h \
	../../external/ApeKitten/ApeKitten/Metal/Metal.h \
	../../external/ApeKitten/ApeKitten/PDF/pdficon.h \
	../../external/ApeKitten/ApeKitten/PDF/pdficon_cg.h \
	../../external/ApeKitten/ApeKitten/PDF/pdficon_internal.h \
	../../external/ApeKitten/ApeKitten/QuartzCore/CALayer.h \
	../../external/ApeKitten/ApeKitten/QuartzCore/CAMetalLayer.h \
	../../external/ApeKitten/ApeKitten/QuartzCore/CATextLayer.h \
	../../external/ApeKitten/ApeKitten/QuartzCore/CATransaction.h \
	../../external/ApeKitten/ApeKitten/QuartzCore/QuartzCore.h \
	../../external/ApeKitten/ApeKitten/UniformTypeIdentifiers/UniformTypeIdentifiers.h \
	../../external/ApeKitten/ApeKitten/simd/simd.h \
	../../external/ApeKitten/runtime/objc/objc.h \
	../../external/ApeKitten/runtime/objc/runtime.h

EXTRA_DIST = \
	deadbeef-Prefix.pch \
	deadbeef-Info.plist \
	help-cocoa.txt \
	../../osx/Credits.rtf \
	../../external/ApeKitten/LICENSE \
	$(cocoaui_pdf_images) \
	$(cocoaui_headers) \
	$(apekitten_headers)

# Built-in UI layouts (the file names have spaces, so the folder is distributed as a whole, like gtkui does)
EXTRA_DIST += DesignMode/UILayouts

if HAVE_COCOAUI

apekitten_path = $(top_srcdir)/external/ApeKitten
cocoaui_path = $(top_srcdir)/plugins/cocoaui

OBJC_RUNTIME_FLAGS = -fobjc-runtime=gnustep-2.0 -fobjc-arc -fblocks

APEKITTEN_INCLUDES = \
	-I$(apekitten_path)/runtime \
	-I$(apekitten_path)/ApeKitten \
	-I/usr/local/include

COCOAUI_INCLUDES = \
	-I$(top_srcdir)/include \
	-I$(top_srcdir)/src \
	-I$(top_srcdir)/shared \
	-I$(top_srcdir)/shared/analyzer \
	-I$(top_srcdir)/shared/filereader \
	-I$(top_srcdir)/shared/scope \
	-I$(top_srcdir)/shared/scriptable \
	-I$(top_srcdir)/shared/spectrogram \
	-I$(top_srcdir)/shared/undo \
	-I$(top_srcdir)/shared/vectorscope \
	-I$(top_srcdir)/plugins/artwork \
	-I$(top_srcdir)/plugins/medialib \
	-I$(top_srcdir)/plugins/rg_scanner \
	-I$(top_srcdir)/external/mp4p/include \
	-I$(top_srcdir)/external/jansson \
	-I$(cocoaui_path) \
	-I$(cocoaui_path)/DdbTabStrip \
	-I$(cocoaui_path)/DesignMode \
	-I$(cocoaui_path)/DesignMode/Widgets \
	-I$(cocoaui_path)/DesignMode/Widgets/AlbumArt \
	-I$(cocoaui_path)/DesignMode/Widgets/ChiptuneVoices \
	-I$(cocoaui_path)/DesignMode/Widgets/Lyrics \
	-I$(cocoaui_path)/DesignMode/Widgets/PlaylistBrowser \
	-I$(cocoaui_path)/DesignMode/Widgets/Tabs \
	-I$(cocoaui_path)/KeyboardShortcuts \
	-I$(cocoaui_path)/MediaLibrary \
	-I$(cocoaui_path)/NowPlayable \
	-I$(cocoaui_path)/Playlist \
	-I$(cocoaui_path)/Preferences \
	-I$(cocoaui_path)/QuickLook \
	-I$(cocoaui_path)/Scriptable \
	-I$(cocoaui_path)/SplitViewMainWindow \
	-I$(cocoaui_path)/TrackProperties \
	-I$(cocoaui_path)/TrackProperties/AddField \
	-I$(cocoaui_path)/TrackProperties/EditMultipleValues \
	-I$(cocoaui_path)/TrackProperties/EditSingleValue \
	-I$(cocoaui_path)/Undo \
	-I$(cocoaui_path)/Utility \
	-I$(cocoaui_path)/Visualization \
	-I$(cocoaui_path)/Visualization/Scope \
	-I$(cocoaui_path)/Visualization/Scope/Models \
	-I$(cocoaui_path)/Visualization/Scope/Preferences \
	-I$(cocoaui_path)/Visualization/Shared \
	-I$(cocoaui_path)/Visualization/Spectrogram \
	-I$(cocoaui_path)/Visualization/Spectrogram/Models \
	-I$(cocoaui_path)/Visualization/Spectrogram/Preferences \
	-I$(cocoaui_path)/Visualization/SpectrumAnalyzer \
	-I$(cocoaui_path)/Visualization/SpectrumAnalyzer/Models \
	-I$(cocoaui_path)/Visualization/SpectrumAnalyzer/Preferences \
	-I$(cocoaui_path)/Visualization/Vectorscope \
	-I$(cocoaui_path)/Visualization/Vectorscope/Models \
	-I$(cocoaui_path)/Visualization/Vectorscope/Preferences \
	-I$(cocoaui_path)/widgets

# Two plugins, one per GTK version: ddb_gui_cocoaui_GTK3 (./configure --enable-cocoaui-gtk3) and ddb_gui_cocoaui_GTK4
# (--enable-cocoaui-gtk4). Both can be built in one tree (every target has its own flags, so
# its own object files); a process can load only one of them, because GTK3 and GTK4 cannot live together.
#
# ApeKitten: Objective-C runtime, Foundation and AppKit on top of GTK3 or GTK4, as a convenience library per GTK
# version. The two libraries have the same sources, except for the files of AppKit/gtk3 or AppKit/gtk4 (the same
# lists as in external/ApeKitten/Makefile). Both are named in _SOURCES below, so "make dist" takes the files of both
# backends whatever configure chose.

apekitten_common_sources = \
	../../external/ApeKitten/runtime/objc_runtime.c \
	../../external/ApeKitten/runtime/dispatch_glib_bridge.c \
	../../external/ApeKitten/ApeKitten/Foundation/Foundation.m \
	../../external/ApeKitten/ApeKitten/Foundation/NSCollections.m \
	../../external/ApeKitten/ApeKitten/Foundation/NSServices.m \
	../../external/ApeKitten/ApeKitten/Foundation/NSKeyedArchiver.m \
	../../external/ApeKitten/ApeKitten/Foundation/NSFoundationNet.m \
	../../external/ApeKitten/ApeKitten/Foundation/NSExtra.m \
	../../external/ApeKitten/ApeKitten/Foundation/NSKeyValueObserving.m \
	../../external/ApeKitten/ApeKitten/CoreGraphics/CoreGraphics.m \
	../../external/ApeKitten/ApeKitten/PDF/pdficon.c \
	../../external/ApeKitten/ApeKitten/PDF/pdficon_content.c \
	../../external/ApeKitten/ApeKitten/PDF/pdficon_flate.c \
	../../external/ApeKitten/ApeKitten/PDF/pdficon_cg.m \
	../../external/ApeKitten/ApeKitten/Metal/Metal.m \
	../../external/ApeKitten/ApeKitten/QuartzCore/QuartzCore.m \
	../../external/ApeKitten/ApeKitten/MediaPlayer/MediaPlayer.m \
	../../external/ApeKitten/ApeKitten/CoreImage/CoreImage.m \
	../../external/ApeKitten/ApeKitten/UniformTypeIdentifiers/UniformTypeIdentifiers.m \
	../../external/ApeKitten/ApeKitten/AppKit/NSGraphics.m \
	../../external/ApeKitten/ApeKitten/AppKit/NSView.m \
	../../external/ApeKitten/ApeKitten/AppKit/NSWidgets.m \
	../../external/ApeKitten/ApeKitten/AppKit/NSAppKitCore.m \
	../../external/ApeKitten/ApeKitten/AppKit/NSAppKitExtra.m \
	../../external/ApeKitten/ApeKitten/AppKit/NSAppKitCompat.m \
	../../external/ApeKitten/ApeKitten/AppKit/AppKit.m

# The files of one GTK backend: the same list as the "gtk3/*.m" or "gtk4/*.m" of external/ApeKitten/Makefile
apekitten_gtk3_sources = \
	../../external/ApeKitten/ApeKitten/AppKit/gtk3/CRDnd.m \
	../../external/ApeKitten/ApeKitten/AppKit/gtk3/CRInput.m \
	../../external/ApeKitten/ApeKitten/AppKit/gtk3/CRViewWidget.m

apekitten_gtk4_sources = \
	../../external/ApeKitten/ApeKitten/AppKit/gtk4/CRViewWidget.m

noinst_LTLIBRARIES =
pkglib_LTLIBRARIES =

if HAVE_COCOAUI_GTK3
noinst_LTLIBRARIES += libapekitten-gtk3.la
pkglib_LTLIBRARIES += ddb_gui_cocoaui_GTK3.la
endif
if HAVE_COCOAUI_GTK4
noinst_LTLIBRARIES += libapekitten-gtk4.la
pkglib_LTLIBRARIES += ddb_gui_cocoaui_GTK4.la
endif

libapekitten_gtk3_la_SOURCES = $(apekitten_common_sources) $(apekitten_gtk3_sources)
libapekitten_gtk4_la_SOURCES = $(apekitten_common_sources) $(apekitten_gtk4_sources)

# objc_msgSend for the target architecture (configure disables CocoaUI on the others); "make dist" takes both files
if APEKITTEN_ASM_X86_64
libapekitten_gtk3_la_SOURCES += ../../external/ApeKitten/runtime/objc_msgSend_x86_64.S
libapekitten_gtk4_la_SOURCES += ../../external/ApeKitten/runtime/objc_msgSend_x86_64.S
endif
if APEKITTEN_ASM_AARCH64
libapekitten_gtk3_la_SOURCES += ../../external/ApeKitten/runtime/objc_msgSend_aarch64.S
libapekitten_gtk4_la_SOURCES += ../../external/ApeKitten/runtime/objc_msgSend_aarch64.S
endif

# -DCR_GTK selects the backend inside the shared sources (ApeKitten/AppKit/gtk/_cr_gtk.h), for the plugin too
libapekitten_gtk3_la_CFLAGS = $(CFLAGS) -fPIC -DCR_GTK=3 $(APEKITTEN_INCLUDES) $(COCOAUI_GTK3_CFLAGS)
libapekitten_gtk4_la_CFLAGS = $(CFLAGS) -fPIC -DCR_GTK=4 $(APEKITTEN_INCLUDES) $(COCOAUI_GTK4_CFLAGS)
libapekitten_gtk3_la_OBJCFLAGS = $(OBJCFLAGS) -fPIC -DCR_GTK=3 $(OBJC_RUNTIME_FLAGS) $(APEKITTEN_INCLUDES) $(COCOAUI_GTK3_CFLAGS)
libapekitten_gtk4_la_OBJCFLAGS = $(OBJCFLAGS) -fPIC -DCR_GTK=4 $(OBJC_RUNTIME_FLAGS) $(APEKITTEN_INCLUDES) $(COCOAUI_GTK4_CFLAGS)
libapekitten_gtk3_la_CCASFLAGS = $(CCASFLAGS) -fPIC
libapekitten_gtk4_la_CCASFLAGS = $(CCASFLAGS) -fPIC

# The plugins

# GUI plugins are discovered by the core by the "ddb_gui_<Name>" file name, with the "<file name without .so>_load"
# entry point, so ddb_gui_cocoaui_GTK3.so needs "ddb_gui_cocoaui_GTK3_load". main.m names that function with the
# COCOAUI_PLUGIN_LOAD macro, which each plugin defines for its own file name below.

cocoaui_sources = \
	../../src/utf8.c \
	main.m \
	AppDelegate.m \
	ConverterWindowController.m \
	CoverManager.m \
	DdbCocoaUI.m \
	DdbTabStrip/DdbTabStrip.m \
	DdbTabStrip/DdbTabStripViewController.m \
	DesignMode/DesignModeDeps.m \
	DesignMode/DesignModeEventHandler.m \
	DesignMode/DesignModeState.m \
	DesignMode/LayoutManager.m \
	DesignMode/WidgetBase.m \
	DesignMode/WidgetFactory.m \
	DesignMode/WidgetMenuBuilder.m \
	DesignMode/Widgets/AlbumArt/AlbumArtWidget.m \
	DesignMode/Widgets/AlbumArt/AlbumArtWidgetViewController.m \
	DesignMode/Widgets/ChiptuneVoices/ChiptuneVoicesViewController.m \
	DesignMode/Widgets/ChiptuneVoices/ChiptuneVoicesWidget.m \
	DesignMode/Widgets/HolderWidget.m \
	DesignMode/Widgets/Lyrics/LyricsViewController.m \
	DesignMode/Widgets/Lyrics/LyricsWidget.m \
	DesignMode/Widgets/PlaceholderWidget.m \
	DesignMode/Widgets/PlaylistBrowser/PlaylistBrowserViewController.m \
	DesignMode/Widgets/PlaylistBrowserWidget.m \
	DesignMode/Widgets/PlaylistWidget.m \
	DesignMode/Widgets/PlaylistWithTabsWidget.m \
	DesignMode/Widgets/PluginWidget.m \
	DesignMode/Widgets/ScopeWidget.m \
	DesignMode/Widgets/SelectionPropertiesWidget.m \
	DesignMode/Widgets/SpectrogramWidget.m \
	DesignMode/Widgets/SpectrumAnalyzerWidget.m \
	DesignMode/Widgets/SplitterWidget.m \
	DesignMode/Widgets/Tabs/RenameTabViewController.m \
	DesignMode/Widgets/Tabs/TabsWidget.m \
	DesignMode/Widgets/VectorscopeWidget.m \
	DesignMode/WidgetSerializer.m \
	DesignMode/WidgetTopLevelView.m \
	EditColumnWindowController.m \
	EqualizerWindowController.m \
	GroupByCustomWindowController.m \
	HelpWindowController.m \
	KeyboardShortcuts/keyboard_shortcut_serializer.c \
	KeyboardShortcuts/keyboard_shortcuts.c \
	KeyboardShortcuts/KeyboardShortcutConverter.m \
	KeyboardShortcuts/KeyboardShortcutEditorViewController.m \
	KeyboardShortcuts/KeyboardShortcutEditorWindowController.m \
	KeyboardShortcuts/KeyboardShortcutManager.m \
	KeyboardShortcuts/KeyboardShortcutTextField.m \
	KeyboardShortcuts/KeyboardShortcutViewItem.m \
	LogWindowController.m \
	MainContentViewController.m \
	MainWindow.m \
	MainWindowController.m \
	MediaLibrary/MediaLibraryItem.m \
	MediaLibrary/MediaLibraryManager.m \
	MediaLibrary/MediaLibraryOutlineView.m \
	MediaLibrary/MediaLibraryOutlineViewController.m \
	NowPlayable/NowPlayable.m \
	Playlist/DdbPlayItemPasteboardSerializer.m \
	Playlist/PinnedGroupTitleView.m \
	Playlist/PlaylistContentView.m \
	Playlist/PlaylistDataModel.m \
	Playlist/PlaylistDropHandler.m \
	Playlist/PlaylistGroup.m \
	Playlist/PlaylistHeaderView.m \
	Playlist/PlaylistLocalDragDropHolder.m \
	Playlist/PlaylistView.m \
	Playlist/PlaylistViewController.m \
	Playlist/SearchViewController.m \
	Playlist/SearchWindowController.m \
	Preferences/AppearancePreferencesViewController.m \
	Preferences/DspPreferencesViewController.m \
	Preferences/GuiPreferencesWindowController.m \
	Preferences/MediaLibraryPreferencesViewController.m \
	Preferences/NetworkPreferencesViewController.m \
	Preferences/PlaybackPreferencesViewController.m \
	Preferences/PluginsPreferencesViewController.m \
	Preferences/PreferencesPluginEntry.m \
	Preferences/PreferencesWindowController.m \
	Preferences/SoundPreferencesViewController.m \
	PropertySheetContentView.m \
	PropertySheetViewController.m \
	QuickLook/QuickLookViewController.m \
	RelocateWindowController.m \
	ReplayGainScannerController.m \
	Scriptable/ScriptableErrorViewer.m \
	Scriptable/ScriptableNodeEditorViewController.m \
	Scriptable/ScriptableNodeEditorWindowController.m \
	Scriptable/ScriptablePropertySheetDataSource.m \
	Scriptable/ScriptableSelectViewController.m \
	Scriptable/ScriptableTableDataSource.m \
	SplitViewMainWindow/MainWindowSidebarViewController.m \
	SplitViewMainWindow/SidebarSplitViewController.m \
	SplitViewMainWindow/SidebarSplitViewItem.m \
	TrackProperties/AddField/AddNewFieldWindowController.m \
	TrackProperties/EditMultipleValues/EditMultipleValuesWindowController.m \
	TrackProperties/EditSingleValue/EditSingleValueWindowController.m \
	TrackProperties/TrackPropertiesListItem.m \
	TrackProperties/TrackPropertiesListViewController.m \
	TrackProperties/TrackPropertiesManager.m \
	TrackProperties/TrackPropertiesMultipleFieldsTableData.m \
	TrackProperties/TrackPropertiesNullFormatter.m \
	TrackProperties/TrackPropertiesSingleLineFormatter.m \
	TrackProperties/TrackPropertiesWindowController.m \
	Undo/DdbUndoBuffer.m \
	Undo/DdbUndoBufferRetainer.m \
	Undo/NSUndoManager+DdbUndoBuffer.m \
	Undo/UndoIntegration.m \
	Utility/AlbumArtImageView.m \
	Utility/BorderedTableRowView.m \
	Utility/BrowseButton.m \
	Utility/DdbShared.m \
	Utility/DdbTableViewRightClickActivate.m \
	Utility/DdbTitleFormattingHelpButton.m \
	Utility/DeletePlaylistConfirmationController.m \
	Utility/FlippedClipView.m \
	Utility/NSImage+Additions.m \
	Utility/NSMenu+ActionItems.m \
	Utility/PlaylistContextMenu.m \
	Utility/PluginActionMenuItem.m \
	Utility/RenamePlaylistViewController.m \
	Utility/SegmentedTabView.m \
	Utility/TableViewWithReturnAction.m \
	Utility/TrackContextMenu.m \
	Utility/TrackPositionFormatter.m \
	Utility/WeakRefWrapper.m \
	Visualization/Scope/Models/ScopeSettings.m \
	Visualization/Scope/Preferences/ScopePreferencesViewController.m \
	Visualization/Scope/Preferences/ScopePreferencesWindowController.m \
	Visualization/Scope/ScopeVisualizationViewController.m \
	Visualization/Shared/MetalBufferLoop.m \
	Visualization/Shared/MetalView.m \
	Visualization/Shared/ShaderRenderer.m \
	Visualization/Shared/VisualizationSettingsUtil.m \
	Visualization/Shared/VisualizationViewController.m \
	Visualization/Spectrogram/Models/SpectrogramSettings.m \
	Visualization/Spectrogram/Preferences/SpectrogramPreferencesViewController.m \
	Visualization/Spectrogram/SpectrogramHistory.m \
	Visualization/Spectrogram/SpectrogramLabelsView.m \
	Visualization/Spectrogram/SpectrogramVisualizationViewController.m \
	Visualization/SpectrumAnalyzer/Models/SpectrumAnalyzerSettings.m \
	Visualization/SpectrumAnalyzer/Preferences/SpectrumAnalyzerPreferencesViewController.m \
	Visualization/SpectrumAnalyzer/Preferences/SpectrumAnalyzerPreferencesWindowController.m \
	Visualization/SpectrumAnalyzer/SpectrumAnalyzerLabelsView.m \
	Visualization/SpectrumAnalyzer/SpectrumAnalyzerVisualizationViewController.m \
	Visualization/Vectorscope/Models/VectorscopeSettings.m \
	Visualization/Vectorscope/Preferences/VectorscopePreferencesViewController.m \
	Visualization/Vectorscope/VectorscopeOverlayView.m \
	Visualization/Vectorscope/VectorscopeRenderer.m \
	Visualization/Vectorscope/VectorscopeVisualizationViewController.m \
	widgets/CustomToolbarItem.m \
	widgets/DdbSeekBar.m \
	widgets/DdbVolumeBar.m \
	widgets/SeekbarOverlay.m \
	../../shared/analyzer/analyzer.c \
	../../shared/ctmap.c \
	../../shared/deletefromdisk.c \
	../../shared/eqpreset.c \
	../../shared/filereader/filereader.c \
	../../shared/growableBuffer.c \
	../../shared/mp4tagutil.c \
	../../shared/parser.c \
	../../shared/plpaste.c \
	../../shared/pluginsettings.c \
	../../shared/relocate.c \
	../../shared/scope/scope.c \
	../../shared/scriptable/scriptable.c \
	../../shared/scriptable/scriptable_dsp.c \
	../../shared/scriptable/scriptable_encoder.c \
	../../shared/scriptable/scriptable_model.c \
	../../shared/spectrogram/spectrogram.c \
	../../shared/tftintutil.c \
	../../shared/trkproperties_shared.c \
	../../shared/undo/undobuffer.c \
	../../shared/undo/undomanager.c \
	../../shared/vectorscope/vectorscope.c

ddb_gui_cocoaui_GTK3_la_SOURCES = $(cocoaui_sources)
ddb_gui_cocoaui_GTK3_la_LDFLAGS =-module -avoid-version -L/usr/local/lib -Wl,-rpath,/usr/local/lib
ddb_gui_cocoaui_GTK3_la_LIBADD =libapekitten-gtk3.la ../../external/libmp4p.la $(LDADD) $(COCOAUI_GTK3_LIBS) $(JANSSON_LIBS) -ldispatch -lBlocksRuntime -lcurl -lz -lpthread -lm
ddb_gui_cocoaui_GTK3_la_CFLAGS =$(CFLAGS) -fPIC -fblocks -DCR_GTK=3 $(APEKITTEN_INCLUDES) $(COCOAUI_INCLUDES) $(COCOAUI_GTK3_CFLAGS) $(JANSSON_CFLAGS)
ddb_gui_cocoaui_GTK3_la_OBJCFLAGS =$(OBJCFLAGS) -fPIC $(OBJC_RUNTIME_FLAGS) -DCR_GTK=3 -DCOCOAUI_PLUGIN_LOAD=ddb_gui_cocoaui_GTK3_load -include $(cocoaui_path)/deadbeef-Prefix.pch $(APEKITTEN_INCLUDES) $(COCOAUI_INCLUDES) $(COCOAUI_GTK3_CFLAGS) $(JANSSON_CFLAGS)

ddb_gui_cocoaui_GTK4_la_SOURCES = $(cocoaui_sources)
ddb_gui_cocoaui_GTK4_la_LDFLAGS =-module -avoid-version -L/usr/local/lib -Wl,-rpath,/usr/local/lib
ddb_gui_cocoaui_GTK4_la_LIBADD =libapekitten-gtk4.la ../../external/libmp4p.la $(LDADD) $(COCOAUI_GTK4_LIBS) $(JANSSON_LIBS) -ldispatch -lBlocksRuntime -lcurl -lz -lpthread -lm
ddb_gui_cocoaui_GTK4_la_CFLAGS =$(CFLAGS) -fPIC -fblocks -DCR_GTK=4 $(APEKITTEN_INCLUDES) $(COCOAUI_INCLUDES) $(COCOAUI_GTK4_CFLAGS) $(JANSSON_CFLAGS)
ddb_gui_cocoaui_GTK4_la_OBJCFLAGS =$(OBJCFLAGS) -fPIC $(OBJC_RUNTIME_FLAGS) -DCR_GTK=4 -DCOCOAUI_PLUGIN_LOAD=ddb_gui_cocoaui_GTK4_load -include $(cocoaui_path)/deadbeef-Prefix.pch $(APEKITTEN_INCLUDES) $(COCOAUI_INCLUDES) $(COCOAUI_GTK4_CFLAGS) $(JANSSON_CFLAGS)

# Images: the PDFs of images/ (templates for the macOS asset catalog) converted to PNGs at twice their size in
# points, which is what ApeKitten's +[NSImage imageNamed:] looks for ("name@2x.png"). They are installed with the
# other pixmaps; the plugin adds that directory to the resource search path.
# The folder is "images" in git: macOS does not care about the case, Linux does.

cocoaui_png_images = \
	btnBrowseTemplate@2x.png \
	btnduplicateTemplate@2x.png \
	btnKeyboardTemplate@2x.png \
	btnnextTemplate@2x.png \
	btnpauseTemplate@2x.png \
	btnplayTemplate@2x.png \
	btnprevTemplate@2x.png \
	btnstopTemplate@2x.png \
	bufferingTemplate@2x.png \
	iconAppearanceTemplate@2x.png \
	iconDSPTemplate@2x.png \
	iconGUISettingsTemplate@2x.png \
	iconLibraryTemplate@2x.png \
	iconNetworkTemplate@2x.png \
	iconPlaybackTemplate@2x.png \
	iconPluginsTemplate@2x.png \
	iconSoundTemplate@2x.png

# The texts of the Help menu, which the app bundle holds on macOS: found through NSBundle resources, so the plugin
# adds this directory to the resource search path too
cocoauiresdir = $(pkgdatadir)/cocoaui
cocoauires_DATA = \
	$(cocoaui_path)/help-cocoa.txt \
	$(top_srcdir)/osx/Credits.rtf \
	$(top_srcdir)/ChangeLog \
	$(top_srcdir)/COPYING.GPLv2 \
	$(top_srcdir)/COPYING.LGPLv2.1

# Built-in UI layouts: Resources/UILayouts in the macOS app bundle, found through NSBundle resources, so they go next
# to the Help texts in $(pkgdatadir)/cocoaui/UILayouts. gtkui's layouts are in $(libdir)/deadbeef/ui_layouts, no clash.
# A loop, because automake's _DATA cannot take file names with spaces.
cocoauilayoutsdir = $(cocoauiresdir)/UILayouts

install-data-local:
	$(MKDIR_P) "$(DESTDIR)$(cocoauilayoutsdir)" || exit 1; \
	for f in $(cocoaui_path)/DesignMode/UILayouts/*.ddblayout; do \
	  test -f "$$f" || continue; \
	  echo " $(INSTALL_DATA) '$$f' '$(DESTDIR)$(cocoauilayoutsdir)'"; \
	  $(INSTALL_DATA) "$$f" "$(DESTDIR)$(cocoauilayoutsdir)" || exit 1; \
	done

uninstall-local:
	for f in $(cocoaui_path)/DesignMode/UILayouts/*.ddblayout; do \
	  test -f "$$f" || continue; \
	  echo " rm -f '$(DESTDIR)$(cocoauilayoutsdir)/$${f##*/}'"; \
	  rm -f "$(DESTDIR)$(cocoauilayoutsdir)/$${f##*/}" || exit 1; \
	done

# The PDFs are installed next to the PNGs: +[NSImage imageNamed:] looks for "name.pdf" first and draws it from its
# vectors at run time (ApeKitten/PDF); the PNGs above stay as the fallback until the conversion is removed.
cocoauipdfimagesdir = $(pkgdatadir)/pixmaps
cocoauipdfimages_DATA = $(cocoaui_pdf_images)

if HAVE_PDFTOCAIRO
%@2x.png: $(cocoaui_path)/images/%.pdf
	$(AM_V_GEN)$(PDFTOCAIRO) -png -singlefile -transp -r 144 $< $*@2x

cocoauiimagesdir = $(pkgdatadir)/pixmaps
cocoauiimages_DATA = $(cocoaui_png_images)
CLEANFILES = $(cocoaui_png_images)
endif

endif
