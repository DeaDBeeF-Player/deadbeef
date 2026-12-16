if HAVE_COCOAUI

# Linux build of the CocoaUI plugin on top of the ApeKitten AppKit/Foundation implementation (external/ApeKitten).

apekitten_path = $(top_srcdir)/external/ApeKitten
cocoaui_path = $(top_srcdir)/plugins/cocoaui

EXTRA_DIST = \
	deadbeef-Prefix.pch \
	deadbeef-Info.plist \
	help-cocoa.txt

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

# ApeKitten: Objective-C runtime, Foundation and AppKit on top of GTK4, as a convenience library

noinst_LTLIBRARIES = libapekitten.la

libapekitten_la_SOURCES = \
	../../external/ApeKitten/runtime/objc_runtime.c \
	../../external/ApeKitten/runtime/objc_msgSend_aarch64.S \
	../../external/ApeKitten/runtime/dispatch_glib_bridge.c \
	../../external/ApeKitten/ApeKitten/Foundation/Foundation.m \
	../../external/ApeKitten/ApeKitten/Foundation/NSCollections.m \
	../../external/ApeKitten/ApeKitten/Foundation/NSServices.m \
	../../external/ApeKitten/ApeKitten/Foundation/NSKeyedArchiver.m \
	../../external/ApeKitten/ApeKitten/Foundation/NSFoundationNet.m \
	../../external/ApeKitten/ApeKitten/Foundation/NSExtra.m \
	../../external/ApeKitten/ApeKitten/Foundation/NSKeyValueObserving.m \
	../../external/ApeKitten/ApeKitten/CoreGraphics/CoreGraphics.m \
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

libapekitten_la_CFLAGS = $(CFLAGS) -fPIC $(APEKITTEN_INCLUDES) $(COCOAUI_CFLAGS)
libapekitten_la_OBJCFLAGS = $(OBJCFLAGS) -fPIC $(OBJC_RUNTIME_FLAGS) $(APEKITTEN_INCLUDES) $(COCOAUI_CFLAGS)
libapekitten_la_CCASFLAGS = $(CCASFLAGS) -fPIC

# The plugin

# GUI plugins are discovered by the core by the "ddb_gui_<Name>" file name, with "ddb_gui_<Name>_load" entry point.
pkglib_LTLIBRARIES = ddb_gui_CocoaUI.la

ddb_gui_CocoaUI_la_SOURCES = \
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

ddb_gui_CocoaUI_la_LDFLAGS =-module -avoid-version -L/usr/local/lib -Wl,-rpath,/usr/local/lib
ddb_gui_CocoaUI_la_LIBADD =libapekitten.la ../../external/libmp4p.la $(LDADD) $(COCOAUI_LIBS) $(JANSSON_LIBS) -ldispatch -lBlocksRuntime -lcurl -lpthread -lm
ddb_gui_CocoaUI_la_CFLAGS =$(CFLAGS) -fPIC -fblocks $(APEKITTEN_INCLUDES) $(COCOAUI_INCLUDES) $(COCOAUI_CFLAGS) $(JANSSON_CFLAGS)
ddb_gui_CocoaUI_la_OBJCFLAGS =$(OBJCFLAGS) -fPIC $(OBJC_RUNTIME_FLAGS) -include $(cocoaui_path)/deadbeef-Prefix.pch $(APEKITTEN_INCLUDES) $(COCOAUI_INCLUDES) $(COCOAUI_CFLAGS) $(JANSSON_CFLAGS)

# Images: the PDFs of images/ (templates for the macOS asset catalog) converted to PNGs at twice their size in
# points, which is what ApeKitten's +[NSImage imageNamed:] looks for ("name@2x.png"). They are installed with the
# other pixmaps; the plugin adds that directory to the resource search path.
# The folder is "images" in git: macOS does not care about the case, Linux does.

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

EXTRA_DIST += $(cocoaui_pdf_images)

# The texts of the Help menu, which the app bundle holds on macOS: found through NSBundle resources, so the plugin
# adds this directory to the resource search path too
cocoauiresdir = $(pkgdatadir)/cocoaui
cocoauires_DATA = \
	$(cocoaui_path)/help-cocoa.txt \
	$(top_srcdir)/osx/Credits.rtf \
	$(top_srcdir)/ChangeLog \
	$(top_srcdir)/COPYING.GPLv2 \
	$(top_srcdir)/COPYING.LGPLv2.1

if HAVE_PDFTOCAIRO
%@2x.png: $(cocoaui_path)/images/%.pdf
	$(AM_V_GEN)$(PDFTOCAIRO) -png -singlefile -transp -r 144 $< $*@2x

cocoauiimagesdir = $(pkgdatadir)/pixmaps
cocoauiimages_DATA = $(cocoaui_png_images)
CLEANFILES = $(cocoaui_png_images)
endif

endif
