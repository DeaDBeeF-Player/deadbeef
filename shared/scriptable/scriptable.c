#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include "scriptable.h"
#include <deadbeef/deadbeef.h>

typedef struct scriptableKeyValue_s {
    struct scriptableKeyValue_s *next;
    char *key;
    char *value;
} scriptableKeyValue_t;

struct scriptableItem_s {
    struct scriptableItem_s *next;
    uint64_t flags;
    scriptableKeyValue_t *properties;

    struct scriptableItem_s *parent;
    struct scriptableItem_s *children;
    struct scriptableItem_s *childrenTail;

    /// the type name, as set by scriptableItemCreateItemOfType
    /// This property is for debug only, not really used by the code.
    /// Is nullable;
    char *type;

    char *configDialog;

    scriptableOverrides_t *overrides;

    /// See scriptableItemSavedName
    char *savedName;
};

static scriptableKeyValue_t *
keyValuePairAlloc (void) {
    return calloc (1, sizeof (scriptableKeyValue_t));
}

static void
keyValuePairFree (scriptableKeyValue_t *p) {
    free (p->key);
    free (p->value);
    free (p);
}

scriptableItem_t *
scriptableItemAlloc (void) {
    return calloc (1, sizeof (scriptableItem_t));
}

void
scriptableItemSetOverrides(scriptableItem_t *item, scriptableOverrides_t *overrides) {
    item->overrides = overrides;
}

int
scriptableItemSave (scriptableItem_t *item) {
    if (!(scriptableItemFlags(item) & SCRIPTABLE_FLAG_IS_READONLY) && item->overrides && item->overrides->save) {
        return item->overrides->save (item);
    }
    return 0;
}

int
scriptableItemReset (scriptableItem_t *item) {
    if (item->overrides && item->overrides->reset) {
        return item->overrides->reset(item);
    }
    return -1;
}

int
scriptableItemCanReset (scriptableItem_t *item) {
    return !(scriptableItemFlags(item) & SCRIPTABLE_FLAG_IS_READONLY) && item->overrides && item->overrides->reset;
}

char *
scriptableItemSaveToString (scriptableItem_t *item) {
    if (item->overrides && item->overrides->saveToString) {
        return item->overrides->saveToString (item);
    }
    return NULL;
}


scriptableStringListItem_t *
scriptableStringListItemAlloc (void) {
    return calloc (1, sizeof (scriptableStringListItem_t));
}

void
scriptableStringListItemFree (scriptableStringListItem_t *item) {
    free (item->str);
    free (item);
}

void
scriptableStringListFree (scriptableStringListItem_t *list) {
    while (list) {
        scriptableStringListItem_t *next = list->next;
        scriptableStringListItemFree (list);
        list = next;
    }
}

void
scriptableItemFree (scriptableItem_t *item) {
    if (item->overrides && item->overrides->willDestroyItem) {
        item->overrides->willDestroyItem (item);
    }

    scriptableKeyValue_t *p = item->properties;
    while (p) {
        scriptableKeyValue_t *next = p->next;
        keyValuePairFree(p);
        p = next;
    }
    item->properties = NULL;

    scriptableItem_t *i = item->children;
    while (i) {
        scriptableItem_t *next = i->next;
        scriptableItemFree (i);
        i = next;
    }
    item->children = NULL;

    free (item->type);
    free (item->configDialog);
    free (item->savedName);

    free (item);
}

unsigned int
scriptableItemNumChildren (scriptableItem_t *item) {
    unsigned int i = 0;
    for (scriptableItem_t *c = item->children; c; i++, c = c->next);
    return i;
}

scriptableItem_t *
scriptableItemChildAtIndex (scriptableItem_t *item, unsigned int index) {
    int i = 0;
    for (scriptableItem_t *c = item->children; c; i++, c = c->next) {
        if (i == index) {
            return c;
        }
    }
    return NULL;
}

int
scriptableItemIndexOfChild (scriptableItem_t *item, scriptableItem_t *child) {
    int i = 0;
    for (scriptableItem_t *c = item->children; c; i++, c = c->next) {
        if (c == child) {
            return i;
        }
    }
    return -1;
}

