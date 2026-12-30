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
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <vector>
#include "../plugins/gtkui/medialib/medialibtreestate.h"

// Stands in for the medialib plugin: the state is stored by path, and copied into the items of a new tree
struct FakeItem {
    std::string path;
    int selected = 0;
    int expanded = 0;
};

struct FakeState {
    int selected = 0;
    int expanded = 0;
};

static std::map<std::string, FakeState> stored;
static int setterCalls;

static FakeItem *
fakeItem (const ddb_medialib_item_t *item) {
    return (FakeItem *)item;
}

static int
fakeIsSelected (ddb_mediasource_source_t *source, const ddb_medialib_item_t *item) {
    return fakeItem (item)->selected;
}

static int
fakeIsExpanded (ddb_mediasource_source_t *source, const ddb_medialib_item_t *item) {
    return fakeItem (item)->expanded;
}

static void
fakeSetSelected (ddb_mediasource_source_t *source, const ddb_medialib_item_t *item, int selected) {
    setterCalls++;
    stored[fakeItem (item)->path].selected = fakeItem (item)->selected = selected;
}

static void
fakeSetExpanded (ddb_mediasource_source_t *source, const ddb_medialib_item_t *item, int expanded) {
    stored[fakeItem (item)->path].expanded = fakeItem (item)->expanded = expanded;
}

// Stands in for the GtkTreeView and its store
struct Row {
    std::string path;
    std::unique_ptr<FakeItem> item;
    std::vector<std::unique_ptr<Row>> children;
    bool expanded = false;
    bool selected = false;
    bool filled = false; // false: the group only has a placeholder
};

using Library = std::map<std::string, std::vector<std::string>>;

// The groups and tracks of the library, by the path of their parent
static const Library library = {
    { "", { "Jazz", "Rock" } },
    { "Jazz", { "Jazz/Late Room" } },
    { "Jazz/Late Room", { "Jazz/Late Room/Glass" } },
    { "Rock", { "Rock/Low Tide" } },
    { "Rock/Low Tide", { "Rock/Low Tide/Harbor", "Rock/Low Tide/River" } },
};

// The same tracks with another preset: the paths differ
static const Library libraryByFolder = {
    { "", { "music" } },
    { "music", { "music/Glass", "music/Harbor", "music/River" } },
};

// A single top group, with more groups below it
static const Library librarySingleTop = {
    { "", { "Demo" } },
    { "Demo", { "Demo/Music" } },
    { "Demo/Music", { "Demo/Music/Folk", "Demo/Music/Jazz" } },
    { "Demo/Music/Folk", { "Demo/Music/Folk/Low" } },
    { "Demo/Music/Jazz", { "Demo/Music/Jazz/Late" } },
};

// A single group on each level, down to the track
static const Library librarySingleTrack = {
    { "", { "Jazz" } },
    { "Jazz", { "Jazz/Late Room" } },
    { "Jazz/Late Room", { "Jazz/Late Room/Glass" } },
};

class GtkMedialibTreeStateTests : public ::testing::Test {
protected:
    DB_mediasource_t plugin = {};
    ml_tree_view_t view = {};
    Row root;
    bool searching = false;
    int has_changed_selection = 0;
    int collapse_results = 0;
    int replaceCount = 0;
    const Library *shown = &library;

    void SetUp() override {
        stored.clear ();
        setterCalls = 0;
        plugin.is_tree_item_selected = fakeIsSelected;
        plugin.is_tree_item_expanded = fakeIsExpanded;
        plugin.set_tree_item_selected = fakeSetSelected;
        plugin.set_tree_item_expanded = fakeSetExpanded;

        view.ctx = this;
        view.row_item = [] (void *ctx, void *row) {
            return (const ddb_medialib_item_t *)((Row *)row)->item.get ();
        };
        view.foreach_child = [] (void *ctx, void *row, void (*callback) (void *, void *), void *data) {
            for (auto &child : ((Row *)row)->children) {
                callback (data, child.get ());
            }
        };
        view.is_row_selected = [] (void *ctx, void *row) {
            return (int)((Row *)row)->selected;
        };
        view.is_row_expanded = [] (void *ctx, void *row) {
            return (int)((Row *)row)->expanded;
        };
        view.select_row = [] (void *ctx, void *row) {
            ((Row *)row)->selected = true;
        };
        view.set_row_expanded = [] (void *ctx, void *row, int expanded) {
            if (expanded) {
                ((GtkMedialibTreeStateTests *)ctx)->expand (*(Row *)row);
            }
            else {
                ((GtkMedialibTreeStateTests *)ctx)->collapse (*(Row *)row);
            }
        };
        view.expand_all = [] (void *ctx, void *row) {
            ((GtkMedialibTreeStateTests *)ctx)->expandAll (*(Row *)row);
        };
    }

