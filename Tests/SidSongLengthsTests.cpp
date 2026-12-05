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

#include <gtest/gtest.h>
#include <stdio.h>
#include <string.h>
#include <string>
#include "../plugins/sid/sldb.h"

static const char *lazy_jones_md5 = "9b3de64be5086e0ff167bd3f6108acef";

static sldb_t *
load_string (const std::string &s) {
    return sldb_load_buffer (s.data (), s.size ());
}

static int
find_hex (const sldb_t *sldb, const char *hex) {
    uint8_t digest[16];
    if (sldb_hex_to_digest (hex, digest) != 0) {
        return -1;
    }
    return sldb_find (sldb, digest);
}

// Make a unique md5-like hex string from a number.
static std::string
hex_for_index (unsigned index) {
    char hex[33];
    snprintf (hex, sizeof (hex), "%08x%08x%08x%08x", index, ~index, index * 2654435761u, 0x5eedu);
    return hex;
}

TEST(SidSongLengthsTests, parseTimestamp_minutesSeconds_returnsMilliseconds) {
    EXPECT_EQ(sldb_parse_timestamp ("1:02", 4), 62000);
}

TEST(SidSongLengthsTests, parseTimestamp_oneDigitFraction_isTenthsOfSecond) {
    EXPECT_EQ(sldb_parse_timestamp ("1:02.5", 6), 62500);
}

TEST(SidSongLengthsTests, parseTimestamp_threeDigitFraction_isMilliseconds) {
    EXPECT_EQ(sldb_parse_timestamp ("1:02.500", 8), 62500);
    EXPECT_EQ(sldb_parse_timestamp ("0:12.802", 8), 12802);
    EXPECT_EQ(sldb_parse_timestamp ("0:00.05", 7), 50);
}

TEST(SidSongLengthsTests, parseTimestamp_longMinutes_returnsMilliseconds) {
    EXPECT_EQ(sldb_parse_timestamp ("123:45", 6), (123 * 60 + 45) * 1000);
}

TEST(SidSongLengthsTests, parseTimestamp_unknownLength_returnsUnknown) {
    EXPECT_EQ(sldb_parse_timestamp ("-:--", 4), SLDB_LENGTH_UNKNOWN);
}

TEST(SidSongLengthsTests, parseTimestamp_attributeSuffix_isIgnored) {
    EXPECT_EQ(sldb_parse_timestamp ("0:06(G)", 7), 6000);
    EXPECT_EQ(sldb_parse_timestamp ("1:02.5(M)", 9), 62500);
}

TEST(SidSongLengthsTests, parseTimestamp_malformed_returnsUnknown) {
    EXPECT_EQ(sldb_parse_timestamp ("abc", 3), SLDB_LENGTH_UNKNOWN);
    EXPECT_EQ(sldb_parse_timestamp ("1:", 2), SLDB_LENGTH_UNKNOWN);
    EXPECT_EQ(sldb_parse_timestamp (":12", 3), SLDB_LENGTH_UNKNOWN);
    EXPECT_EQ(sldb_parse_timestamp ("1:02.", 5), SLDB_LENGTH_UNKNOWN);
    EXPECT_EQ(sldb_parse_timestamp ("1:02.5000", 9), SLDB_LENGTH_UNKNOWN);
    EXPECT_EQ(sldb_parse_timestamp ("1:023", 5), SLDB_LENGTH_UNKNOWN);
    EXPECT_EQ(sldb_parse_timestamp ("1:02x", 5), SLDB_LENGTH_UNKNOWN);
}

TEST(SidSongLengthsTests, load_lazyJones_has21SubsongsWithMilliseconds) {
    std::string db = "[Database]\r\n"
                     "; /MUSICIANS/W/Whittaker_David/Lazy_Jones.sid\r\n";
    db += lazy_jones_md5;
    db += "=0:12.802";
    for (int i = 1; i < 21; i++) {
        db += " 0:06.401";
    }
    db += "\r\n";

    sldb_t *sldb = load_string (db);
    ASSERT_NE(sldb, nullptr);
    int entry = find_hex (sldb, lazy_jones_md5);
    ASSERT_GE(entry, 0);
    EXPECT_EQ(sldb_get_subsong_count (sldb, entry), 21);
    EXPECT_EQ(sldb_get_length_ms (sldb, entry, 0), 12802);
    for (int i = 1; i < 21; i++) {
        EXPECT_EQ(sldb_get_length_ms (sldb, entry, i), 6401);
    }
    EXPECT_EQ(sldb_get_length_ms (sldb, entry, 21), SLDB_LENGTH_UNKNOWN);
    sldb_free (sldb);
}