scriptableItem_t *
scriptableItemSubItemForName (scriptableItem_t *item, const char *name) {
    for (scriptableItem_t *c = item->children; c; c = c->next) {
        const char *childName = scriptableItemPropertyValueForKey(c, "name");
        if (childName && !strcmp (name, childName)) {
            return c;
        }

    }
    return NULL;
}


scriptableItem_t *
scriptableItemCreateItemOfType (scriptableItem_t *item, const char *type) {
    if (item->overrides && item->overrides->createItemOfType) {
        scriptableItem_t *result = item->overrides->createItemOfType (item, type);
        result->type = strdup(type);
        return result;
    }
    return NULL;
}

void
scriptableItemAddSubItem (scriptableItem_t *item, scriptableItem_t *subItem) {
    if (item->childrenTail) {
        item->childrenTail->next = subItem;
    }
    else {
        item->children = subItem;
    }
    item->childrenTail = subItem;

    subItem->parent = item;

    scriptableItemUpdate(item);
}

scriptableItem_t *
scriptableItemClone (scriptableItem_t *item) {
    scriptableItem_t *cloned = scriptableItemAlloc ();
    for (scriptableKeyValue_t *property = item->properties; property; property = property->next) {
        scriptableItemSetPropertyValueForKey(cloned, property->value, property->key);
    }
    for (scriptableItem_t *child = item->children; child; child = child->next) {
        scriptableItem_t *clonedChild = scriptableItemClone(child);
        scriptableItemAddSubItem(cloned, clonedChild);
    }
    cloned->overrides = item->overrides;
    cloned->type = item->type ? strdup(item->type) : NULL;
    cloned->flags = item->flags;
    cloned->configDialog = item->configDialog ? strdup(item->configDialog) : NULL;
    // savedName is left out: the file belongs to the original

    return cloned;
}

const char *
scriptableItemSavedName (scriptableItem_t *item) {
    return item->savedName;
}

void
scriptableItemSetSavedName (scriptableItem_t *item, const char *savedName) {
    char *copy = savedName ? strdup (savedName) : NULL;
    free (item->savedName);
    item->savedName = copy;
}

int
scriptableCreateFolder (const char *path) {
    char *tmp = strdup (path);
    char *slash = tmp;
    struct stat stat_buf;
    int res;
    do {
        slash = strchr (slash + 1, '/');
        if (slash) {
            *slash = 0;
        }
        // Only the result for the whole path counts: "C:" of "C:/folder" can't be found or created
        res = 0;
        if (-1 == stat (tmp, &stat_buf)) {
            res = mkdir (tmp, 0755);
        }
        if (slash) {
            *slash = '/';
        }
    } while (slash);
    if (res) {
        // FIXME: This should be displayed to a user
        fprintf (stderr, "Failed to create %s\n", tmp);
    }
    free (tmp);
    return res ? -1 : 0;
}

scriptableItem_t *
scriptableItemParent(scriptableItem_t *item) {
    return item->parent;
}

void scriptableItemPropertiesForEach(scriptableItem_t *item, int(^block)(const char *key, const char *value)) {
    for (scriptableKeyValue_t *kv = item->properties; kv != NULL; kv = kv->next) {
        if (!block(kv->key, kv->value)) {
            break;
        }
    }
}

uint64_t scriptableItemFlags(scriptableItem_t *item) {
    return item->flags;
}
void scriptableItemFlagsSet(scriptableItem_t *item, uint64_t flags) {
    item->flags = flags;
}

void scriptableItemFlagsAdd(scriptableItem_t *item, uint64_t flags) {
    item->flags |= flags;
}
void scriptableItemFlagsRemove(scriptableItem_t *item, uint64_t flags) {
    item->flags &= ~flags;
}

const char *
scriptableItemConfigDialog(scriptableItem_t *item) {
    return item->configDialog;
}

void
scriptableItemSetConfigDialog(scriptableItem_t *item, const char *configDialog) {
    if (item->configDialog != NULL) {
        free (item->configDialog);
        item->configDialog = NULL;
    }
    if (configDialog != NULL) {
        item->configDialog = strdup(configDialog);
    }
}


