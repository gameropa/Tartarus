#ifndef TARTARUS_STRING_H
#define TARTARUS_STRING_H

#include <tartarus/int_types.h>

/**
 * size : current size of the string in bytes.
 * cap : maximun size of the string buffer.
 * buf : pointer to the buffer where the ASCII string is stored.
 */
struct string_ascii {
	u64 size;
	u64 cap;
	u8 *buf;
};

/**
 * cpcnt : code point count
 * size : current size of the string in bytes.
 * cap : maximun capacity of the string buffer.
 * buf : pointer to the buffer where the UTF-8 string i stored.
 */
struct string_utf8 {
	u64 cpcnt;
	u64 size;
	u64 cap;
	u8 *buf;
};

#endif /* TARTARUS_STRING_H */
