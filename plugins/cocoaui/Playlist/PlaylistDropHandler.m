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

#import "DdbPlayItemPasteboardSerializer.h"
#import "DdbShared.h"
#import "Localization.h"
#import "PlaylistDropHandler.h"
#import "PlaylistLocalDragDropHolder.h"
#import "UndoIntegration.h"

extern DB_functions_t *deadbeef;

@implementation PlaylistDropHandler

+ (PlaylistDropHandler *)sharedInstance {
    static PlaylistDropHandler *instance;
    static dispatch_once_t onceToken;
    dispatch_once(&onceToken, ^{
        instance = [PlaylistDropHandler new];
    });
    return instance;
}

- (NSDragOperation)appendOperationForDraggingInfo:(id<NSDraggingInfo>)draggingInfo {
    NSArray<NSPasteboardType> *types = draggingInfo.draggingPasteboard.types;
    NSDragOperation mask = draggingInfo.draggingSourceOperationMask;

    if ([types containsObject:ddbPlaylistItemsUTIType]) {
        // copy by default; holding Command restricts the mask to generic, which means move
        return mask == NSDragOperationGeneric ? NSDragOperationGeneric : NSDragOperationCopy;
    }

    if ([types containsObject:ddbPlaylistDataUTIType] || [types containsObject:NSFilenamesPboardType]) {
        return (mask & NSDragOperationCopy) ? NSDragOperationCopy : NSDragOperationMove;
    }

    return NSDragOperationNone;
}

- (BOOL)appendDraggingInfo:(id<NSDraggingInfo>)draggingInfo toPlaylist:(ddb_playlist_t *)playlist {
    NSPasteboard *pboard = draggingInfo.draggingPasteboard;

    ddb_undo->set_action_name (_("Drag & Drop"));

    // The order of checks matters: internal drags of playlist items contain file URLs as well
    if ([pboard.types containsObject:ddbPlaylistItemsUTIType]) {
        BOOL copy = [self appendOperationForDraggingInfo:draggingInfo] == NSDragOperationCopy;
        NSArray<PlaylistLocalDragDropHolder *> *holders = [pboard readObjectsForClasses:@[PlaylistLocalDragDropHolder.class] options:@{}];
        for (PlaylistLocalDragDropHolder *holder in holders) {
            [self appendItemsFromHolder:holder toPlaylist:playlist copy:copy];
        }
        return holders.count != 0;
    }

    if ([pboard.types containsObject:ddbPlaylistDataUTIType]) {
        NSArray<DdbPlayItemPasteboardSerializer *> *serializers = [pboard readObjectsForClasses:@[DdbPlayItemPasteboardSerializer.class] options:@{}];
        for (DdbPlayItemPasteboardSerializer *serializer in serializers) {
            [self appendItems:serializer.items count:serializer.count toPlaylist:playlist];
        }
        return serializers.count != 0;
    }

    if ([pboard.types containsObject:NSFilenamesPboardType]) {
        NSArray<NSString *> *paths = [pboard propertyListForType:NSFilenamesPboardType];
        [self addPaths:paths toPlaylist:playlist insertionPoint:^ddb_playItem_t *{
            return deadbeef->plt_get_tail_item (playlist, PL_MAIN);
        }];
        return YES;
    }

    return NO;
}

- (void)appendItemsFromHolder:(PlaylistLocalDragDropHolder *)holder toPlaylist:(ddb_playlist_t *)playlist copy:(BOOL)copy {
    int count = (int)holder.itemsIndices.count;
    if (count == 0) {
        return;
    }

    deadbeef->pl_lock ();
    ddb_playlist_t *from = deadbeef->plt_get_for_idx ((int)holder.playlistIdx);
    if (from == NULL) {
        deadbeef->pl_unlock ();
        return;
    }

    uint32_t *indices = calloc (count, sizeof (uint32_t));
    for (int i = 0; i < count; i++) {
        indices[i] = [holder.itemsIndices[i] unsignedIntValue];
    }

    if (copy) {
        deadbeef->plt_copy_items (playlist, PL_MAIN, from, NULL, indices, count);
    }
    else {
        deadbeef->plt_move_items (playlist, PL_MAIN, from, NULL, indices, count);
        deadbeef->plt_save_config (from);
    }
    free (indices);

    deadbeef->plt_save_config (playlist);
    deadbeef->plt_unref (from);
    deadbeef->pl_unlock ();

    deadbeef->sendmessage (DB_EV_PLAYLISTCHANGED, 0, DDB_PLAYLIST_CHANGE_CONTENT, 0);
    deadbeef->pl_save_all ();
}

