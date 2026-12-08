/*
 * paths - where the program is on the SD card, and its files next to it.
 */
#ifndef GX_PATHS_H
#define GX_PATHS_H

#include "brand.h"

/* The names it is given out under. The program may have another one, and the
 * folder be elsewhere (paths.c); the image's and the profile's are these. */
#define GX_IMAGE "firefox.ext4"
#define GX_PROFILE "profile.ext4"

/* This program's own file: sdmc:/... */
const char *gx_self(void);
/* The folder of its files: sdmc:/..., no / at the end. */
const char *gx_app_dir(void);
/* A file of that folder, as sdmc:/... or as the card's own /... (for fs).
 * In a buffer used again after some calls: not to be kept. */
const char *gx_app_path(const char *name);
const char *gx_sd_path(const char *name);

/* Open GX_LOG early (truncates on fresh browser boot) and fsync a line. */
void gx_log_boot_begin(const char *phase);
/* Append one boot step (always fsynced). */
void gx_log_boot_step(const char *phase);

/* After firefox.ext4 is installed under GX_DEFAULT_DIR, point gx_app_dir() there. */
void gx_paths_note_image_installed(void);
/* firefox.ext4 next to gx_app_dir(), or under GX_DEFAULT_DIR when that is where it lives. */
const char *gx_image_path(void);

#endif
