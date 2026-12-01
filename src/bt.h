/* * Copyright (c) 2026 Hugo Coto Florez
 *
 * This work is licensed under the Creative Commons Attribution 4.0
 * International License. To view a copy of this license, visit
 * http://creativecommons.org/licenses/by/4.0/
 *
 * SPDX-License-Identifier: CC-BY-4.0
 */

/* +---------------------------------------------------+
 * | Github: https://github.com/hugoocoto/bt.h         |
 * | Hugo Coto Florez                                  |
 * +---------------------------------------------------+
 * */

/* red-Black Tree */

/* To initialize a BTree, you have to zero initialize a BT
 *
 * BT tree = {0};
 * (or BT* tree = calloc(1, sizeof(BT));  )
 *
 * Then you can do whatever you want
 *
 * bt_add(&tree, "key1", (void*) 1);
 * bt_add(&tree, "key2", (void*) 2);
 * bt_get(&tree, "key1") == 1;
 * bt_destroy(&tree);
 *
 * It's needed to include the implementation in one and only one source file, as
 * follows:
 *
 * #define BT_IMPLEMENTATION
 * #include "bt.h"
 *
 * You can define custom behaviour by defining one or more of this macros before
 * including the implementation:
 *
 * #define BT_COMPARE strcmp
 * #define BT_STRDUP strdup
 * #define BT_CALLOC calloc
 *
 * The defines above have the default values, the new functions have to had the
 * same signature.

 * To set a value delete callback, you have to define the macro BT_VALUE_DELETE
 * before including this file and set it to a function with the
 * Value_Delete_Callback signature
 */

