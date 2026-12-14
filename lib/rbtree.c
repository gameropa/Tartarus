#include <tartarus/int_types.h>
#include <tartarus/rbtree.h>
#include <tartarus/compiler.h>

#ifndef PREFETCH_LOC
#define PREFETCH_LOC 2
#endif

#ifndef PREFETCH_ACTIVE
#define PREFETCH_ACTIVE 1
#endif

enum : u64 {
	RB_RED = 0,
	RB_BLACK = 1,
};

static inline void ___rb_change_color(struct rb_node *node, u64 col)
{
	node->parent_color = (node->parent_color & ~1ULL) | col;
}

static inline void __rb_set_red(struct rb_node *node)
{
	___rb_change_color(node, RB_RED);
}

static inline void __rb_set_black(struct rb_node *node)
{
	___rb_change_color(node, RB_BLACK);
}

static inline u64 __rb_get_color(const struct rb_node *node)
{
	return node->parent_color & 1;
}

static inline bool __rb_is_red(const struct rb_node *node)
{
	return node && !__rb_get_color(node);
}

static inline bool __rb_is_black(const struct rb_node *node)
{
	return !node || __rb_get_color(node);
}

static inline void __rb_set_parent(struct rb_node *node,
				   const struct rb_node *par)
{
	node->parent_color = (u64)par | (node->parent_color & 1);
}

static inline struct rb_node *__rb_get_parent(const struct rb_node *node)
{
	return (struct rb_node *)(node->parent_color & ~1ULL);
}

static inline void __rb_rotr(struct rb_node **root, struct rb_node *node)
{
	if (unlikely(node == NULL || node->left == NULL))
		return;

	struct rb_node *lc = node->left, *p = __rb_get_parent(node);

	node->left = lc->right;
	if (lc->right != NULL)
		__rb_set_parent(lc->right, node);

	lc->right = node;
	__rb_set_parent(node, lc);
	__rb_set_parent(lc, p);

	if (unlikely(p == NULL))
		*root = lc;
	else if (node == p->left)
		p->left = lc;
	else
		p->right = lc;
}

static inline void __rb_rotl(struct rb_node **root, struct rb_node *node)
{
	if (unlikely(node == NULL || node->right == NULL))
		return;

	struct rb_node *rc = node->right, *p = __rb_get_parent(node);

	node->right = rc->left;
	if (rc->left != NULL)
		__rb_set_parent(rc->left, node);

	rc->left = node;
	__rb_set_parent(node, rc);
	__rb_set_parent(rc, p);

	if (unlikely(p == NULL))
		*root = rc;
	else if (node == p->right)
		p->right = rc;
	else
		p->left = rc;
}

/**
 * @note @cld must match a child of @par.
 */
static inline void __rb_replace_child(struct rb_node **root,
				      struct rb_node *par, struct rb_node *cld,
				      struct rb_node *ncld)
{
	if (cld == *root)
		*root = ncld;
	else if (par->left == cld)
		par->left = ncld;
	else if (par->right == cld)
		par->right = ncld;
	if (ncld)
		__rb_set_parent(ncld, par);
}

/**
 * @note @node must have a right child.
 */
static inline struct rb_node *__rb_inorder_suc(const struct rb_node *node)
{
	struct rb_node *tmp = node->right;
	while (tmp->left != NULL) {
		tmp = tmp->left;
	}
	return (struct rb_node *)tmp;
}

/**
 * @note @node must have a left child.
 */
static inline struct rb_node *__rb_inorder_pred(const struct rb_node *node)
{
	struct rb_node *tmp = node->left;
	while (tmp->right != NULL) {
		tmp = tmp->right;
	}
	return (struct rb_node *)tmp;
}

static __always_inline void __fix_insert(struct rb_node **root,
					 struct rb_node *node)
{
	struct rb_node *tmp = node;
	for (;;) {
		struct rb_node *p = __rb_get_parent(tmp);
		if (!p || __rb_is_black(p))
			break;

		struct rb_node *g, *u;
		g = __rb_get_parent(p);
		u = g->left != p ? g->left : g->right;

		if (u && __rb_is_red(u)) {
			__rb_set_black(p);
			__rb_set_black(u);
			__rb_set_red(g);
			tmp = g;
		} else {
			if (p == g->left) {
				if (tmp == p->right) {
					tmp = p;
					__rb_rotl(root, tmp);
				}
				p = __rb_get_parent(tmp);
				__rb_set_black(p);
				g = __rb_get_parent(p);
				__rb_set_red(g);
				__rb_rotr(root, g);
			} else {
				if (tmp == p->left) {
					tmp = p;
					__rb_rotr(root, tmp);
				}
				p = __rb_get_parent(tmp);
				__rb_set_black(p);
				g = __rb_get_parent(p);
				__rb_set_red(g);
				__rb_rotl(root, g);
			}
			break;
		}
	}
	__rb_set_black(*root);
}

