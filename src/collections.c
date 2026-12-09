#include "collections.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX(A, B) ((A) >= (B) ? (A) : (B))

struct BNode {
    BNode *parent;
    // Allow access both as left/right, and as array.
    //
    // NOTE: The union allows that the memory can be accessed either through
    // the `left` and `right` fields, or through the `children` array,
    // e.g. reading or writing `left` is the same as reading or
    // writing `children[0]`.
    //
    // Using this, we can refer to children in a way where we
    // are also able to invert the direction. The direction
    // can be inverted by saying `1 - index`, i.e. if you have
    // direction left at index `0`, you can attain direction right
    // at `1` index by doing: `1 - 0 = 1`, and for the other right
    // to left: `1 - 1 = 0`.
    //
    // tl;dr `left == children[0] && right == children[1]`.
    union {
        struct {
            BNode *left, *right;
        };
        BNode *children[2];
    };
    void *value;
    // The union values are stored the same place this is simply done,
    // so the height_left can be used in code for us to better understand.
    // The array is there for easier use in the algorithm. ,..,..,.,.
    union {
        struct {
            int height_left, height_right;
        };
        int heights[2];
    };
    // Store key inside node struct.
    //
    // NOTE: Flexible array member. sizeof(BNode) excludes this
    // field. When allocating a BNode, add BTree::key_size
    // to the allocated capacity.
    //
    // The type `unsigned char` is chosen because it's equivalent
    // to one byte. This means the key size will directly correspond
    // to the amount of chars and the amount of bytes allocated.
    //
    // This mechanism allows us to store an arbitrarily sized
    // key in the BNode struct itself, rather than having to
    // make a separate heap allocation for the key. This makes
    // the code faster.
    //
    // For more information, see:
    // - https://en.wikipedia.org/wiki/Locality_of_reference.
    // - https://en.cppreference.com/c/language/struct.
    unsigned char key[];
};

typedef enum {
    BNode_Left = 0,
    BNode_Right = 1,
} BNodeDirection;

// used to find height of the tree
static int node_height(const BNode *n) {
    return MAX(n->height_left, n->height_right);
}

void btree_init(BTree *b, int key_size, CmpFn *cmp_fn, int value_size) {
    *b = (BTree) {
        .root = NULL,
        .cmp_fn = cmp_fn,
        .key_size = key_size,
        .value_size = value_size,
        .node_count = 0,
    };
}

static void free_node_rec(BNode *n);

void btree_destroy(BTree *b) {
    free_node_rec(b->root);
}

static void free_node_rec(BNode *n) {
    if (!n)
        return;
    free_node_rec(n->left);
    free_node_rec(n->right);
    if (n->value)
        free(n->value);
    free(n);
}

static int insert_node_rec(
    BTree *b, BNode **node_ptr, BNode *parent, const void *key, const void *value);
static BNode *rotate_subtree(BNode *a, BNodeDirection dir);
static BNode *allocate_node_at_ptr(BTree *b, BNode *parent, const void *key, const void *value);

void btree_set(BTree *b, const void *key, const void *value) {
    insert_node_rec(b, &b->root, NULL, key, value);
}

static int insert_node_rec(
    BTree *b, BNode **node_ptr, BNode *parent, const void *key, const void *value) {

    if (!*node_ptr) {
        *node_ptr = allocate_node_at_ptr(b, parent, key, value);
        return 0;
    }
    BNode *n = *node_ptr;

    int cmp = b->cmp_fn(key, n->key);

    if (cmp == 0) {
        if (b->value_size > 0) {
            memcpy(n->value, value, b->value_size);
        }
        return node_height(n);
    }

    if (cmp < 0) {
        n->height_left = insert_node_rec(b, &n->left, n, key, value) + 1;
    } else {
        n->height_right = insert_node_rec(b, &n->right, n, key, value) + 1;
    }

    int height_diff = n->height_left - n->height_right;
    if (abs(height_diff) < 2) {
        return node_height(n);
    }

    *node_ptr = rotate_subtree(n, height_diff < 0 ? BNode_Right : BNode_Left);
    return node_height(*node_ptr);
}

static BNode *rotate_subtree(BNode *a, BNodeDirection dir) {
    BNode *b = a->children[dir];

    // Assuming left rotation:
    //   a > c > b
    //
    //     a
    //   /          c
    //  b    ->   /  \.
    //   \       b    a
    //    c

    if (!a->children[1 - dir] && !b->children[dir]) {
        BNode *c = b->children[1 - dir];

        // Sanity check.
        assert(
            !a->children[1 - dir] && !b->children[dir] && !c->children[dir]
            && !c->children[1 - dir]);

        c->children[dir] = b;
        c->children[1 - dir] = a;

        a->children[dir] = NULL;
        b->children[1 - dir] = NULL;

        c->parent = a->parent;
        b->parent = c;
        a->parent = c;

        a->heights[dir] = 0;
        b->heights[1 - dir] = 0;
        c->heights[dir] = 1;
        c->heights[1 - dir] = 1;

        return c;
    }

    // Assuming left rotation:
    //   d < b < e < a < c
    //
    //         a                   b
    //      /    \              /    \.
    //    b       c     ->    d       a
    //  /  \                        /   \.
    // d    e                      e     c

    a->children[dir] = b->children[1 - dir];
    b->children[1 - dir] = a;

    b->parent = a->parent;
    a->parent = b;
    if (a->left)
        a->left->parent = a;

    a->heights[dir] = a->children[dir] ? node_height(a->children[dir]) + 1 : 0;
    b->heights[1 - dir] = node_height(a) + 1;

    return b;
}

