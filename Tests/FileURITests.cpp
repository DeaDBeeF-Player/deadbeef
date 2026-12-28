/*
    DeaDBeeF -- the music player
    Copyright (C) 2009-2025 Oleksiy Yakovenko and other contributors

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

#include <gtest/gtest.h>
#include <string>
#include <vector>
#include "../shared/fileuri.h"

TEST(FileURITests, test_path_plainAbsolutePath_unchanged) {
    EXPECT_STREQ("/music/a b/c.flac", ddb_file_uri_path("/music/a b/c.flac"));
}

TEST(FileURITests, test_path_fileUri_prefixStripped) {
    EXPECT_STREQ("/music/c.flac", ddb_file_uri_path("file:///music/c.flac"));
}

TEST(FileURITests, test_path_specialCharacters_keptLiterally) {
    EXPECT_STREQ("/m/a#b?c%41 d.flac", ddb_file_uri_path("file:///m/a#b?c%41 d.flac"));
    EXPECT_STREQ("/m/a#b?c%41 d.flac", ddb_file_uri_path("/m/a#b?c%41 d.flac"));
}

TEST(FileURITests, test_path_nonAscii_keptLiterally) {
    EXPECT_STREQ("/m/\xd0\x9c\xd1\x83\xd0\xb7\xd1\x8b\xd0\xba\xd0\xb0/\xe6\x97\xa5\xe6\x9c\xac.flac",
        ddb_file_uri_path("file:///m/\xd0\x9c\xd1\x83\xd0\xb7\xd1\x8b\xd0\xba\xd0\xb0/\xe6\x97\xa5\xe6\x9c\xac.flac"));
}

TEST(FileURITests, test_path_windowsDrive_plainAndFileUri) {
    EXPECT_STREQ("C:\\Music\\a.flac", ddb_file_uri_path("C:\\Music\\a.flac"));
    EXPECT_STREQ("C:/Music/a.flac", ddb_file_uri_path("C:/Music/a.flac"));
    EXPECT_STREQ("C:/Music/a#1.flac", ddb_file_uri_path("file:///C:/Music/a#1.flac"));
}

TEST(FileURITests, test_path_windowsNetworkPath_plainAndFileUri) {
    EXPECT_STREQ("\\\\server\\share\\Music\\a#1.flac", ddb_file_uri_path("\\\\server\\share\\Music\\a#1.flac"));
    EXPECT_STREQ("\\\\server\\share\\a.flac", ddb_file_uri_path("file://\\\\server\\share\\a.flac"));
    EXPECT_STREQ("\\\\server/share/Music/a.flac", ddb_file_uri_path("\\\\server/share/Music/a.flac"));
    EXPECT_STREQ("//server/share/a.flac", ddb_file_uri_path("//server/share/a.flac"));
}

// Not a file: a server, a share, or a device
TEST(FileURITests, test_path_incompleteWindowsNetworkPath_null) {
    EXPECT_EQ(nullptr, ddb_file_uri_path("\\a.flac"));
    EXPECT_EQ(nullptr, ddb_file_uri_path("\\\\"));
    EXPECT_EQ(nullptr, ddb_file_uri_path("\\\\server"));
    EXPECT_EQ(nullptr, ddb_file_uri_path("\\\\server\\share"));
    EXPECT_EQ(nullptr, ddb_file_uri_path("\\\\server\\share\\"));
    EXPECT_EQ(nullptr, ddb_file_uri_path("\\\\server\\\\a.flac"));
    EXPECT_EQ(nullptr, ddb_file_uri_path("\\\\\\share\\a.flac"));
    EXPECT_EQ(nullptr, ddb_file_uri_path("\\\\.\\PhysicalDrive0\\a"));
    EXPECT_EQ(nullptr, ddb_file_uri_path("\\\\?\\C:\\a.flac"));
}

TEST(FileURITests, test_path_notLocalFile_null) {
    EXPECT_EQ(nullptr, ddb_file_uri_path(nullptr));
    EXPECT_EQ(nullptr, ddb_file_uri_path(""));
    EXPECT_EQ(nullptr, ddb_file_uri_path("http://example.com/a.mp3"));
    EXPECT_EQ(nullptr, ddb_file_uri_path("relative/a.mp3"));
    EXPECT_EQ(nullptr, ddb_file_uri_path("file://"));
}

namespace {
struct Mock {
    std::vector<std::string> calls; // "trash:<path>", "unlink:<path>", "exists:<path>"
    bool trashResult = true;
    int unlinkResult = 0;
    bool existsAfterUnlink = false;
};

ddb_file_ops_t
makeOps (Mock *m) {
    ddb_file_ops_t ops;
    ops.ctx = m;
    ops.move_to_trash = [](void *c, const char *p) {
        ((Mock *)c)->calls.push_back(std::string("trash:") + p);
        return ((Mock *)c)->trashResult ? 1 : 0;
    };
    ops.unlink_file = [](void *c, const char *p) {
        ((Mock *)c)->calls.push_back(std::string("unlink:") + p);
        return ((Mock *)c)->unlinkResult;
    };
    ops.file_exists = [](void *c, const char *p) {
        ((Mock *)c)->calls.push_back(std::string("exists:") + p);
        return ((Mock *)c)->existsAfterUnlink ? 1 : 0;
    };
    return ops;
}
}

TEST(FileURITests, test_delete_trash_successful_trashesRealPathAndReportsGone) {
    Mock m;
    ddb_file_ops_t ops = makeOps(&m);
    EXPECT_EQ(1, ddb_delete_file_uri("file:///m/a#b?c%41 d.flac", 1, &ops));
    ASSERT_EQ(1u, m.calls.size());
    EXPECT_EQ("trash:/m/a#b?c%41 d.flac", m.calls[0]);
}

TEST(FileURITests, test_delete_trash_failed_reportsNotDeleted) {
    Mock m;
    m.trashResult = false;
    ddb_file_ops_t ops = makeOps(&m);
    EXPECT_EQ(0, ddb_delete_file_uri("/m/a.flac", 1, &ops));
    ASSERT_EQ(1u, m.calls.size());
    EXPECT_EQ("trash:/m/a.flac", m.calls[0]);
}

TEST(FileURITests, test_delete_permanent_fileUri_unlinksRealPath) {
    Mock m;
    ddb_file_ops_t ops = makeOps(&m);
    EXPECT_EQ(1, ddb_delete_file_uri("file:///m/\xd0\x9c #1?.flac", 0, &ops));
    ASSERT_EQ(1u, m.calls.size());
    EXPECT_EQ("unlink:/m/\xd0\x9c #1?.flac", m.calls[0]);
}

// Network drives have no Recycle Bin. A file which can't be moved there must not be deleted for good.
TEST(FileURITests, test_delete_windowsNetworkPath_trashFails_isNotUnlinked) {
    Mock m;
    m.trashResult = false;
    ddb_file_ops_t ops = makeOps(&m);
    EXPECT_EQ(0, ddb_delete_file_uri("\\\\server\\share\\a.flac", 1, &ops));
    EXPECT_EQ(std::vector<std::string>{ "trash:\\\\server\\share\\a.flac" }, m.calls);
}

// After that the folder can be empty, which looks like a drive which can't be reached
TEST(FileURITests, test_delete_permanent_successful_isNotCheckedAgain) {
    Mock m;
    m.existsAfterUnlink = true;
    ddb_file_ops_t ops = makeOps(&m);
    EXPECT_EQ(1, ddb_delete_file_uri("/m/a.flac", 0, &ops));
}

TEST(FileURITests, test_delete_permanent_failed_dependsOnWhetherFileExists) {
    Mock m;
    m.unlinkResult = -1;
    ddb_file_ops_t ops = makeOps(&m);
    EXPECT_EQ(1, ddb_delete_file_uri("/m/a.flac", 0, &ops));
    m.existsAfterUnlink = true;
    EXPECT_EQ(0, ddb_delete_file_uri("/m/a.flac", 0, &ops));
    EXPECT_EQ((std::vector<std::string>{ "unlink:/m/a.flac", "exists:/m/a.flac", "unlink:/m/a.flac", "exists:/m/a.flac" }), m.calls);
}

TEST(FileURITests, test_delete_notLocalFile_nothingCalledNotDeleted) {
    Mock m;
    ddb_file_ops_t ops = makeOps(&m);
    EXPECT_EQ(0, ddb_delete_file_uri("http://example.com/a.mp3", 1, &ops));
    EXPECT_EQ(0, ddb_delete_file_uri("http://example.com/a.mp3", 0, &ops));
    EXPECT_EQ(0, ddb_delete_file_uri(nullptr, 1, &ops));
    EXPECT_TRUE(m.calls.empty());
}