#ifdef __cplusplus
extern "C" {
#endif

#if !defined(_XOPEN_SOURCE) || _XOPEN_SOURCE < 500
#undef _XOPEN_SOURCE
#define _XOPEN_SOURCE 500
#endif

#if !defined(_POSIX_C_SOURCE) || _POSIX_C_SOURCE < 200809L
#undef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#endif

#ifndef BT_H_
#define BT_H_

#include <stddef.h>

typedef struct BT BT;
typedef void (*Value_Delete_Callback)(void *);
/* Predicate for bt_del_if: return non-zero to delete current node.
 * Callback must not mutate tree structure; violating this causes undefined behavior.
 */
typedef int (*BT_Del_If_Callback)(const char *key, void *value, void *ctx);

/* CRUD Data structure (Create, Read, Update and Delete) */
extern void bt_add(BT *, const char *key, void *value); /* Add or replace a value with a given a key */
extern void *bt_get(BT *, const char *key);             /* Get a value with a given a key, or NULL */
extern void bt_del(BT *, const char *key);              /* Delete a value with a given key */
extern size_t bt_del_if(BT *, BT_Del_If_Callback, void *ctx); /* Delete values matching predicate; returns removed count */
extern void bt_destroy(BT *);                           /* Destroy the tree */
extern char *bt_get_key_addr(BT *, const char *key);    /* Get the address of the key that matches key or NULL */

/* In-order walk, smallest key first. A walk keeps no state of its own, so
 * walks can nest and run on several trees at once. Don't add or delete while
 * walking: that moves entries between nodes. */
extern BT *bt_first(BT *);     /* The first entry, or NULL if the tree is empty */
extern BT *bt_next(BT *node);  /* The entry after NODE, or NULL */
#define for_bt_each(_it_, tree_ptr) for ((_it_) = bt_first((tree_ptr)); (_it_); (_it_) = bt_next((_it_)))

typedef enum BT_Color {
        BT_C_NONE,
        BT_C_RED,
        BT_C_BLACK,
} BT_Color;

struct BT {
        char *key;
        void *value;
        BT *right;
        BT *left;
        BT *parent;
        BT_Color color;
};

#endif // !BT_H_

#ifdef BT_IMPLEMENTATION

#ifndef BT_COMPARE
#define BT_COMPARE strcmp
#endif

#ifndef BT_STRDUP
#define BT_STRDUP strdup
#endif

#ifndef BT_CALLOC
#define BT_CALLOC calloc
#endif

#include <assert.h>
#include <stdlib.h>
#include <string.h>

static void
node_set(BT *node, const char *key, void *value, BT *parent)
{
        node->parent = parent;
        node->key = BT_STRDUP(key);
        node->value = value;
        node->color = BT_C_RED;
        node->left = node->right = 0;
}

static BT *
bt_rotate_left(BT *node)
{
        BT *new_root = node->right;
        assert(new_root);

        if (node->parent) {
                BT *parent = node->parent;
                BT *moved = new_root->left;

                new_root->parent = parent;
                if (parent->left == node)
                        parent->left = new_root;
                else
                        parent->right = new_root;

                new_root->left = node;
                node->parent = new_root;
                node->right = moved;
                if (moved) moved->parent = node;
                return new_root;
        }

        /* In-place rotation when node is the root object passed by the user. */
        BT *a = node->left;
        BT *b = new_root->left;
        BT *c = new_root->right;

        char *node_key = node->key;
        void *node_value = node->value;
        BT_Color node_color = node->color;

        node->key = new_root->key;
        node->value = new_root->value;
        node->color = new_root->color;

        new_root->key = node_key;
        new_root->value = node_value;
        new_root->color = node_color;

        new_root->left = a;
        if (a) a->parent = new_root;
        new_root->right = b;
        if (b) b->parent = new_root;
        new_root->parent = node;

        node->left = new_root;
        node->right = c;
        if (c) c->parent = node;
        return node;
}

static BT *
bt_rotate_right(BT *node)
{
        BT *new_root = node->left;
        assert(new_root);

        if (node->parent) {
                BT *parent = node->parent;
                BT *moved = new_root->right;

                new_root->parent = parent;
                if (parent->left == node)
                        parent->left = new_root;
                else
                        parent->right = new_root;

                new_root->right = node;
                node->parent = new_root;
                node->left = moved;
                if (moved) moved->parent = node;
                return new_root;
        }

        /* In-place rotation when node is the root object passed by the user. */
        BT *a = new_root->left;
        BT *b = new_root->right;
        BT *c = node->right;

        char *node_key = node->key;
        void *node_value = node->value;
        BT_Color node_color = node->color;

        node->key = new_root->key;
        node->value = new_root->value;
        node->color = new_root->color;

        new_root->key = node_key;
        new_root->value = node_value;
        new_root->color = node_color;

        new_root->left = b;
        if (b) b->parent = new_root;
        new_root->right = c;
        if (c) c->parent = new_root;
        new_root->parent = node;

        node->left = a;
        if (a) a->parent = node;
        node->right = new_root;
        return node;
}

static int
bt_is_red(BT *node)
{
        return node && node->key && node->color == BT_C_RED;
}

static BT *
bt_grandparent(BT *node)
{
        return (node && node->parent) ? node->parent->parent : NULL;
}

static void
bt_insert_fixup(BT *tree, BT *node)
{
        while (node && node->parent && node->parent->color == BT_C_RED) {
                BT *parent = node->parent;
                BT *grandparent = bt_grandparent(node);
                if (!grandparent) break;

                if (parent == grandparent->left) {
                        BT *uncle = grandparent->right;
                        if (bt_is_red(uncle)) {
                                parent->color = BT_C_BLACK;
                                uncle->color = BT_C_BLACK;
                                grandparent->color = BT_C_RED;
                                node = grandparent;
                                continue;
                        }
                        if (node == parent->right) {
                                node = parent;
                                bt_rotate_left(node);
                                parent = node->parent;
                                grandparent = bt_grandparent(node);
                                if (!parent || !grandparent) break;
                        }
                        parent->color = BT_C_BLACK;
                        grandparent->color = BT_C_RED;
                        bt_rotate_right(grandparent);
                        continue;
                } else {
                        BT *uncle = grandparent->left;
                        if (bt_is_red(uncle)) {
                                parent->color = BT_C_BLACK;
                                uncle->color = BT_C_BLACK;
                                grandparent->color = BT_C_RED;
                                node = grandparent;
                                continue;
                        }
                        if (node == parent->left) {
                                node = parent;
                                bt_rotate_right(node);
                                parent = node->parent;
                                grandparent = bt_grandparent(node);
                                if (!parent || !grandparent) break;
                        }
                        parent->color = BT_C_BLACK;
                        grandparent->color = BT_C_RED;
                        bt_rotate_left(grandparent);
                        continue;
                }
        }

        tree->color = BT_C_BLACK;
}

static BT *
bt_add_new_node(BT *tree, const char *key, void *value)
{
        BT *node = tree;
        for (;;) {
                int cmp = BT_COMPARE(node->key, key);

                if (cmp > 0) {
                        if (!node->left) {
                                node->left = (BT *) BT_CALLOC(1, sizeof(BT));
                                node->left->parent = node;
                        }
                        node = node->left;
                }

                if (cmp < 0) {
                        if (!node->right) {
                                node->right = (BT *) BT_CALLOC(1, sizeof(BT));
                                node->right->parent = node;
                        }
                        node = node->right;
                }

                if (cmp == 0) {
/*                   */ #ifdef BT_VALUE_DELETE
                        BT_VALUE_DELETE(node->value);
/*                   */ #endif
                        node->value = value;
                        return NULL;
                }

                if (node->key == 0) {
                        node_set(node, key, value, node->parent);
                        return node;
                }
        }
}

void
bt_add(BT *tree, const char *key, void *value)
{
        if (!tree->key) {
                node_set(tree, key, value, NULL);
                tree->color = BT_C_BLACK;
                return;
        }

        BT *inserted = bt_add_new_node(tree, key, value);
        if (inserted) bt_insert_fixup(tree, inserted);
}

static BT *
bt_node_get(BT *tree, const char *key)
{
        BT *node = tree;
        int cmp;
        for (;;) {
                if (!node || !node->key) return NULL;
                cmp = BT_COMPARE(node->key, key);
                if (cmp > 0) node = node->left;
                if (cmp < 0) node = node->right;
                if (cmp == 0) return node;
        }
}

static void
bt_release_pair(char *key, void *value)
{
        (void) value;
/*   */ #ifdef BT_VALUE_DELETE
        BT_VALUE_DELETE(value);
/*   */ #endif
        if (key) free(key);
}

static void
bt_release_entry(BT *node)
{
        bt_release_pair(node->key, node->value);
        node->key = NULL;
        node->value = NULL;
}

static BT *
bt_node_min(BT *node)
{
        while (node && node->left) node = node->left;
        return node;
}

char *
bt_get_key_addr(BT *tree, const char *key)
{
        BT *node = bt_node_get(tree, key);
        return node ? node->key : NULL;
}

/* Rotate at NODE, and return where NODE's entry is afterwards: NODE itself,
 * or, when NODE is the root object (rotated in place, see bt_rotate_left),
 * the child that took its place */
static BT *
bt_rotate_left_at(BT *node)
{
        BT *right = node->right;
        bt_rotate_left(node);
        return node->parent ? node : right;
}

static BT *
bt_rotate_right_at(BT *node)
{
        BT *left = node->left;
        bt_rotate_right(node);
        return node->parent ? node : left;
}

/* X (maybe NULL), a child of PARENT, took the place of a black node that was
 * removed: its subtree is a black short. Recolor and rotate until the tree is
 * a red-black tree again. */
static void
bt_delete_fixup(BT *tree, BT *x, BT *parent)
{
        while (x != tree && !bt_is_red(x)) {
                if (x == parent->left) {
                        BT *w = parent->right; /* never NULL: its side has a black more */
                        if (bt_is_red(w)) {
                                w->color = BT_C_BLACK;
                                parent->color = BT_C_RED;
                                parent = bt_rotate_left_at(parent);
                                w = parent->right;
                        }
                        if (!bt_is_red(w->left) && !bt_is_red(w->right)) {
                                w->color = BT_C_RED;
                                x = parent;
                                parent = x->parent;
                                continue;
                        }
                        if (!bt_is_red(w->right)) {
                                w->left->color = BT_C_BLACK;
                                w->color = BT_C_RED;
                                bt_rotate_right(w); /* w has a parent: not in place */
                                w = parent->right;
                        }
                        w->color = parent->color;
                        parent->color = BT_C_BLACK;
                        w->right->color = BT_C_BLACK;
                        bt_rotate_left_at(parent);
                } else {
                        BT *w = parent->left;
                        if (bt_is_red(w)) {
                                w->color = BT_C_BLACK;
                                parent->color = BT_C_RED;
                                parent = bt_rotate_right_at(parent);
                                w = parent->left;
                        }
                        if (!bt_is_red(w->left) && !bt_is_red(w->right)) {
                                w->color = BT_C_RED;
                                x = parent;
                                parent = x->parent;
                                continue;
                        }
                        if (!bt_is_red(w->left)) {
                                w->right->color = BT_C_BLACK;
                                w->color = BT_C_RED;
                                bt_rotate_left(w);
                                w = parent->left;
                        }
                        w->color = parent->color;
                        parent->color = BT_C_BLACK;
                        w->left->color = BT_C_BLACK;
                        bt_rotate_right_at(parent);
                }
                x = tree;
        }
        if (x) x->color = BT_C_BLACK;
}

void
bt_del(BT *tree, const char *key)
{
        BT *node = bt_node_get(tree, key);
        if (!node) return;

        char *removed_key = node->key;
        void *removed_value = node->value;

        /* With two children, the node takes its successor's entry, and the
         * successor, which has at most one child, is removed instead */
        BT *y = node;
        if (node->left && node->right) {
                y = bt_node_min(node->right);
                node->key = y->key;
                node->value = y->value;
        }
        BT *x = y->left ? y->left : y->right;

        if (!y->parent) {
                /* The root object stays. Its only child, if any, is a red
                 * leaf: the root takes its entry. */
                if (x) {
                        y->key = x->key;
                        y->value = x->value;
                        y->left = x->left;
                        y->right = x->right;
                        if (y->left) y->left->parent = y;
                        if (y->right) y->right->parent = y;
                        free(x);
                        y->color = BT_C_BLACK;
                } else {
                        y->key = NULL;
                        y->value = NULL;
                        y->color = BT_C_NONE;
                }
                bt_release_pair(removed_key, removed_value);
                return;
        }

        BT *parent = y->parent;
        if (parent->left == y)
                parent->left = x;
        else
                parent->right = x;
        if (x) x->parent = parent;
        if (y->color == BT_C_BLACK) bt_delete_fixup(tree, x, parent);
        free(y);
        bt_release_pair(removed_key, removed_value);
}

size_t
bt_del_if(BT *tree, BT_Del_If_Callback predicate, void *ctx)
{
        if (!tree || !predicate || !tree->key) return 0;

        /* Deleting rotates the tree, so the keys to delete are found first */
        size_t count = 0, cap = 0;
        char **keys = NULL;
        for (BT *node = bt_first(tree); node; node = bt_next(node)) {
                if (!predicate(node->key, node->value, ctx)) continue;
                if (count == cap) {
                        cap = cap ? cap * 2 : 8;
                        keys = (char **) realloc(keys, cap * sizeof *keys);
                        assert(keys);
                }
                keys[count++] = BT_STRDUP(node->key);
        }
        for (size_t i = 0; i < count; i++) {
                bt_del(tree, keys[i]);
                free(keys[i]);
        }
        free(keys);
        return count;
}

void *
bt_get(BT *tree, const char *key)
{
        BT *node = bt_node_get(tree, key);
        return node == NULL ? NULL : node->value;
}

BT *
bt_first(BT *tree)
{
        if (!tree || !tree->key) return NULL;
        while (tree->left) tree = tree->left;
        return tree;
}

BT *
bt_next(BT *node)
{
        if (node->right) {
                node = node->right;
                while (node->left) node = node->left;
                return node;
        }
        while (node->parent && node == node->parent->right) node = node->parent;
        return node->parent;
}

void
bt_destroy(BT *node)
{
        if (!node) return;
        if (node->left) {
                bt_destroy(node->left);
                free(node->left);
        }
        if (node->right) {
                bt_destroy(node->right);
                free(node->right);
        }
        bt_release_entry(node);
        node->parent = NULL;
        node->left = NULL;
        node->right = NULL;
        node->color = BT_C_NONE;
}

#endif // !BT_IMPLEMENTATION

#ifdef __cplusplus
}
#endif