static BNode *allocate_node_at_ptr(BTree *b, BNode *parent, const void *key, const void *value) {

    BNode *n = malloc(sizeof(BNode) + b->key_size);
    *n = (BNode) { .parent = parent }; // Null-initialized members.
    memcpy(n->key, key, b->key_size);

    if (b->value_size > 0) {
        n->value = malloc(b->value_size);
        memcpy(n->value, value, b->value_size);
    }

    b->node_count += 1;

    return n;
}

static BNode *lookup_node_rec(BTree *b, BNode *n, const void *key);

void *btree_get(BTree *b, const void *key) {
    BNode *n = lookup_node_rec(b, b->root, key);
    if (!n)
        return NULL;
    if (b->value_size == 0)
        return (void *)1; // Something that is != NULL.
    return n->value;
}

bool btree_has(BTree *b, const void *key) {
    return btree_get(b, key) != NULL;
}

static BNode *lookup_node_rec(BTree *b, BNode *n, const void *key) {
    if (!n) {
        return NULL;
    }
    int cmp = b->cmp_fn(key, n->key);
    if (cmp == 0) {
        return n;
    } else if (cmp < 0) {
        return lookup_node_rec(b, n->left, key);
    } else {
        return lookup_node_rec(b, n->right, key);
    }
}

static int int_cmp(const void *a, const void *b) {
    return *(int *)a - *(int *)b;
}

bool btree_next(BTree *b, BTreeIter *iter) {
    BNode *n = iter->node;
    if (!n) {
        n = b->root;
        while (n->left)
            n = n->left;
        goto leave_found;
    }
    if (n->right) {
        n = n->right;
        while (n->left)
            n = n->left;
        goto leave_found;
    }
    while (n->parent && n->parent->right == n)
        n = n->parent;

    if (!n->parent)
        return false;

    n = n->parent;
leave_found:
    iter->node = n;
    iter->value = n->value;
    iter->key = n->key;
    return true;
}

void test_collections(void) {
    {
        // Test with int as key and value.

        BTree btree, *b = &btree;
        btree_init(b, sizeof(int), int_cmp, sizeof(int));

        int keys[] = { 16, 15, 12, 19, 8, 1, 3, 9, 0, 11, 5, 13, 10, 4, 14, 6, 17, 2, 7, 18 };

        for (int i = 0; i < 20; ++i) {
            btree_set(b, (int[]) { keys[i] }, (int[]) { i });

            for (int j = 0; j < i; ++j) {
                int *found = btree_get(b, (int[]) { keys[j] });
                assert(found);
                assert(*found == j);
            }
        }
        btree_destroy(b);
    }

    {
        // Test with int as key and no value.

        BTree btree, *b = &btree;
        btree_init(b, sizeof(int), int_cmp, 0);

        btree_set(b, (int[]) { 3 }, NULL);
        btree_set(b, (int[]) { 7 }, NULL);
        btree_set(b, (int[]) { 4 }, NULL);

        assert(btree_has(b, (int[]) { 3 }));
        assert(btree_has(b, (int[]) { 7 }));
        assert(!btree_has(b, (int[]) { 8 }));

        btree_destroy(b);
    }

    {
        BTree btree, *b = &btree;
        btree_init(b, sizeof(int), int_cmp, sizeof(int));

        btree_set(b, &(int[]) { 11 }, &(int[]) { 1 });
        btree_set(b, &(int[]) { 33 }, &(int[]) { 2 });
        btree_set(b, &(int[]) { 22 }, &(int[]) { 3 });

        //    22
        //   /  \.
        //  11  33

        BTreeIter iter = { 0 };

        bool found = btree_next(b, &iter);
        assert(found && *(int *)iter.key == 11 && *(int *)iter.value == 1);

        found = btree_next(b, &iter);
        assert(found && *(int *)iter.key == 22 && *(int *)iter.value == 3);

        found = btree_next(b, &iter);
        assert(found && *(int *)iter.key == 33 && *(int *)iter.value == 2);

        found = btree_next(b, &iter);
        assert(!found);

        btree_destroy(b);
    }

    {
        BTree btree, *b = &btree;
        btree_init(b, sizeof(int), int_cmp, sizeof(int));

        int keys[] = { 3, 9, 7, 2, 6, 4, 8, 5 };
        int keys_sorted[] = { 2, 3, 4, 5, 6, 7, 8, 9 };
        int keys_count = sizeof(keys) / sizeof(keys[0]);

        for (int i = 0; i < keys_count; ++i)
            btree_set(b, &keys[i], &i);

        BTreeIter iter = { 0 };

        int idx = 0;
        while (btree_next(b, &iter)) {
            assert(*(int *)iter.key == keys_sorted[idx]);
            idx += 1;
        }

        btree_destroy(b);
    }
}
