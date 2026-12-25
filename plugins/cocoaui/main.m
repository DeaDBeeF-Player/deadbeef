/*
    DeaDBeeF -- the music player
    Copyright (C) 2009-2014 Oleksiy Yakovenko and other contributors

    This software is provided 'as-is', without any express or implied
    warranty.  In no event will the authors be held liable for any damages
    arising from the use of this software.

    Permission is granted to anyone to use this software for any purpose,
    including commercial applications, and to alter it and redistribute it
    freely, subject to the following restrictions:

    1. The origin of this software must not be misrepresented; you must not
     claim that you wrote the original software. If you use this software
     in a product, an acknowledgment in the product documentation would be
     appreciated but is not required.

    2. Altered source versions must be plainly marked as such, and must not be
     misrepresented as being the original software.

    3. This notice may not be removed or altered from any source distribution.
*/

#import <Cocoa/Cocoa.h>
#import "AppDelegate.h"
#import "DdbCocoaUI.h"
#include <deadbeef/deadbeef.h>
#import "DdbUndoBuffer.h"
#import "Localization.h"
#import "NSUndoManager+DdbUndoBuffer.h"
#import "Undo/UndoIntegration.h"
#include "scriptable_dsp.h"

#ifndef __APPLE__
// When built as a loadable plugin (Linux, Windows), the plugin owns the core API pointer.
// On macOS it's defined by the application.
DB_functions_t *deadbeef;
#else
extern DB_functions_t *deadbeef;
#endif

int cocoaui_start(void) {
    @autoreleasepool {
#ifndef __APPLE__
        // There is no app bundle: the images (the PDFs of Images/, rendered at run time) are installed with the pixmaps,
        // the texts of the Help menu in the "cocoaui" directory next to them
        const char *pixmapDir = deadbeef->get_system_dir (DDB_SYS_DIR_PIXMAP);
        if (pixmapDir != NULL) {
            [NSBundle addResourceDirectory:@(pixmapDir)];
            [NSBundle addResourceDirectory:[@(pixmapDir) stringByAppendingPathComponent:@"../cocoaui"]];
        }
#if ENABLE_NLS
        // ApeKitten's own texts are in the language which the core has loaded, English if there is none
        const char *language = tinytext_language ();
        [NSBundle crUseLanguage:language != NULL ? @(language) : nil];
#endif
#else
        // The core opens the files of the command line. AppKit would open them once more; those from Finder and the Dock
        // come as events, and still arrive in application:openFiles:
        [NSUserDefaults.standardUserDefaults registerDefaults:@{ @"NSTreatUnknownArgumentsAsOpen" : @"NO" }];
#endif
        UndoIntegrationInit();
        // The DSP scriptable code in this plugin is its own copy of shared/scriptable (not the core's), and it
        // needs the API pointer (editing a DSP node's properties crashed without it), same as gtkui does
        scriptableDspInit (deadbeef);
        NSApplication *app = [NSApplication sharedApplication];
        AppDelegate *delegate = [AppDelegate new];
        app.delegate = delegate;
        [app run];
        (void)delegate;
    }
    return 0;
}

// The preferences used to save the default device as "System Default", which the output plugins don't know. Called before
// the playback of the last session is resumed.
static int
cocoaui_connect (void) {
    DB_output_t **outputs = deadbeef->plug_get_output_list ();
    for (int i = 0; outputs[i] != NULL; i++) {
        char key[200];
        char device[200];
        snprintf (key, sizeof (key), "%s_soundcard", outputs[i]->plugin.id);
        deadbeef->conf_get_str (key, "", device, sizeof (device));
        if (!strcmp (device, "System Default")) {
            deadbeef->conf_set_str (key, "default");
        }
    }
    return 0;
}

