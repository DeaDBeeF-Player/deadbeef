//
//  VfsCurlTests.m
//  Tests
//
//  Created by Oleksiy Yakovenko on 11/10/19.
//  Copyright © 2019 Oleksiy Yakovenko. All rights reserved.
//

#include "../plugins/vfs_curl/vfs_curl.h"
#include "../shared/curloptions.h"
#include "messagepump.h"
#include "plmeta.h"
#include <gtest/gtest.h>
#include <sys/time.h>
#include <thread>
#include <unistd.h>

extern "C" DB_functions_t *deadbeef;
extern "C" DB_plugin_t *vfs_curl_load (DB_functions_t *api);

class VfsCurlTests: public ::testing::Test {
protected:
    void SetUp() override {
        messagepump_init();
        vfs_curl_load (deadbeef);

        _file = (HTTP_FILE *)calloc (1, sizeof (HTTP_FILE));
        _file->track = (DB_playItem_t *)pl_item_alloc ();
    }
    void TearDown() override {
        vfs_curl_free_file(_file);
        // drain
        uint32_t msg;
        uintptr_t ctx;
        uint32_t p1;
        uint32_t p2;
        while (messagepump_pop(&msg, &ctx, &p1, &p2) != -1) {
            if (msg >= DB_EV_FIRST && ctx) {
                messagepump_event_free ((ddb_event_t *)ctx);
            }
        }
        messagepump_free();
    }
    HTTP_FILE *_file;
};

#pragma mark - In-stream headers

TEST_F(VfsCurlTests, test_HandleIcyHeaders_IcyHeaderData_ConsumedUnterminated) {
    const char *data = "ICY 200 OK";
    size_t consumed = vfs_curl_handle_icy_headers (strlen(data), _file, data);
    EXPECT_EQ (consumed, strlen (data));
    EXPECT_EQ (_file->icyheader, 1);
    EXPECT_EQ (_file->gotheader, 0);
}

TEST_F(VfsCurlTests, test_HandleIcyHeaders_IcyHeaderData_IcyHeaderFieldTrueTerminated) {
    const char *data = "ICY 200 OK\r\n\r\n";
    size_t consumed = vfs_curl_handle_icy_headers (strlen(data), _file, data);
    EXPECT_EQ (consumed, strlen (data));
    EXPECT_EQ (_file->icyheader, 1);
    EXPECT_EQ (_file->gotheader, 1);
}

TEST_F(VfsCurlTests, test_HandleIcyHeaders_NonIcyHeaderData_NotConsumed) {
    const char *data = "Garbage";
    size_t consumed = vfs_curl_handle_icy_headers (strlen(data), _file, data);
    EXPECT_EQ (consumed, 0);
    EXPECT_EQ (_file->icyheader, 0);
    EXPECT_EQ (_file->gotheader, 1);
}

TEST_F(VfsCurlTests, test_HandleIcyHeaders_IcyHeaderDataFollowedByOtherData_OnlyHeaderIsConsumed) {
    const char *data = "ICY 200 OK\r\n\r\nData";
    size_t consumed = vfs_curl_handle_icy_headers (strlen(data), _file, data);
    EXPECT_EQ (consumed, strlen(data)-4);
    EXPECT_EQ (_file->icyheader, 1);
    EXPECT_EQ (_file->gotheader, 1);
}

TEST_F(VfsCurlTests, test_HandleIcyHeaders_IcyHeaderTitleMeta_GotTitleMeta) {
    const char *data = "ICY 200 OK\r\nicy-name:Title\r\n\r\n";
    size_t consumed = vfs_curl_handle_icy_headers (strlen(data), _file, data);
    EXPECT_EQ (consumed, strlen (data));
    EXPECT_EQ (_file->icyheader, 1);
    EXPECT_EQ (_file->gotheader, 1);

    const char *title = pl_find_meta((playItem_t *)_file->track, "title");
    EXPECT_EQ (strcmp (title, "Title"), 0);
}

