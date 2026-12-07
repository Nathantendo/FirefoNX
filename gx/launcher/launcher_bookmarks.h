/*
 * Launcher bookmarks (sites.ini next to the NRO), shared by UIs.
 */
#ifndef GX_LAUNCHER_BOOKMARKS_H
#define GX_LAUNCHER_BOOKMARKS_H

#include <stddef.h>

#define GX_BOOKMARK_MAX 32

struct gx_bookmark {
	char name[64];
	char url[512];
	int full_screen;
	int control_mode; /* 0 browser, 1 keyboard & mouse, 2 controller */
	int portrait;
};

void gx_bookmarks_reload(void);

int gx_bookmark_count(void);
const struct gx_bookmark *gx_bookmark_get(int index);

/* Sanitizes tab/newline in strings. Returns 0 on success. */
int gx_bookmark_set(int index, const struct gx_bookmark *entry);
int gx_bookmark_add(const struct gx_bookmark *entry);
int gx_bookmark_remove(int index);

void gx_bookmark_apply_launch_flags(int index);

const char *gx_bookmark_mode_label(int mode);

#endif