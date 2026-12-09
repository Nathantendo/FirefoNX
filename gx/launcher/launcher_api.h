/*
 * Shared launcher logic (settings, launch.txt, browser handoff) for both the
 * framebuffer UI and the Borealis UI.
 */
#ifndef GX_LAUNCHER_API_H
#define GX_LAUNCHER_API_H

#include <stddef.h>
#include "../keys.h"

#define GX_THEME_FOLLOW_SYSTEM 0
#define GX_THEME_LIGHT 1
#define GX_THEME_DARK 2

#define GX_UPDATE_CHANNEL_STABLE 0
#define GX_UPDATE_CHANNEL_NIGHTLY 1

struct gx_launcher_settings {
	int diagnostics;
	int async_disk;
	int priorities;
	int keys[GX_INPUTS];
	int check_updates;
	int update_channel;
	char installed_release_tag[32];
	int installed_release_channel;
	int hires;
	int multiprocess;
	int profile_mb;
	int theme_mode;
};

struct gx_launcher_settings *gx_launcher_settings(void);

void gx_launcher_load_settings(void);
void gx_launcher_save_settings(void);
/* 1 if the launcher should use the dark Borealis theme, 0 for light. */
int gx_launcher_use_dark_theme(void);

/* One-time cleanup (stale launch.txt, old artifacts). */
int gx_launcher_preflight(void);
/* Remove launch.txt and launch.txt.part next to the NRO. */
void gx_launcher_clear_launch_files(void);

int gx_launcher_ask(const char *header, const char *hint, const char *initial, char *out, size_t len);
void gx_launcher_to_url(const char *in, char *out, size_t len);

void gx_launcher_clear_go_flags(void);
void gx_launcher_set_go_private(int on);
void gx_launcher_set_go_tv(int on);
void gx_launcher_set_go_full(int on);
void gx_launcher_set_go_mode(int mode);
void gx_launcher_set_go_portrait(int on);

/* Writes launch.txt and asks the loader to restart as --browser. 0 on success. */
int gx_launcher_launch(const char *url);
const char *gx_launcher_last_error(void);

int gx_launcher_has_firefox_image(void);
/* Default -w @firefox.ext4 … line when launch.txt / programs.txt are absent. */
const char *gx_launcher_default_browser_command(void);

/* appdata.ini next to the NRO: one-time launcher prompts. */
int gx_launcher_has_seen_warning(void);
void gx_launcher_mark_warning_seen(void);

#ifdef GX_USE_BOREALIS
int launcher_main(int argc, char **argv);
#endif

#endif