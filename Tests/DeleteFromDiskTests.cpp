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

// Mocks only: nothing here touches the file system, the trash included.

#include "conf.h"
#include "logger.h"
#include "playlist.h"
#include "plmeta.h"
#include <gtest/gtest.h>
#include <string>
#include <vector>
#include "../shared/deletefromdisk.h"

namespace {
struct Result {
    bool cancel = false;
    std::vector<std::string> requested; // the files which were to be deleted
    int completed = 0;
    unsigned failedCount = 0;
    std::vector<std::string> failedNames;
};

void
ask (ddbDeleteFromDiskController_t ctl, ddb_action_context_t ctx, unsigned trackcount, ddbDeleteFromDiskControllerWarningCallback_t callback) {
    callback (ctl, ((Result *)ddbDeleteFromDiskControllerGetUserData (ctl))->cancel ? 1 : 0);
}

// Fails for the files with "locked" in their paths
int
deleteFile (ddbDeleteFromDiskController_t ctl, const char *uri) {
    ((Result *)ddbDeleteFromDiskControllerGetUserData (ctl))->requested.push_back (uri);
    return std::string (uri).find ("locked") == std::string::npos ? 1 : 0;
}

void
completed (ddbDeleteFromDiskController_t ctl, int cancelled) {
    Result *result = (Result *)ddbDeleteFromDiskControllerGetUserData (ctl);
    result->completed++;
    result->failedCount = ddbDeleteFromDiskControllerGetFailedFileCount (ctl);
    for (unsigned i = 0; i < ddbDeleteFromDiskControllerGetFailedFileNameCount (ctl); i++) {
        result->failedNames.push_back (ddbDeleteFromDiskControllerGetFailedFileName (ctl, i));
    }
    ddbDeleteFromDiskControllerFree (ctl);
}
}

class DeleteFromDiskTests : public ::testing::Test {
protected:
    void SetUp () override {
        ddb_logger_init ();
        conf_init ();
        conf_enable_saving (0);
    }

    void TearDown () override {
        conf_free ();
        ddb_logger_free ();
    }

    void run (const std::vector<std::string> &uris) {
        std::vector<ddb_playItem_t *> tracks;
        for (const std::string &uri : uris) {
            tracks.push_back ((ddb_playItem_t *)pl_item_alloc_init (uri.c_str (), "stdmpg"));
        }
        ddbUtilTrackList_t list = ddbUtilTrackListInitWithWithTracks (
            ddbUtilTrackListAlloc (),
            NULL,
            DDB_ACTION_CTX_SELECTION,
            tracks.data (),
            (unsigned)tracks.size (),
            NULL,
            -1);
        ddbDeleteFromDiskController_t ctl =
            ddbDeleteFromDiskControllerInitWithTrackList (ddbDeleteFromDiskControllerAlloc (), list);
        ddbDeleteFromDiskControllerSetUserData (ctl, &_result);
        ddbDeleteFromDiskControllerDelegate_t delegate = {};
        delegate.warningMessageForCtx = ask;
        delegate.deleteFile = deleteFile;
        delegate.completed = completed;
        ddbDeleteFromDiskControllerRunWithDelegate (ctl, delegate);
        ddbUtilTrackListFree (list);
        for (ddb_playItem_t *track : tracks) {
            pl_item_unref ((playItem_t *)track);
        }
    }

    Result _result;
};

TEST_F(DeleteFromDiskTests, test_run_allDeleted_noFailedFiles) {
    run ({ "/m/a.mp3", "/m/b.mp3" });
    EXPECT_EQ (1, _result.completed);
    EXPECT_EQ (2u, _result.requested.size ());
    EXPECT_EQ (0u, _result.failedCount);
    EXPECT_TRUE (_result.failedNames.empty ());
}

TEST_F(DeleteFromDiskTests, test_run_someFail_countsAndNamesOnlyThese) {
    run ({ "/m/a.mp3", "/m/locked 1.mp3", "/m/b.mp3", "file:///locked/2.mp3" });
    EXPECT_EQ (1, _result.completed);
    EXPECT_EQ (2u, _result.failedCount);
    EXPECT_EQ ((std::vector<std::string>{ "locked 1.mp3", "2.mp3" }), _result.failedNames);
}

TEST_F(DeleteFromDiskTests, test_run_severalTracksOfOneFile_triesAndCountsItOnce) {
    run ({ "/m/locked.flac", "/m/a.flac", "/m/locked.flac", "/m/a.flac", "/m/locked.flac" });
    EXPECT_EQ ((std::vector<std::string>{ "/m/locked.flac", "/m/a.flac" }), _result.requested);
    EXPECT_EQ (1u, _result.failedCount);
    EXPECT_EQ (1u, _result.failedNames.size ());
}

TEST_F(DeleteFromDiskTests, test_run_manyFail_countsAllAndNamesTheFirst) {
    std::vector<std::string> uris;
    for (int i = 0; i < 20; i++) {
        uris.push_back ("/m/locked" + std::to_string (i) + ".mp3");
    }
    run (uris);
    EXPECT_EQ (20u, _result.failedCount);
    EXPECT_EQ (
        (std::vector<std::string>{ "locked0.mp3", "locked1.mp3", "locked2.mp3", "locked3.mp3", "locked4.mp3" }),
        _result.failedNames);
}

TEST_F(DeleteFromDiskTests, test_run_cancelled_deletesAndReportsNothing) {
    _result.cancel = true;
    run ({ "/m/locked.mp3" });
    EXPECT_EQ (1, _result.completed);
    EXPECT_TRUE (_result.requested.empty ());
    EXPECT_EQ (0u, _result.failedCount);
}