static __always_inline void
__rb_fix_erase(struct rb_node **root, struct rb_node *node, struct rb_node *par)
{
	struct rb_node *x = node;
	/* s = sibling, in = inner child of s, out = outer cld of s */
	struct rb_node *s, *in, *out;

	while (x != *root && __rb_is_black(x)) {
		struct rb_node *pl = par->left, *pr = par->right;
		bool rotl = x == pl;

		s = rotl ? pr : pl;

		if (__rb_is_red(s)) {
			__rb_set_black(s);
			__rb_set_red(par);
			if (rotl)
				__rb_rotl(root, par);
			else
				__rb_rotr(root, par);
			continue;
		}

		in = rotl ? s->left : s->right;
		out = rotl ? s->right : s->left;

		if (__rb_is_black(in) && __rb_is_black(out)) {
			__rb_set_red(s);
			if (__rb_is_red(par)) {
				__rb_set_black(par);
				break;
			}
			x = par;
			par = __rb_get_parent(par);
			continue;
		}
		if (__rb_is_black(out)) {
			if (rotl)
				__rb_rotr(root, s);
			else
				__rb_rotl(root, s);
			__rb_set_black(in);
			__rb_set_red(s);
			s = in;
			out = rotl ? s->right : s->left;
		}
		if (rotl)
			__rb_rotl(root, par);
		else
			__rb_rotr(root, par);
		___rb_change_color(s, __rb_get_color(par));
		__rb_set_black(par);
		__rb_set_black(out);
		x = *root;
		break;
	}
	if (x != NULL)
		__rb_set_black(x);
}

bool rb_insert(struct rb_node **root, struct rb_node *node, rb_getkey_fn getkey)
{
	node->left = NULL;
	node->right = NULL;
	__rb_set_red(node);

	if (unlikely(*root == NULL)) {
		*root = node;
		__rb_set_parent(node, NULL);
		__rb_set_black(node);
		return true;
	}

	struct rb_node *tmp = *root;
	u64 key = getkey(node);

	for (;;) {
		u64 tmpkey = getkey(tmp);
		if (key < tmpkey) {
			if (tmp->left == NULL) {
				tmp->left = node;
				__rb_set_parent(node, tmp);
				break;
			}
			tmp = tmp->left;
		} else if (key > tmpkey) {
			if (tmp->right == NULL) {
				tmp->right = node;
				__rb_set_parent(node, tmp);
				break;
			}
			tmp = tmp->right;
		} else
			return false;
#if PREFETCH_ACTIVE
		prefetch_r(tmp->left, PREFETCH_LOC);
		prefetch_r(tmp->right, PREFETCH_LOC);
#endif
	}
	__fix_insert(root, node);
	return true;
}

struct rb_node *rb_search(struct rb_node *root, u64 key, rb_getkey_fn getkey)
{
	struct rb_node *tmp = root;

	while (tmp != NULL) {
		u64 tmpkey = getkey(tmp);
		if (key == tmpkey)
			return tmp;
		tmp = (key < tmpkey) ? tmp->left : tmp->right;
	}
	return NULL;
}

void rb_erase_node(struct rb_node **root, struct rb_node *node)
{
	bool isblack = __rb_is_black(node);
	struct rb_node *p = __rb_get_parent(node);
	/* node that may become double black and its parent */
	struct rb_node *x, *xp;

	/* node is leaf */
	if (node->left == NULL && node->right == NULL) {
		__rb_replace_child(root, p, node, NULL);
		x = NULL;
		xp = p;
	}
	/* node has 1 child */
	else if ((node->left == NULL) ^ (node->right == NULL)) {
		struct rb_node *c = node->left != NULL ? node->left :
							 node->right;
		__rb_replace_child(root, p, node, c);

		if (isblack) {
			__rb_set_black(c);
			return;
		}
		x = c;
		xp = p;
	}
	/* node has 2 children */
	else {
		struct rb_node *suc = __rb_inorder_suc(node);
		isblack = __rb_is_black(suc);

		struct rb_node *sucp = __rb_get_parent(suc);
		struct rb_node *sucr = suc->right;

		if (sucp == node) {
			xp = suc;
		} else {
			__rb_replace_child(root, sucp, suc, sucr);
			suc->right = node->right;
			__rb_set_parent(suc->right, suc);
			xp = sucp;
		}

		suc->left = node->left;
		__rb_set_parent(suc->left, suc);

		___rb_change_color(suc, __rb_get_color(node));
		__rb_replace_child(root, p, node, suc);
		x = sucr;
	}

	if (isblack)
		__rb_fix_erase(root, x, xp);
}

struct rb_node *rb_erase(struct rb_node **root, u64 key, rb_getkey_fn getkey)
{
	struct rb_node *node = rb_search(*root, key, getkey);
	if (node)
		rb_erase_node(root, node);
	return node;
}

struct rb_node *rb_first(const struct rb_node *root)
{
	if (unlikely(root == NULL))
		return NULL;

	while (root->left != NULL)
		root = root->left;
	return (struct rb_node *)root;
}

struct rb_node *rb_last(const struct rb_node *root)
{
	if (unlikely(root == NULL))
		return NULL;

	while (root->right != NULL)
		root = root->right;
	return (struct rb_node *)root;
}

struct rb_node *rb_next(const struct rb_node *node)
{
	if (unlikely(node == NULL))
		return NULL;

	if (node->right != NULL)
		return __rb_inorder_suc(node);

	struct rb_node *p;
	while ((p = __rb_get_parent(node)) != NULL && node == p->right)
		node = p;
	return p;
}

struct rb_node *rb_prev(const struct rb_node *node)
{
	if (unlikely(node == NULL))
		return NULL;

	if (node->left != NULL)
		return __rb_inorder_pred(node);

	struct rb_node *p;
	while ((p = __rb_get_parent(node)) != NULL && node == p->left)
		node = p;
	return p;
}
