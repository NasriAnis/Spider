#include "../test.h"
#include <int.h>
#include <kernel/alloc.h>
#include <mem.h>

TEST(kmalloc) {
	uint64_t *pt = kmalloc(100);
	char *pt2 = kmalloc(1000);

	if (pt == NULL || pt2 == NULL) {
		ASSERT("kmalloc returns a null pointer");
	}

	*pt = 1111;
	memcpy(pt2, "Spider", sizeof("Spider"));

	char *pt3 = kmalloc(sizeof("Spider"));
	ASSERT(pt3 != NULL);
	memcpy(pt3, pt2, sizeof("Spider"));

	ASSERT_EQ(*pt2, *pt3);

	kfree(pt);
	kfree(pt2);
}