int cocoaui_stop(void) {
#ifndef __APPLE__
    // The run loop has already returned when the quit came from the UI: nothing would run the block below
    if (!NSApp.isRunning) {
        return 0;
    }
#endif
#ifdef _WIN32
    // Not waited for: at a logoff the run loop may end by itself at this moment, and then the block never runs
    dispatch_async(dispatch_get_main_queue(), ^{
        [NSApp replyToApplicationShouldTerminate:YES];
    });
#else
    dispatch_sync(dispatch_get_main_queue(), ^{
        [NSApp replyToApplicationShouldTerminate:YES];
    });
#endif
    return 0;
}

int cocoaui_message (uint32_t _id, uintptr_t ctx, uint32_t p1, uint32_t p2) {
    // The core's thread has no autorelease pool: the user interface would stay referenced by it until the thread ends, and
    // on Windows for ever
    @autoreleasepool {
        AppDelegate *appDelegate = NSApp.delegate;
        return [appDelegate ddb_message:_id ctx:ctx p1:p1 p2:p2];
    }
}

static id<DdbCocoaUIProtocol>
cocoaui_get_api (void) {
    return DdbCocoaUI.sharedInstance;
}

#ifdef CR_GTK
// The Linux build has one plugin per GTK version (see plugins/cocoaui/meson.build), with different ids and names,
// like gtkui does: "cocoaui_gtk3" / "Cocoa UI (GTK3)". macOS and Windows have no CR_GTK: "cocoaui" / "Cocoa UI".
#    define COCOAUI_STRINGIFY_(x) #x
#    define COCOAUI_STRINGIFY(x) COCOAUI_STRINGIFY_ (x)
#    define COCOAUI_PLUGIN_ID "cocoaui_gtk" COCOAUI_STRINGIFY (CR_GTK)
#    define COCOAUI_PLUGIN_NAME "Cocoa UI (GTK" COCOAUI_STRINGIFY (CR_GTK) ")"
#else
#    define COCOAUI_PLUGIN_ID "cocoaui"
#    define COCOAUI_PLUGIN_NAME "Cocoa UI"
#endif

#ifndef DISABLE_METAL
static const char settings_dlg[] = "property \"Use Metal for visualizations\" checkbox cocoaui.use_metal 1;\n";
#endif

ddb_cocoaui_api_t plugin = {
    .gui.plugin.type = DB_PLUGIN_GUI,
    .gui.plugin.api_vmajor = DB_API_VERSION_MAJOR,
    .gui.plugin.api_vminor = DB_API_VERSION_MINOR,
    .gui.plugin.version_major = 1,
    .gui.plugin.version_minor = 0,
    .gui.plugin.id = COCOAUI_PLUGIN_ID,
    .gui.plugin.name = COCOAUI_PLUGIN_NAME,
    .gui.plugin.start = cocoaui_start,
    .gui.plugin.stop = cocoaui_stop,
    .gui.plugin.connect = cocoaui_connect,
    .gui.plugin.message = cocoaui_message,
#ifndef DISABLE_METAL
    .gui.plugin.configdialog = settings_dlg,
#endif
    // NSApplicationMain doesn't return, so it doesn't seem it's possible to cleanup
    .get_api = cocoaui_get_api,
};

DB_plugin_t *cocoaui_load (DB_functions_t *_deadbeef) {
    deadbeef = _deadbeef;
    return (DB_plugin_t *)&plugin;
}

#ifndef __APPLE__
// The core finds GUI plugins by the "ddb_gui_<Name>.so" (.dll) file name, and calls "ddb_gui_<Name>_load". The build
// passes the name of the module, e.g. -DCOCOAUI_PLUGIN_LOAD=ddb_gui_cocoaui_GTK3_load for ddb_gui_cocoaui_GTK3.so.
#ifndef COCOAUI_PLUGIN_LOAD
#define COCOAUI_PLUGIN_LOAD ddb_gui_CocoaUI_load
#endif
// The plugin is built with -fvisibility=hidden (meson.build), the load function is the only symbol the core needs (on
// Windows the .def file exports it).
__attribute__((visibility("default"))) DB_plugin_t *COCOAUI_PLUGIN_LOAD (DB_functions_t *_deadbeef) {
    return cocoaui_load (_deadbeef);
}
#endif
