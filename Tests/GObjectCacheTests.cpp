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
#include <string>
#include <vector>

extern "C" {
#include "../plugins/gtkui/covermanager/gobjcache.h"

gpointer
g_object_ref (gpointer obj) {
    static_cast<GObject *> (obj)->ref_count++;
    return obj;
}

void
g_object_unref (gpointer obj) {
    static_cast<GObject *> (obj)->ref_count--;
}
}

// The cache of the album covers in GTKUI. The objects of the tests have one reference of the test itself.
class GObjectCacheTests : public ::testing::Test {
protected:
    void
    TearDown () override {
        if (_cache != nullptr) {
            gobj_cache_free (_cache);
        }
        for (GObject &object : _objects) {
            EXPECT_EQ (object.ref_count, 1u);
        }
    }

    void
    makeCache (int count, size_t cost) {
        _cache = gobj_cache_new (count, cost);
    }

    void
    set (int index, size_t cost) {
        gobj_cache_set (_cache, std::to_string (index).c_str (), &_objects[index], cost);
    }

    bool
    has (int index) {
        // only the cache keeps a second reference
        return _objects[index].ref_count == 2;
    }

    std::string
    kept () {
        std::string result;
        for (int i = 0; i < static_cast<int> (_objects.size ()); i++) {
            if (has (i)) {
                result += (result.empty () ? "" : " ") + std::to_string (i);
            }
        }
        return result;
    }

    gobj_cache_t _cache = nullptr;
    std::vector<GObject> _objects = std::vector<GObject> (10, GObject{ {}, 1 });
};

TEST_F (GObjectCacheTests, set_moreThanTotalCost_dropsOldest) {
    makeCache (50, 100);
    for (int i = 0; i < 6; i++) {
        set (i, 30);
    }
    EXPECT_EQ (kept (), "3 4 5");
}

TEST_F (GObjectCacheTests, set_largeObject_dropsAsManyAsNeeded) {
    makeCache (50, 100);
    set (0, 30);
    set (1, 30);
    set (2, 30);
    set (3, 70);
    EXPECT_EQ (kept (), "2 3");
}

TEST_F (GObjectCacheTests, set_exactlyTotalCost_keepsAll) {
    makeCache (50, 100);
    set (0, 50);
    set (1, 50);
    EXPECT_EQ (kept (), "0 1");
}

TEST_F (GObjectCacheTests, set_costOverLimit_isNotKeptAndDropsNothingElse) {
    makeCache (50, 100);
    set (0, 50);
    set (1, 101);
    EXPECT_EQ (kept (), "0");
    EXPECT_FALSE (gobj_cache_try_get (_cache, "1", nullptr));
}

TEST_F (GObjectCacheTests, set_moreThanCount_dropsLeastRecentlyUsed) {
    makeCache (3, 100);
    set (0, 1);
    set (1, 1);
    set (2, 1);
    // all of it happens within the same second
    GObject *object = gobj_cache_get (_cache, "0");
    ASSERT_EQ (object, &_objects[0]);
    g_object_unref (object);
    set (3, 1);
    EXPECT_EQ (kept (), "0 2 3");
}

TEST_F (GObjectCacheTests, set_sameKey_replacesObjectAndCost) {
    makeCache (50, 100);
    set (0, 90);
    gobj_cache_set (_cache, "0", &_objects[1], 10);
    set (2, 90);
    EXPECT_EQ (kept (), "1 2");
}

TEST_F (GObjectCacheTests, set_sameObjectAgain_keepsIt) {
    makeCache (50, 100);
    set (0, 60);
    set (0, 60);
    EXPECT_EQ (kept (), "0");
}

TEST_F (GObjectCacheTests, remove_givesTheCostBack) {
    makeCache (50, 100);
    set (0, 60);
    set (1, 40);
    gobj_cache_remove (_cache, "0");
    set (2, 60);
    EXPECT_EQ (kept (), "1 2");
}

TEST_F (GObjectCacheTests, removeAll_givesTheCostBack) {
    makeCache (50, 100);
    set (0, 60);
    set (1, 40);
    gobj_cache_remove_all (_cache);
    EXPECT_EQ (kept (), "");
    set (2, 60);
    set (3, 40);
    EXPECT_EQ (kept (), "2 3");
}

TEST_F (GObjectCacheTests, tryGet_missingObjectWhichIsKnown_isFound) {
    makeCache (50, 100);
    gobj_cache_set (_cache, "none", nullptr, 0);
    GObject *object = &_objects[0];
    EXPECT_TRUE (gobj_cache_try_get (_cache, "none", &object));
    EXPECT_EQ (object, nullptr);
    EXPECT_FALSE (gobj_cache_try_get (_cache, "other", &object));
}

TEST_F (GObjectCacheTests, tryGet_withoutResult_keepsReferenceCount) {
    makeCache (50, 100);
    set (0, 10);
    EXPECT_TRUE (gobj_cache_try_get (_cache, "0", nullptr));
    EXPECT_EQ (_objects[0].ref_count, 2u);
}
