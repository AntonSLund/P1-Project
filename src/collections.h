#ifndef COLLECTIONS_H
#define COLLECTIONS_H

typedef int CmpFn(const void *, const void *);

typedef struct BNode BNode;

typedef struct {
    BNode *root;
    CmpFn *cmp_fn;
    int key_size;
    int value_size;
    int node_count;
} BTree;

void btree_init(BTree *b, int key_size, CmpFn *cmp_fn, int value_size);
void btree_destroy(BTree *b);
void btree_set(BTree *b, const void *key, const void *value);
void *btree_get(BTree *b, const void *key);

#endif
