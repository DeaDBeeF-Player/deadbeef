//
//  ShellexecTests.m
//  Tests
//
//  Created by Oleksiy Yakovenko on 12/27/19.
//  Copyright © 2019 Oleksiy Yakovenko. All rights reserved.
//

#include <deadbeef/deadbeef.h>
#include "playlist.h"
#include "../plugins/shellexec/shellexecutil.h"
#include <gtest/gtest.h>
#include <string>

TEST(ShellexecTests, test_EvalCommand_FilePathNoSpecialChars_OutputsDirectory) {
    char output[_POSIX_ARG_MAX];
    playItem_t *it = pl_item_alloc ();
    pl_add_meta (it, ":URI", "/storage/music/file.mp3");
    int res = shellexec_eval_command ("%D", output, sizeof (output), (DB_playItem_t *)it);
    EXPECT_EQ(res, 0);
    EXPECT_TRUE(!strcmp (output, "'/storage/music'&"));
    pl_item_unref (it);
}

TEST(ShellexecTests, test_EvalCommand_DirectoryWithSpecialChars_OutputsDirectory) {
    char output[_POSIX_ARG_MAX];
    playItem_t *it = pl_item_alloc ();
    pl_add_meta (it, ":URI", "/storage/folder''name/file.mp3");
    int res = shellexec_eval_command ("%D", output, sizeof (output), (DB_playItem_t *)it);
    EXPECT_EQ(res, 0);
    EXPECT_TRUE(!strcmp (output, "'/storage/folder'\"'\"''\"'\"'name'&"));
    pl_item_unref (it);
}


TEST(ShellexecTests, test_EvalCommand_TooLong_IsRefusedWithoutWritingPastTheBuffer) {
    char output[300];
    memset (output, 'x', sizeof (output));
    playItem_t *it = pl_item_alloc ();
    pl_add_meta (it, ":URI", ("/storage/" + std::string (200, 'a') + "/file.mp3").c_str ());
    EXPECT_EQ(shellexec_eval_command ("%D", output, 100, (DB_playItem_t *)it), -1);
    EXPECT_EQ(std::string (output + 100, sizeof (output) - 100), std::string (sizeof (output) - 100, 'x'));
    pl_item_unref (it);
}
