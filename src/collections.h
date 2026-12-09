#ifndef COLLECTIONS_H
#define COLLECTIONS_H

#include <stdbool.h>

typedef int CmpFn(const void *, const void *);

typedef struct BNode BNode;

/// Binary Search Tree (self-balancing)
///
/// A binary search tree (BST) is a key-value collection,
/// also called associative array.
///
/// To initialize and deinitialize a `BTree` use
/// the `btree_init()` and `btree_destroy()` functions.
///
/// The `btree_set()` and `btree_get()` functions are used to
/// set and get values from the collection. `btree_set()`
/// associates a key with a value, overriding any previous value.
/// `btree_get()` returns a pointer to the value associated with
/// a key, or `NULL` if none is found. `btree_has()` is used
/// to check if a key exists in the collection.
///
/// The `btree_init()` function requires the size of the key
/// type (`key_size`), a comparison function to compare keys (`cmp_fn`),
/// and the size of the value type. These are used internally.
///
/// Any type can be used as key type if there is an adequate comparison function,
/// e.g. the key type could be an integer, or it could be an array of strings
/// if you have a comparison function that compares arrays of strings.
///
/// The functions `btree_set()` and `btree_get()` expect a pointer to
/// the a value of the key type as their `key` argument.
///
/// Any type can be used for the value type. Internally, the collection allocates
/// each value using `malloc()`. `btree_get()` returns a pointer to this allocated
/// memory. The memory is freed internally either when replaced or in `btree_destroy()`,
/// and you should therefore NOT free the pointer returned by `btree_get()`.
///
/// The collection can be used in valueless mode, i.e. acting as a key set rather than a key-value
/// map. This is done by passing `0` as the `value_size` argument of `btree_init()`. In this case,
/// `btree_get()` becomes meaningless, and you should only use `btree_has()`.
///
/// For more information, see:
/// - https://en.wikipedia.org/wiki/Binary_search_tree
/// - https://en.wikipedia.org/wiki/AVL_tree (`BTree` is almost an AVL tree)
/// - https://en.cppreference.com/cpp/container/map (C++ version of this data structure)
typedef struct {
    BNode *root;
    CmpFn *cmp_fn;
    int key_size;
    int value_size;
    int node_count;
} BTree;

/// Initialize a `BTree` object.
///
/// @param[out] b Pointer to `BTree` object to be initialized
/// @param key_size Byte-size of the chosen key type
/// @param cmp_fn Key comparison function
/// @param value_size Byte-size of the chosen value type, or `0` for valueless mode
void btree_init(BTree *b, int key_size, CmpFn *cmp_fn, int value_size);

/// De-initialize a `BTree` object.
///
/// @param b Pointer to `BTree` object to be de-initialized
void btree_destroy(BTree *b);

/// Insert or replace a key-value association.
///
/// If the key doesn't exist, a new entry will be inserted. If the key already exists with another
/// value, the value will be replaced.
///
/// If the entry is inserted or value replaced, the objects passed by-reference to `key` and `value`
/// will remain unchanged. Internally, the collection allocates it's own memory for both the key and
/// the value. This means the caller still has responsibility over the objects passed by-reference
/// to `key` and `value`. Additionally, an object retrieved using `btree_get()` will not depend
/// on the original object passed to `value`.
///
/// If the `BTree` is used in valueless mode, `NULL` should be passed for `value`.
///
/// @param b `BTree` object.
/// @param key Object of key type passed by-reference
/// @param value Object of value type passed by-reference, or `NULL` for valueless `BTree`.
void btree_set(BTree *b, const void *key, const void *value);

/// Retrieve value associated with key.
///
/// If a value has previously been inserted, it can be retrieved
/// with it's associated key. If no entry has an associated key, `NULL` will be returned.
///
/// If an entry is found, the pointer being returned will point to an internal allocation. You are
/// allowed to read and write to this memory. Do NOT attempt to free the pointer with `free()`.
///
/// @param b `BTree` object.
/// @param key Object of key type passed by-reference
/// @returns Pointer to associated value, or `NULL` if none is found
void *btree_get(BTree *b, const void *key);

/// Check if key exists in collection.
///
/// @param b `BTree` object.
/// @param key Object of key type passed by-reference
/// @returns `true` if key exists, and `false` otherwise.
bool btree_has(BTree *b, const void *key);

/// BTree Iterator
///
/// Iterate over all key/value entries in the search tree. Iteration happens in sorted order
/// according to the `cmp_fn` function passed to `btree_init()`.
///
/// Use `btree_next()` to iterate each entry. Zero-initialize a persistent `BTreeIter` object. Call
/// `btree_next()` with the `BTreeIter` object passed by-reference for each entry. `btree_next()`
/// will return `true` for every entry and `false` when there are no more entries to read. After
/// every call to `btree_next()` that returns `true`, the `key` and `value` fields will contain the
/// corresponding key and value of the entry.
///
/// Example:
/// ```c
/// BTree btree = ...;
/// BTreeIter iter = { 0 }; // Zero-initialized.
/// while (btree_next(&btree, &iter))
///     print_key_val(iter.key, iter.val);
/// ```
typedef struct {
    /// Private field
    BNode *node;
    /// Readonly key of current entry
    const void *key;
    /// Value of current entry
    void *value;
} BTreeIter;

/// Find next entry in iterator
///
/// Uses a `BTreeIter` object to iterate each entry in `b` in order.
///
/// @param b `BTree` object with entries to iterate
/// @param iter `BTreeIter` passed by-reference
/// @returns `true` for each entry, `false` when there are no more entries
bool btree_next(BTree *b, BTreeIter *iter);

void test_collections(void);

#endif
