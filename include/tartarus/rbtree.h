#ifndef TARTARUS_RBTREE_H
#define TARTARUS_RBTREE_H

#include <tartarus/int_types.h>
#include <tartarus/rbtree_types.h>

typedef u64 (*rb_getkey_fn)(const struct rb_node *node);

bool rb_insert(struct rb_node **root, struct rb_node *node,
	       rb_getkey_fn getkey);

struct rb_node *rb_erase(struct rb_node **root, u64 key, rb_getkey_fn getkey);

void rb_erase_node(struct rb_node **root, struct rb_node *node);

struct rb_node *rb_search(struct rb_node *root, u64 key, rb_getkey_fn getkey);

struct rb_node *rb_first(const struct rb_node *root);

struct rb_node *rb_last(const struct rb_node *root);

struct rb_node *rb_next(const struct rb_node *node);

struct rb_node *rb_prev(const struct rb_node *node);

#define rb_for_each(pos, root)                                  \
	for (struct rb_node *pos = rb_first(root); pos != NULL; \
	     pos = rb_next(pos))

#define rb_for_each_rev(pos, root)                             \
	for (struct rb_node *pos = rb_last(root); pos != NULL; \
	     pos = rb_prev(pos))

#define rb_for_each_safe(pos, n, root)                                \
	for (struct rb_node *pos = rb_first(root), *n = rb_next(pos); \
	     pos != NULL; pos = n, n = rb_next(pos))

#endif /* TARTARUS_RBTREE_H */