    void fill (Row &row) {
        auto it = shown->find (row.path);
        if (row.filled || it == shown->end ()) {
            return;
        }
        for (auto &path : it->second) {
            auto child = std::make_unique<Row> ();
            child->path = path;
            child->item = std::make_unique<FakeItem> ();
            child->item->path = path;
            child->item->selected = stored[path].selected;
            child->item->expanded = stored[path].expanded;
            row.children.push_back (std::move (child));
        }
        row.filled = true;
    }

    void expand (Row &row) {
        fill (row);
        row.expanded = shown->count (row.path) != 0;
    }

    // Like GtkTreeView, which forgets the state of the rows below
    void collapse (Row &row) {
        row.expanded = false;
        for (auto &child : row.children) {
            collapse (*child);
            child->selected = false;
        }
    }

    void expandAll (Row &row) {
        expand (row);
        for (auto &child : row.children) {
            expandAll (*child);
        }
    }

    // With a search, the widget adds all rows
    void fillAll (Row &row) {
        fill (row);
        for (auto &child : row.children) {
            fillAll (*child);
        }
    }

    // Stands in for the widget, which frees the old items, and adds the rows of the new ones
    static void replaceRows (void *ctx) {
        GtkMedialibTreeStateTests *test = (GtkMedialibTreeStateTests *)ctx;
        test->replaceCount++;
        test->root.children.clear ();
        test->root.filled = false;
        if (test->searching) {
            test->fillAll (test->root);
        }
        test->expand (test->root);
    }

    void reload (int *has_changes = nullptr) {
        ml_tree_state_reload (&view, &plugin, nullptr, &root, searching, collapse_results, has_changes, replaceRows);
    }

    // The button beside the search field, clicked during a search
    void clickCollapseButton () {
        collapse_results = !collapse_results;
        ml_tree_state_set_collapse_search_results (
            &view,
            &plugin,
            nullptr,
            &root,
            collapse_results,
            &has_changed_selection);
    }

    // The content of the library changed
    void contentDidChange () {
        reload (&has_changed_selection);
    }

    void selectPreset (const Library &preset) {
        shown = &preset;
        reload (&has_changed_selection);
    }

    void setSearching (bool value) {
        ml_tree_state_search_will_change (&view, &plugin, nullptr, &root, searching, value, &has_changed_selection);
        searching = value;
        reload ();
    }

    Row *find (const std::string &path, Row &row) {
        if (row.path == path) {
            return &row;
        }
        for (auto &child : row.children) {
            Row *found = find (path, *child);
            if (found != nullptr) {
                return found;
            }
        }
        return nullptr;
    }

    Row *find (const std::string &path) {
        return find (path, root);
    }

    bool isExpanded (const std::string &path) {
        Row *row = find (path);
        return row != nullptr && row->expanded;
    }

    void userExpands (const std::string &path) {
        expand (*find (path));
        has_changed_selection = 1;
    }

    void userSelects (const std::string &path) {
        find (path)->selected = true;
        has_changed_selection = 1;
    }
};

TEST_F (GtkMedialibTreeStateTests, test_search_resultsAreExpanded) {
    reload ();

    setSearching (true);

    EXPECT_TRUE (isExpanded ("Jazz"));
    EXPECT_TRUE (isExpanded ("Jazz/Late Room"));
    EXPECT_TRUE (isExpanded ("Rock"));
    EXPECT_TRUE (isExpanded ("Rock/Low Tide"));
}