const char *
scriptableItemPasteboardIdentifier(scriptableItem_t *item) {
    if (item->overrides == NULL || item->overrides->pasteboardItemIdentifier == NULL) {
        return NULL;
    }

    return item->overrides->pasteboardItemIdentifier(item);
}

scriptableItem_t *
scriptableItemChildren(scriptableItem_t *item) {
    return item->children;
}

scriptableItem_t *
scriptableItemNext(scriptableItem_t *item) {
    return item->next;
}

void
scriptableItemInsertSubItemAtIndex (scriptableItem_t *item, scriptableItem_t *subItem, unsigned int insertPosition) {
    unsigned int pos = 0;
    scriptableItem_t *prev = NULL;
    for (scriptableItem_t *c = item->children; c; pos++, prev = c, c = c->next) {
        if (pos == insertPosition) {
            break;
        }
    }

    assert (pos == insertPosition && "Invalid insertPosition");

    scriptableItem_t *next = prev ? prev->next : item->children;
    if (prev) {
        prev->next = subItem;
    }
    else {
        item->children = subItem;
    }
    subItem->next = next;
    if (item->childrenTail == prev) {
        item->childrenTail = subItem;
    }

    subItem->parent = item;

    scriptableItemUpdate(item);
}

void
scriptableItemRemoveSubItem (scriptableItem_t *item, scriptableItem_t *subItem) {
    if (item->overrides && item->overrides->willRemoveChildItem) {
        item->overrides->willRemoveChildItem (item, subItem);
    }

    scriptableItem_t *prev = NULL;
    for (scriptableItem_t *c = item->children; c; prev = c, c = c->next) {
        if (c == subItem) {
            if (prev) {
                prev->next = c->next;
            }
            else {
                item->children = c->next;
            }
            if (item->childrenTail == subItem) {
                item->childrenTail = prev;
            }
            break;
        }
    }

    scriptableItemUpdate(item);
}

static void
scriptableItemDidUpdateChildItem (scriptableItem_t *item, scriptableItem_t *subItem) {
    if (scriptableItemFlags(item) & SCRIPTABLE_FLAG_IS_LOADING) {
        return;
    }
    if (item->overrides && item->overrides->didUpdateChildItem) {
        item->overrides->didUpdateChildItem (item, subItem);
    }
}

void
scriptableItemUpdate (scriptableItem_t *item) {
    if (scriptableItemFlags(item) & SCRIPTABLE_FLAG_IS_LOADING) {
        return;
    }
    if (item->overrides && item->overrides->didUpdateItem) {
        item->overrides->didUpdateItem (item);
    }
    if (item->parent) {
        scriptableItemDidUpdateChildItem(item->parent, item);
    }
}

const char *
scriptableItemPropertyValueForKey (scriptableItem_t *item, const char *key) {
    for (scriptableKeyValue_t *p = item->properties; p; p = p->next) {
        if (!strcasecmp (p->key, key)) {
            return p->value;
        }
    }
    return NULL;
}

static void
scriptableItemPropertyValueWillChangeForKey (scriptableItem_t *item, const char *key) {
    if (!(scriptableItemFlags(item) & SCRIPTABLE_FLAG_IS_LOADING) && item->overrides && item->overrides->propertyValueWillChangeForKey) {
        item->overrides->propertyValueWillChangeForKey (item, key);
    }
}

static void
scriptableItemPropertyValueDidChangeForKey (scriptableItem_t *item, const char *key) {
    if (!(scriptableItemFlags(item) & SCRIPTABLE_FLAG_IS_LOADING) && item->overrides && item->overrides->propertyValueDidChangeForKey) {
        item->overrides->propertyValueDidChangeForKey (item, key);
    }
}