TEST(SidSongLengthsTests, load_legacyUnknownAndAttributes_parsesAllSubsongs) {
    std::string db = "[Database]\n"
                     "; /legacy.sid\n"
                     "0123456789abcdef0123456789abcdef=0:06(G) -:-- 1:02(M) 0:30(B)\n";
    sldb_t *sldb = load_string (db);
    ASSERT_NE(sldb, nullptr);
    int entry = find_hex (sldb, "0123456789ABCDEF0123456789ABCDEF");
    ASSERT_GE(entry, 0);
    EXPECT_EQ(sldb_get_subsong_count (sldb, entry), 4);
    EXPECT_EQ(sldb_get_length_ms (sldb, entry, 0), 6000);
    EXPECT_EQ(sldb_get_length_ms (sldb, entry, 1), SLDB_LENGTH_UNKNOWN);
    EXPECT_EQ(sldb_get_length_ms (sldb, entry, 2), 62000);
    EXPECT_EQ(sldb_get_length_ms (sldb, entry, 3), 30000);
    sldb_free (sldb);
}

TEST(SidSongLengthsTests, load_malformedTimestampInMiddle_keepsFollowingSubsongsAligned) {
    std::string db = "[Database]\n"
                     "0123456789abcdef0123456789abcdef=1:00 bad 1:02.5 0:01\n";
    sldb_t *sldb = load_string (db);
    ASSERT_NE(sldb, nullptr);
    int entry = find_hex (sldb, "0123456789abcdef0123456789abcdef");
    ASSERT_GE(entry, 0);
    EXPECT_EQ(sldb_get_subsong_count (sldb, entry), 4);
    EXPECT_EQ(sldb_get_length_ms (sldb, entry, 0), 60000);
    EXPECT_EQ(sldb_get_length_ms (sldb, entry, 1), SLDB_LENGTH_UNKNOWN);
    EXPECT_EQ(sldb_get_length_ms (sldb, entry, 2), 62500);
    EXPECT_EQ(sldb_get_length_ms (sldb, entry, 3), 1000);
    sldb_free (sldb);
}

TEST(SidSongLengthsTests, load_lineLongerThan1024Chars_parsesAllSubsongs) {
    std::string db = "[Database]\n0123456789abcdef0123456789abcdef=";
    const int count = 300; // "1:23.456 " is 9 characters, 2700 in total
    for (int i = 0; i < count; i++) {
        if (i > 0) {
            db += " ";
        }
        db += "1:23.456";
    }
    db += "\nfedcba9876543210fedcba9876543210=0:01\n";
    ASSERT_GT(db.size (), 2048u);

    sldb_t *sldb = load_string (db);
    ASSERT_NE(sldb, nullptr);
    int entry = find_hex (sldb, "0123456789abcdef0123456789abcdef");
    ASSERT_GE(entry, 0);
    EXPECT_EQ(sldb_get_subsong_count (sldb, entry), count);
    EXPECT_EQ(sldb_get_length_ms (sldb, entry, count - 1), 83456);

    int next = find_hex (sldb, "fedcba9876543210fedcba9876543210");
    ASSERT_GE(next, 0);
    EXPECT_EQ(sldb_get_subsong_count (sldb, next), 1);
    EXPECT_EQ(sldb_get_length_ms (sldb, next, 0), 1000);
    sldb_free (sldb);
}

