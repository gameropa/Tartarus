#ifndef TARTARUS_HEAP_H
#define TARTARUS_HEAP_H

#include <tartarus/compiler.h>
#include <tartarus/int_types.h>
#include <tartarus/minmax.h>

#define DEFINE_HEAP(type, name) \
	struct name {           \
		usize size;     \
		usize cap;      \
		type *buf;      \
	}

static __always_inline usize __heap_get_par(usize idx)
{
	return (idx - 1) / 2;
}

static __always_inline usize __heap_lchild(usize idx)
{
	return 2 * idx + 1;
}

static __always_inline usize __heap_rchild(usize idx)
{
	return 2 * idx + 2;
}

/* PEEK */

#define HEAP_PEEK(heap) ((heap)->buf[0])

/* SIFT DOWN */

#define __HEAP_SIFT_DOWN_IMPL(heap, idx, cmp_fn, uh, ui, ulc, urc, uridx) \
	do {                                                              \
		typeof(heap) uh = (heap);                                 \
		usize ui = (idx);                                         \
		for (;;) {                                                \
			usize ulc = __heap_lchild(ui);                    \
			usize urc = __heap_rchild(ui);                    \
			usize uridx = ui;                                 \
			if (ulc < uh->size &&                             \
			    cmp_fn(&uh->buf[uridx], &uh->buf[ulc]))       \
				uridx = ulc;                              \
			if (urc < uh->size &&                             \
			    cmp_fn(&uh->buf[uridx], &uh->buf[urc]))       \
				uridx = urc;                              \
			if (uridx == ui)                                  \
				break;                                    \
			ptr_swap(&uh->buf[ui], &uh->buf[uridx]);          \
			ui = uridx;                                       \
		}                                                         \
	} while (0)

#define __HEAP_SIFT_DOWN(heap, idx, cmp_fn)                       \
	__HEAP_SIFT_DOWN_IMPL(heap, idx, cmp_fn, __UNIQUE_ID(h_), \
			      __UNIQUE_ID(i_), __UNIQUE_ID(lc_),  \
			      __UNIQUE_ID(rc_), __UNIQUE_ID(ridx_))

/* SIFT UP */

#define __HEAP_SIFT_UP_IMPL(heap, idx, cmp_fn, uh, ui, unidx)               \
	do {                                                                \
		typeof(heap) uh = (heap);                                   \
		usize ui = (idx);                                           \
		usize unidx;                                                \
		while (ui && cmp_fn(&uh->buf[(unidx = __heap_get_par(ui))], \
				    &uh->buf[ui])) {                        \
			ptr_swap(&uh->buf[ui], &uh->buf[unidx]);            \
			ui = unidx;                                         \
		}                                                           \
	} while (0)

#define __HEAP_SIFT_UP(heap, idx, cmp_fn)                       \
	__HEAP_SIFT_UP_IMPL(heap, idx, cmp_fn, __UNIQUE_ID(h_), \
			    __UNIQUE_ID(i_), __UNIQUE_ID(nidx_))

/* INSERT */

#define __HEAP_INSERT_IMPL(heap, elem, cmp_fn, uh, uok, ui) \
	({                                                  \
		typeof(heap) uh = (heap);                   \
		bool uok = false;                           \
		if (likely(uh->size < uh->cap)) {           \
			usize ui = uh->size++;              \
			uh->buf[ui] = (elem);               \
			__HEAP_SIFT_UP(uh, ui, cmp_fn);     \
			uok = true;                         \
		}                                           \
		uok;                                        \
	})

#define HEAP_INSERT(heap, elem, cmp_fn)                         \
	__HEAP_INSERT_IMPL(heap, elem, cmp_fn, __UNIQUE_ID(h_), \
			   __UNIQUE_ID(ok_), __UNIQUE_ID(i_))

/* POP */

#define __HEAP_POP_IMPL(heap, out_ptr, cmp_fn, uh, uout, uok)    \
	({                                                       \
		typeof(heap) uh = (heap);                        \
		typeof(uh->buf) uout = (out_ptr);                \
		bool uok = false;                                \
		if (likely(uh->size > 0)) {                      \
			if (uout)                                \
				*uout = uh->buf[0];              \
			--uh->size;                              \
			if (uh->size > 0) {                      \
				uh->buf[0] = uh->buf[uh->size];  \
				__HEAP_SIFT_DOWN(uh, 0, cmp_fn); \
			}                                        \
			uok = true;                              \
		}                                                \
		uok;                                             \
	})