TEST_F (GtkMedialibTreeStateTests, test_search_resultsStayExpandedAfterNextReload) {
    reload ();
    setSearching (true);
    collapse (*find ("Rock"));

    reload ();

    EXPECT_TRUE (isExpanded ("Rock/Low Tide"));
}

TEST_F (GtkMedialibTreeStateTests, test_search_restoresSelectionBelowCollapsedGroup) {
    stored["Rock/Low Tide/River"].selected = 1;
    reload ();

    setSearching (true);

    ASSERT_NE (find ("Rock/Low Tide/River"), nullptr);
    EXPECT_TRUE (find ("Rock/Low Tide/River")->selected);
}

TEST_F (GtkMedialibTreeStateTests, test_saveDuringSearch_storesSelectionButNotExpansion) {
    stored["Jazz"].expanded = 1;
    reload ();
    setSearching (true);
    userSelects ("Rock/Low Tide/River");
    collapse (*find ("Jazz"));

    ml_tree_state_save (&view, &plugin, nullptr, &root, searching);

    EXPECT_EQ (stored["Rock/Low Tide/River"].selected, 1);
    EXPECT_EQ (stored["Jazz"].expanded, 1);
    EXPECT_EQ (stored["Rock"].expanded, 0);
    EXPECT_EQ (stored["Rock/Low Tide"].expanded, 0);
}

TEST_F (GtkMedialibTreeStateTests, test_clearedSearch_hasExpansionFromBeforeIt) {
    reload ();
    userExpands ("Rock");

    setSearching (true);
    setSearching (false);

    EXPECT_TRUE (isExpanded ("Rock"));
    EXPECT_FALSE (isExpanded ("Rock/Low Tide"));
    EXPECT_FALSE (isExpanded ("Jazz"));
}

TEST_F (GtkMedialibTreeStateTests, test_noSearch_appliesStoredState) {
    stored["Rock"].expanded = 1;
    stored["Rock/Low Tide"].selected = 1;

    reload ();

    EXPECT_TRUE (isExpanded ("Rock"));
    EXPECT_FALSE (isExpanded ("Jazz"));
    EXPECT_FALSE (isExpanded ("Rock/Low Tide"));
    EXPECT_TRUE (find ("Rock/Low Tide")->selected);
}

TEST_F (GtkMedialibTreeStateTests, test_contentChange_keepsExpandedAndSelected) {
    reload ();
    userExpands ("Rock");
    userExpands ("Rock/Low Tide");
    userSelects ("Rock/Low Tide/River");

    contentDidChange ();

    EXPECT_TRUE (isExpanded ("Rock"));
    EXPECT_TRUE (isExpanded ("Rock/Low Tide"));
    EXPECT_FALSE (isExpanded ("Jazz"));
    ASSERT_NE (find ("Rock/Low Tide/River"), nullptr);
    EXPECT_TRUE (find ("Rock/Low Tide/River")->selected);
}

TEST_F (GtkMedialibTreeStateTests, test_contentChange_keepsGroupCollapsedByUser) {
    stored["Rock"].expanded = 1;
    reload ();
    collapse (*find ("Rock"));
    has_changed_selection = 1;

    contentDidChange ();

    EXPECT_FALSE (isExpanded ("Rock"));
}

TEST_F (GtkMedialibTreeStateTests, test_presetChange_keepsStateOfThePresetBefore) {
    reload ();
    userExpands ("Rock");

    selectPreset (libraryByFolder);
    userExpands ("music");
    selectPreset (library);
    EXPECT_TRUE (isExpanded ("Rock"));

    selectPreset (libraryByFolder);
    EXPECT_TRUE (isExpanded ("music"));
}

TEST_F (GtkMedialibTreeStateTests, test_contentChangeDuringSearch_keepsSelectionButNotExpansion) {
    reload ();
    setSearching (true);
    userSelects ("Rock/Low Tide/River");

    contentDidChange ();

    EXPECT_TRUE (find ("Rock/Low Tide/River")->selected);
    EXPECT_TRUE (isExpanded ("Jazz"));
    EXPECT_EQ (stored["Jazz"].expanded, 0);
    EXPECT_EQ (stored["Rock"].expanded, 0);
}