void
scriptableItemSetPropertyValueForKey (scriptableItem_t *item, const char *value, const char *key) {
    scriptableKeyValue_t *prev = NULL;
    scriptableItemPropertyValueWillChangeForKey (item, key);
    for (scriptableKeyValue_t *p = item->properties; p; prev = p, p = p->next) {
        if (!strcasecmp (p->key, key)) {
            if (p->value) {
                free (p->value);
                p->value = NULL;
            }
            if (value) {
                p->value = strdup(value);
            }
            else {
                // remove property
                if (prev) {
                    prev->next = p->next;
                    keyValuePairFree (p);
                }
            }
            scriptableItemPropertyValueDidChangeForKey (item, key);
            scriptableItemUpdate(item);
            return;
        }
    }
    // new prop
    if (value) {
        scriptableKeyValue_t *p = keyValuePairAlloc ();
        p->key = strdup (key);
        p->value = strdup (value);
        p->next = item->properties;
        item->properties = p;
    }

    scriptableItemPropertyValueDidChangeForKey (item, key);
    scriptableItemUpdate(item);
}

int
scriptableItemIsEnabled (scriptableItem_t *item) {
    const char *enabled = scriptableItemPropertyValueForKey (item, "enabled");
    return enabled ? atoi (enabled) != 0 : 1;
}

void
scriptableItemSetEnabled (scriptableItem_t *item, int enabled) {
    scriptableItemSetPropertyValueForKey (item, enabled ? "1" : "0", "enabled");
}

void
scriptableItemSetUniqueNameUsingPrefixAndRoot (scriptableItem_t *item, const char *prefix, scriptableItem_t *root) {
    int i;
    const int MAX_ATTEMPTS = 100;
    char name[100];
    for (i = 0; i < MAX_ATTEMPTS; i++) {
        if (i == 0) {
            snprintf (name, sizeof (name), "%s", prefix);
        }
        else {
            snprintf (name, sizeof (name), "%s %02d", prefix, i);
        }

        if (!scriptableItemContainsSubItemWithName(root, name)) {
            scriptableItemSetPropertyValueForKey(item, name, "name");
            return;
        }
    }
}

int
scriptableItemContainsSubItemWithName (scriptableItem_t *item, const char *name) {
    scriptableItem_t *c = NULL;
    for (c = item->children; c; c = c->next) {
        const char *cname = scriptableItemPropertyValueForKey(c, "name");
        if (!strcasecmp (name, cname)) {
            return 1;
        }
    }
    return 0;
}

int
scriptableItemHasSiblingWithName (scriptableItem_t *item, const char *name) {
    if (item->parent == NULL) {
        return 0;
    }
    for (scriptableItem_t *c = item->parent->children; c; c = c->next) {
        const char *cname = scriptableItemPropertyValueForKey (c, "name");
        if (c != item && cname && !strcasecmp (name, cname)) {
            return 1;
        }
    }
    return 0;
}

int
scriptableItemIsSubItemNameAllowed (scriptableItem_t *item, const char *name) {
    if (item->overrides && item->overrides->isSubItemNameAllowed) {
        return item->overrides->isSubItemNameAllowed (item, name);
    }
    return 1;
}

scriptableStringListItem_t *
scriptableItemFactoryItemNames (struct scriptableItem_s *item) {
    if (item->overrides && item->overrides->factoryItemNames) {
        return item->overrides->factoryItemNames (item);
    }
    return NULL;
}

scriptableStringListItem_t *
scriptableItemFactoryItemTypes (struct scriptableItem_s *item) {
    if (item->overrides && item->overrides->factoryItemTypes) {
        return item->overrides->factoryItemTypes (item);
    }
    return NULL;
}

char *
scriptableItemFormattedName (scriptableItem_t *item) {
    const char *name = scriptableItemPropertyValueForKey(item, "name");
    if (!name) {
        return NULL;
    }

    if (!(scriptableItemFlags(item) & SCRIPTABLE_FLAG_IS_READONLY) || !item->overrides || !item->overrides->readonlyPrefix) {
        return strdup (name);
    }

    const char *prefix = item->overrides->readonlyPrefix(item);

    if (prefix == NULL) {
        return strdup (name);
    }

    size_t len = strlen (name) + strlen (prefix) + 1;
    char *buffer = calloc (1, len);
    snprintf (buffer, len, "%s%s", prefix, name);
    return buffer;
}


