/*
 * Bookmarks persisted in sites.ini (name, url, full, mode, portrait).
 */
#include "launcher_bookmarks.h"
#include "../paths.h"
#include "launcher_api.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SITES_FILE gx_app_path("sites.ini")

static struct gx_bookmark bookmarks[GX_BOOKMARK_MAX];
static int bookmark_count;

static void clean_field(char *out, size_t room, const char *in)
{
	size_t n;

	if (!room)
		return;
	n = strnlen(in, room - 1);
	memcpy(out, in, n);
	out[n] = 0;
	for (char *p = out; *p; p++)
		if (*p == '\t' || *p == '\n' || *p == '\r')
			*p = ' ';
}

void gx_bookmarks_reload(void)
{
	FILE *f = fopen(SITES_FILE, "r");
	char line[700];

	bookmark_count = 0;
	while (f && bookmark_count < GX_BOOKMARK_MAX && fgets(line, sizeof(line), f)) {
		struct gx_bookmark *b = &bookmarks[bookmark_count];
		char *name = strtok(line, "\t\r\n");
		char *url = strtok(NULL, "\t\r\n");
		char *full = strtok(NULL, "\t\r\n");
		char *mode = strtok(NULL, "\t\r\n");
		char *portrait = strtok(NULL, "\t\r\n");

		if (!name || !url)
			continue;
		snprintf(b->name, sizeof(b->name), "%s", name);
		snprintf(b->url, sizeof(b->url), "%s", url);
		b->full_screen = full && atoi(full);
		b->control_mode = mode ? atoi(mode) : 1;
		if (b->control_mode < 0 || b->control_mode > 2)
			b->control_mode = 1;
		b->portrait = portrait && atoi(portrait);
		bookmark_count++;
	}
	if (f)
		fclose(f);
}

static int save_all(void)
{
	FILE *f = fopen(SITES_FILE, "w");

	for (int i = 0; f && i < bookmark_count; i++)
		fprintf(f, "%s\t%s\t%d\t%d\t%d\n", bookmarks[i].name, bookmarks[i].url,
			bookmarks[i].full_screen, bookmarks[i].control_mode, bookmarks[i].portrait);
	if (f) {
		fclose(f);
		return 0;
	}
	return -1;
}

int gx_bookmark_count(void)
{
	return bookmark_count;
}

const struct gx_bookmark *gx_bookmark_get(int index)
{
	if (index < 0 || index >= bookmark_count)
		return NULL;
	return &bookmarks[index];
}

int gx_bookmark_set(int index, const struct gx_bookmark *entry)
{
	struct gx_bookmark copy;

	if (!entry || index < 0 || index >= bookmark_count)
		return -1;
	if (!entry->name[0] || !entry->url[0])
		return -1;
	copy = *entry;
	clean_field(copy.name, sizeof(copy.name), copy.name);
	clean_field(copy.url, sizeof(copy.url), copy.url);
	if (copy.control_mode < 0 || copy.control_mode > 2)
		copy.control_mode = 1;
	bookmarks[index] = copy;
	return save_all();
}

int gx_bookmark_add(const struct gx_bookmark *entry)
{
	struct gx_bookmark copy;

	if (!entry || bookmark_count >= GX_BOOKMARK_MAX || !entry->name[0] || !entry->url[0])
		return -1;
	copy = *entry;
	clean_field(copy.name, sizeof(copy.name), copy.name);
	clean_field(copy.url, sizeof(copy.url), copy.url);
	if (copy.control_mode < 0 || copy.control_mode > 2)
		copy.control_mode = 1;
	bookmarks[bookmark_count++] = copy;
	return save_all();
}

int gx_bookmark_remove(int index)
{
	if (index < 0 || index >= bookmark_count)
		return -1;
	memmove(&bookmarks[index], &bookmarks[index + 1], (bookmark_count - index - 1) * sizeof(bookmarks[0]));
	bookmark_count--;
	return save_all();
}

void gx_bookmark_apply_launch_flags(int index)
{
	const struct gx_bookmark *b = gx_bookmark_get(index);

	gx_launcher_clear_go_flags();
	if (!b)
		return;
	gx_launcher_set_go_full(b->full_screen);
	gx_launcher_set_go_mode(b->control_mode);
	gx_launcher_set_go_portrait(b->portrait);
}

const char *gx_bookmark_mode_label(int mode)
{
	switch (mode) {
	case 1:
		return "Keyboard & mouse";
	case 2:
		return "Controller";
	default:
		return "Browser";
	}
}