TEST_F (GtkMedialibTreeStateTests, test_contentChange_withoutChanges_storesNothing) {
    reload ();

    contentDidChange ();
    selectPreset (libraryByFolder);

    EXPECT_EQ (setterCalls, 0);
}

TEST_F (GtkMedialibTreeStateTests, test_search_collapseResults_showsTopGroupsOnly) {
    collapse_results = 1;
    stored["Rock"].expanded = 1;
    reload ();

    setSearching (true);

    EXPECT_TRUE (root.expanded);
    EXPECT_NE (find ("Jazz"), nullptr);
    EXPECT_FALSE (isExpanded ("Jazz"));
    EXPECT_FALSE (isExpanded ("Rock"));
    EXPECT_FALSE (isExpanded ("Rock/Low Tide"));
}

TEST_F (GtkMedialibTreeStateTests, test_search_collapseResultsSingleTopGroup_opensToFirstChoice) {
    collapse_results = 1;
    shown = &librarySingleTop;
    reload ();

    setSearching (true);

    EXPECT_TRUE (isExpanded ("Demo"));
    EXPECT_TRUE (isExpanded ("Demo/Music"));
    EXPECT_FALSE (isExpanded ("Demo/Music/Folk"));
    EXPECT_FALSE (isExpanded ("Demo/Music/Jazz"));
}

TEST_F (GtkMedialibTreeStateTests, test_search_collapseResultsSingleGroups_opensDownToTheTrack) {
    collapse_results = 1;
    shown = &librarySingleTrack;
    reload ();

    setSearching (true);

    EXPECT_TRUE (isExpanded ("Jazz"));
    EXPECT_TRUE (isExpanded ("Jazz/Late Room"));
}

TEST_F (GtkMedialibTreeStateTests, test_contentChangeDuringCollapsedSearch_staysCollapsed) {
    collapse_results = 1;
    reload ();
    setSearching (true);

    contentDidChange ();

    EXPECT_FALSE (isExpanded ("Jazz"));
    EXPECT_FALSE (isExpanded ("Rock"));
}

TEST_F (GtkMedialibTreeStateTests, test_clickDuringSearch_closesAndOpensTheShownRows) {
    reload ();
    setSearching (true);
    int count = replaceCount;

    clickCollapseButton ();

    EXPECT_FALSE (isExpanded ("Jazz"));
    EXPECT_FALSE (isExpanded ("Rock"));
    EXPECT_TRUE (root.expanded);

    clickCollapseButton ();

    EXPECT_TRUE (isExpanded ("Jazz/Late Room"));
    EXPECT_TRUE (isExpanded ("Rock/Low Tide"));
    EXPECT_EQ (replaceCount, count);
}

TEST_F (GtkMedialibTreeStateTests, test_clickDuringSearch_singleTopGroup_opensToFirstChoice) {
    shown = &librarySingleTop;
    reload ();
    setSearching (true);

    clickCollapseButton ();

    EXPECT_TRUE (isExpanded ("Demo/Music"));
    EXPECT_FALSE (isExpanded ("Demo/Music/Folk"));
}

TEST_F (GtkMedialibTreeStateTests, test_clickDuringSearch_keepsSelectionOfHiddenRow) {
    reload ();
    setSearching (true);
    userSelects ("Rock/Low Tide/River");

    clickCollapseButton ();
    clickCollapseButton ();

    ASSERT_NE (find ("Rock/Low Tide/River"), nullptr);
    EXPECT_TRUE (find ("Rock/Low Tide/River")->selected);
}

TEST_F (GtkMedialibTreeStateTests, test_clickDuringSearch_storesNoExpansion) {
    reload ();
    userExpands ("Rock");
    setSearching (true);

    clickCollapseButton ();
    clickCollapseButton ();
    clickCollapseButton ();
    userExpands ("Jazz");
    contentDidChange ();
    setSearching (false);

    EXPECT_TRUE (isExpanded ("Rock"));
    EXPECT_FALSE (isExpanded ("Rock/Low Tide"));
    EXPECT_FALSE (isExpanded ("Jazz"));
}
