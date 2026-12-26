/*
    DeaDBeeF -- the music player
    Copyright (C) 2009-2026 Oleksiy Yakovenko and other contributors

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

#import <XCTest/XCTest.h>
#include <deadbeef/deadbeef.h>
#include <dlfcn.h>

extern DB_functions_t *deadbeef;

/// Writes tags with the FLAC plugin, which is built next to the bundle of the tests
@interface FlacTagWritingTests : XCTestCase
@end

@implementation FlacTagWritingTests

- (void)test_writeMetadata_fileDoesNotExist_returnsError {
    NSString *products = [NSBundle bundleForClass:self.class].bundlePath.stringByDeletingLastPathComponent;
    void *handle = dlopen ([products stringByAppendingPathComponent:@"flac.dylib"].fileSystemRepresentation, RTLD_LAZY | RTLD_LOCAL);
    XCTAssertTrue (handle != NULL, @"%s", dlerror ());
    if (handle == NULL) {
        return;
    }
    DB_plugin_t *(*load) (DB_functions_t *) = (DB_plugin_t * (*)(DB_functions_t *))dlsym (handle, "flac_load");
    XCTAssertTrue (load != NULL);
    if (load == NULL) {
        return;
    }
    DB_decoder_t *flac = (DB_decoder_t *)load (deadbeef);

    NSString *path = [NSTemporaryDirectory () stringByAppendingPathComponent:[NSUUID.UUID.UUIDString stringByAppendingString:@".flac"]];
    DB_playItem_t *track = deadbeef->pl_item_alloc_init (path.fileSystemRepresentation, "stdflac");
    deadbeef->pl_add_meta (track, "title", "Title");

    XCTAssertEqual (flac->write_metadata (track), -1);

    deadbeef->pl_item_unref (track);
}

@end