TEST(SidSongLengthsTests, load_moreThan50000Entries_allEntriesHaveCorrectSubsongCounts) {
    const unsigned count = 60000;
    std::string db = "[Database]\n";
    for (unsigned i = 0; i < count; i++) {
        db += "; /file";
        db += std::to_string (i);
        db += ".sid\n";
        db += hex_for_index (i);
        db += "=";
        unsigned subsongs = i % 3 + 1;
        for (unsigned s = 0; s < subsongs; s++) {
            if (s > 0) {
                db += " ";
            }
            db += "0:0" + std::to_string (s + 1);
        }
        db += "\n";
    }

    sldb_t *sldb = load_string (db);
    ASSERT_NE(sldb, nullptr);
    EXPECT_EQ(sldb->count, count);

    // the last entry: 60000 - 1 = 59999, 59999 % 3 + 1 = 3 subsongs
    int last = find_hex (sldb, hex_for_index (count - 1).c_str ());
    ASSERT_GE(last, 0);
    EXPECT_EQ(sldb_get_subsong_count (sldb, last), 3);
    EXPECT_EQ(sldb_get_length_ms (sldb, last, 2), 3000);
    EXPECT_EQ(sldb_get_length_ms (sldb, last, 3), SLDB_LENGTH_UNKNOWN);

    for (unsigned i = 0; i < count; i += 997) {
        int entry = find_hex (sldb, hex_for_index (i).c_str ());
        ASSERT_GE(entry, 0);
        EXPECT_EQ(sldb_get_subsong_count (sldb, entry), (int)(i % 3 + 1));
    }
    sldb_free (sldb);
}

TEST(SidSongLengthsTests, load_commentsAndInvalidLines_areSkipped) {
    std::string db = "[Database]\n"
                     "; 0123456789abcdef0123456789abcdef=1:00\n"
                     "\n"
                     "not an md5=1:00\n"
                     "0123456789abcdef0123456789abcdeg=1:00\n"
                     "fedcba9876543210fedcba9876543210=0:42\n";
    sldb_t *sldb = load_string (db);
    ASSERT_NE(sldb, nullptr);
    EXPECT_EQ(sldb->count, 1u);
    EXPECT_LT(find_hex (sldb, "0123456789abcdef0123456789abcdef"), 0);
    int entry = find_hex (sldb, "fedcba9876543210fedcba9876543210");
    ASSERT_GE(entry, 0);
    EXPECT_EQ(sldb_get_length_ms (sldb, entry, 0), 42000);
    sldb_free (sldb);
}

TEST(SidSongLengthsTests, load_duplicateDigest_returnsFirstEntry) {
    std::string db = "[Database]\n"
                     "fedcba9876543210fedcba9876543210=0:01\n"
                     "0123456789abcdef0123456789abcdef=0:10 0:11\n"
                     "fedcba9876543210fedcba9876543210=0:02\n"
                     "0123456789abcdef0123456789abcdef=0:20\n";
    sldb_t *sldb = load_string (db);
    ASSERT_NE(sldb, nullptr);
    int entry = find_hex (sldb, "0123456789abcdef0123456789abcdef");
    ASSERT_GE(entry, 0);
    EXPECT_EQ(sldb_get_subsong_count (sldb, entry), 2);
    EXPECT_EQ(sldb_get_length_ms (sldb, entry, 0), 10000);
    entry = find_hex (sldb, "fedcba9876543210fedcba9876543210");
    ASSERT_GE(entry, 0);
    EXPECT_EQ(sldb_get_length_ms (sldb, entry, 0), 1000);
    sldb_free (sldb);
}

TEST(SidSongLengthsTests, load_missingDatabaseHeader_fails) {
    std::string db = "; no header\n"
                     "0123456789abcdef0123456789abcdef=1:00\n";
    EXPECT_EQ(load_string (db), nullptr);
    EXPECT_EQ(load_string (""), nullptr);
}

TEST(SidSongLengthsTests, find_unknownDigestOrNullDatabase_returnsNotFound) {
    sldb_t *sldb = load_string ("[Database]\nfedcba9876543210fedcba9876543210=0:01\n");
    ASSERT_NE(sldb, nullptr);
    EXPECT_LT(find_hex (sldb, "0123456789abcdef0123456789abcdef"), 0);
    EXPECT_LT(find_hex (nullptr, "0123456789abcdef0123456789abcdef"), 0);
    EXPECT_EQ(sldb_get_length_ms (nullptr, 0, 0), SLDB_LENGTH_UNKNOWN);
    EXPECT_EQ(sldb_get_length_ms (sldb, -1, 0), SLDB_LENGTH_UNKNOWN);
    sldb_free (sldb);
}