TEST_F(VfsCurlTests, test_HandleIcyHeaders_IcyHeaderAndTitleMetaSeparatePackets_GotTitleMeta) {
    const char *header = "ICY 200 OK\r\n";
    const char *payload = "icy-name:Title\r\n\r\n";
    size_t consumed = vfs_curl_handle_icy_headers (strlen(header), _file, header);
    EXPECT_EQ (consumed, strlen (header));
    consumed = vfs_curl_handle_icy_headers (strlen(payload), _file, payload);
    EXPECT_EQ (consumed, strlen (payload));
    EXPECT_EQ (_file->icyheader, 1);
    EXPECT_EQ (_file->gotheader, 1);

    const char *title = pl_find_meta((playItem_t *)_file->track, "title");
    EXPECT_NE (title, nullptr);
    EXPECT_EQ (strcmp (title, "Title"), 0);
}

#pragma mark - Timeout

TEST_F(VfsCurlTests, test_Read_ConnectionTimesOut_OldDataIsNotJoinedToTheNewStream) {
    DB_vfs_t *vfs = (DB_vfs_t *)vfs_curl_load (deadbeef);
    _file->vfs = vfs;
    _file->mutex = deadbeef->mutex_create ();
    _file->tid = 1; // no thread is started, the test sends the data
    _file->status = STATUS_READING;
    memcpy (_file->buffer, "OLD", 3);
    _file->remaining = 3;
    // nothing has come for a while
    gettimeofday (&_file->last_read_time, NULL);
    _file->last_read_time.tv_sec -= TIMEOUT + 2;

    bool restarted = false;
    std::thread connection ([&] () {
        for (int i = 0; i < 5000 && !restarted; i++) {
            deadbeef->mutex_lock (_file->mutex);
            if (_file->status == STATUS_SEEK) {
                restarted = true;
                memcpy (_file->buffer, "NEWSTREAM", 9);
                _file->pos = 0;
                _file->remaining = 9;
                _file->status = STATUS_READING;
            }
            deadbeef->mutex_unlock (_file->mutex);
            usleep (1000);
        }
        if (!restarted) {
            _file->status = STATUS_FINISHED;
        }
    });
    char data[9] = "";
    size_t size = vfs->read (data, 1, 8, (DB_FILE *)_file);
    connection.join ();

    EXPECT_TRUE (restarted);
    EXPECT_EQ (size, 8);
    EXPECT_STREQ (data, "NEWSTREA");
}

#pragma mark - Options of libcurl

TEST(CurlOptionsTests, test_proxyType_allSettings_haveTheirOwnType) {
    EXPECT_EQ (ddb_curl_proxy_type ("HTTP"), CURLPROXY_HTTP);
    EXPECT_EQ (ddb_curl_proxy_type ("HTTP_1_0"), CURLPROXY_HTTP_1_0);
    EXPECT_EQ (ddb_curl_proxy_type ("SOCKS4"), CURLPROXY_SOCKS4);
    EXPECT_EQ (ddb_curl_proxy_type ("SOCKS4A"), CURLPROXY_SOCKS4A);
    EXPECT_EQ (ddb_curl_proxy_type ("SOCKS5"), CURLPROXY_SOCKS5);
    EXPECT_EQ (ddb_curl_proxy_type ("SOCKS5_HOSTNAME"), CURLPROXY_SOCKS5_HOSTNAME);
    EXPECT_EQ (ddb_curl_proxy_type ("other"), CURLPROXY_HTTP);
}

TEST(CurlOptionsTests, test_findCaFile_builtinFileIsMissing_firstExistingFile) {
    const char *const files[] = { "/nonexistent/a", "/dev/null", "/dev/zero", nullptr };
    EXPECT_STREQ (ddb_curl_find_ca_file ("/nonexistent/builtin", files), "/dev/null");
}

TEST(CurlOptionsTests, test_findCaFile_builtinFileExists_isNotChanged) {
    const char *const files[] = { "/dev/null", nullptr };
    EXPECT_EQ (ddb_curl_find_ca_file ("/dev/zero", files), nullptr);
}

TEST(CurlOptionsTests, test_findCaFile_noBuiltinFile_isNotChanged) {
    const char *const files[] = { "/dev/null", nullptr };
    EXPECT_EQ (ddb_curl_find_ca_file (nullptr, files), nullptr);
}

TEST(CurlOptionsTests, test_findCaFile_noFileExists_isNotChanged) {
    const char *const files[] = { "/nonexistent/a", nullptr };
    EXPECT_EQ (ddb_curl_find_ca_file ("/nonexistent/builtin", files), nullptr);
}