- (void)appendItems:(ddb_playItem_t **)items count:(NSInteger)count toPlaylist:(ddb_playlist_t *)playlist {
    if (deadbeef->plt_add_files_begin (playlist, -1) < 0) {
        return;
    }

    deadbeef->pl_lock ();

    ddb_playItem_t *after = deadbeef->plt_get_tail_item (playlist, PL_MAIN);

    for (NSInteger i = 0; i < count; i++) {
        ddb_playItem_t *copy = deadbeef->pl_item_alloc ();
        deadbeef->pl_item_copy (copy, items[i]);
        deadbeef->plt_insert_item (playlist, after, copy);
        if (after != NULL) {
            deadbeef->pl_item_unref (after);
        }
        after = copy;
    }

    if (after != NULL) {
        deadbeef->pl_item_unref (after);
    }

    deadbeef->pl_unlock ();

    deadbeef->plt_add_files_end (playlist, -1);
    deadbeef->plt_save_config (playlist);
    deadbeef->sendmessage (DB_EV_PLAYLISTCHANGED, 0, DDB_PLAYLIST_CHANGE_CONTENT, 0);
    deadbeef->pl_save_all ();
}

- (void)addPaths:(NSArray<NSString *> *)paths
      toPlaylist:(ddb_playlist_t *)playlist
  insertionPoint:(ddb_playItem_t *(^)(void))insertionPoint {
    if (deadbeef->plt_add_files_begin (playlist, 0) != 0) {
        ddb_playItem_t *after = insertionPoint ();
        if (after != NULL) {
            deadbeef->pl_item_unref (after);
        }
        return;
    }

    deadbeef->plt_ref (playlist);

    // the files are loaded into a temporary playlist, and then moved to the target one
    ddb_playlist_t *plt = deadbeef->plt_alloc ("drag-drop-playlist");

    dispatch_async(dispatch_get_global_queue(DISPATCH_QUEUE_PRIORITY_DEFAULT, 0), ^{
        ddb_playItem_t *tail = NULL;
        int abort = 0;
        for (NSString *path in paths) {
            const char *fname = path.UTF8String;
            ddb_playItem_t *inserted = deadbeef->plt_insert_dir2 (0, plt, tail, fname, &abort, NULL, NULL);
            if (!inserted && !abort) {
                inserted = deadbeef->plt_insert_file2 (0, plt, tail, fname, &abort, NULL, NULL);
                if (!inserted && !abort) {
                    inserted = deadbeef->plt_load2 (0, plt, tail, fname, &abort, NULL, NULL);
                }
            }

            if (inserted) {
                if (tail) {
                    deadbeef->pl_item_unref (tail);
                }
                tail = inserted;
                deadbeef->pl_item_ref (tail);
            }

            if (abort) {
                break;
            }
        }
        if (tail) {
            deadbeef->pl_item_unref (tail);
        }

        dispatch_async(dispatch_get_main_queue(), ^{
            ddb_playItem_t *after = insertionPoint ();
            if (!abort) {
                ddb_undo->set_action_name (_("Drag & Drop"));
                // TODO: set cursor to the first dropped item
                deadbeef->plt_move_all_items (playlist, plt, after);
            }
            if (after != NULL) {
                deadbeef->pl_item_unref (after);
            }
            deadbeef->plt_add_files_end (playlist, 0);

            if (!abort) {
                deadbeef->plt_save_config (playlist);
                deadbeef->sendmessage (DB_EV_PLAYLISTCHANGED, 0, DDB_PLAYLIST_CHANGE_CONTENT, 0);
            }

            deadbeef->plt_unref (plt);
            deadbeef->plt_unref (playlist);
        });
    });

    deadbeef->pl_save_all ();
}

@end
