#ifndef TARTARUS_RBTREE_TYPES_H
#define TARTARUS_RBTREE_TYPES_H

#include <tartarus/int_types.h>

struct rb_node {
	u64 parent_color;
	struct rb_node *right;
	struct rb_node *left;
} __attribute__((aligned(sizeof(long))));

#endif /* TARTARUS_RBTREE_TYPES_H */