#define HEAP_POP(heap, out_ptr, cmp_fn)                         \
	__HEAP_POP_IMPL(heap, out_ptr, cmp_fn, __UNIQUE_ID(h_), \
			__UNIQUE_ID(out_), __UNIQUE_ID(ok_))

/* REMOVE BY INDEX */

#define __HEAP_REMOVE_IDX_IMPL(heap, idx, out_ptr, cmp_fn, uh, uout, uok, ui) \
	({                                                                    \
		typeof(heap) uh = (heap);                                     \
		typeof(uh->buf) uout = (out_ptr);                             \
		usize ui = (idx);                                             \
		bool uok = false;                                             \
		if (ui < uh->size) {                                          \
			if (uout)                                             \
				*uout = uh->buf[ui];                          \
			--uh->size;                                           \
			if (ui < uh->size) {                                  \
				uh->buf[ui] = uh->buf[uh->size];              \
				if (ui > 0 &&                                 \
				    cmp_fn(&uh->buf[__heap_get_par(ui)],      \
					   &uh->buf[ui]))                     \
					__HEAP_SIFT_UP(uh, ui, cmp_fn);       \
				else                                          \
					__HEAP_SIFT_DOWN(uh, ui, cmp_fn);     \
			}                                                     \
			uok = true;                                           \
		}                                                             \
		uok;                                                          \
	})

#define HEAP_REMOVE_IDX(heap, idx, out_ptr, cmp_fn)                         \
	__HEAP_REMOVE_IDX_IMPL(heap, idx, out_ptr, cmp_fn, __UNIQUE_ID(h_), \
			       __UNIQUE_ID(out_), __UNIQUE_ID(ok_),         \
			       __UNIQUE_ID(i_))

/* REMOVE BY KEY */

#define __HEAP_REMOVE_IMPL(heap, key, out_ptr, cmp_fn, key_fn, uh, ui, uok) \
	({                                                                  \
		typeof(heap) uh = (heap);                                   \
		usize ui;                                                   \
		bool uok = false;                                           \
		for (ui = 0; ui < uh->size; ++ui) {                         \
			if (key_fn(&uh->buf[ui]) == (key)) {                \
				uok = HEAP_REMOVE_IDX(uh, ui, out_ptr,      \
						      cmp_fn);              \
				break;                                      \
			}                                                   \
		}                                                           \
		uok;                                                        \
	})

#define HEAP_REMOVE(heap, key, out_ptr, cmp_fn, key_fn)        \
	__HEAP_REMOVE_IMPL(heap, key, out_ptr, cmp_fn, key_fn, \
			   __UNIQUE_ID(h_), __UNIQUE_ID(i_), __UNIQUE_ID(ok_))

/* HEAPIFY */

#define __HEAP_HEAPIFY_IMPL(heap, cmp_fn, uh, ui)                     \
	do {                                                          \
		typeof(heap) uh = (heap);                             \
		if (uh->size > 1) {                                   \
			for (usize ui = uh->size / 2; ui > 0; --ui)   \
				__HEAP_SIFT_DOWN(uh, ui - 1, cmp_fn); \
		}                                                     \
	} while (0)

#define HEAP_HEAPIFY(heap, cmp_fn) \
	__HEAP_HEAPIFY_IMPL(heap, cmp_fn, __UNIQUE_ID(h_), __UNIQUE_ID(i_))

/* UPDATE */

#define __HEAP_UPDATE_IMPL(heap, idx, cmp_fn, uh, ui)                      \
	do {                                                               \
		typeof(heap) uh = (heap);                                  \
		usize ui = (idx);                                          \
		if (ui < uh->size) {                                       \
			if (ui > 0 && cmp_fn(&uh->buf[__heap_get_par(ui)], \
					     &uh->buf[ui]))                \
				__HEAP_SIFT_UP(uh, ui, cmp_fn);            \
			else                                               \
				__HEAP_SIFT_DOWN(uh, ui, cmp_fn);          \
		}                                                          \
	} while (0)

#define HEAP_UPDATE(heap, idx, cmp_fn) \
	__HEAP_UPDATE_IMPL(heap, idx, cmp_fn, __UNIQUE_ID(h_), __UNIQUE_ID(i_))

#endif /* TARTARUS_HEAP_H */
