#ifndef STABLE_QSORT_H
#define STABLE_QSORT_H

#include <string.h>
#include <vector>

// qsort() that is the same everywhere: elements that compare equal keep their
// order, and the comparisons are those of glibc's merge sort. The C library may
// sort equal elements in any order (Windows does), and some of the functions
// that compare here do not tell all that differ, so that pages were read
// otherwise there.
inline void stable_qsort_part(char *base, size_t count, size_t size, int (*compare)(const void *, const void *),
                              char *buffer)
{
	if (count < 2)
		return;
	const size_t half = count / 2;
	char *a = base, *b = base + half * size, *to = buffer;
	const char *aEnd = b, *bEnd = base + count * size;
	stable_qsort_part(a, half, size, compare, buffer);
	stable_qsort_part(b, count - half, size, compare, buffer);
	while (a < aEnd && b < bEnd) {
		char *&from = compare(a, b) <= 0 ? a : b;
		memcpy(to, from, size);
		from += size;
		to += size;
	}
	memcpy(to, a, aEnd - a);	// what is left of b is in its place
	to += aEnd - a;
	memcpy(base, buffer, to - buffer);
}

inline void stable_qsort(void *base, size_t count, size_t size, int (*compare)(const void *, const void *))
{
	std::vector<char> buffer(count * size);
	stable_qsort_part((char *)base, count, size, compare, buffer.data());
}

#endif
