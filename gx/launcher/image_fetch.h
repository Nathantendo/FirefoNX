/*
 * Download firefox.ext4 from FirefoNX releases when missing (same Ounce root image as CI).
 */
#ifndef GX_IMAGE_FETCH_H
#define GX_IMAGE_FETCH_H

#include <stdint.h>

#include "../brand.h"

#define GX_FIREFOX_EXT4_URL \
	"https://github.com/Nathantendo/FirefoNX/releases/latest/download/firefox.ext4"
#define GX_FIREFOX_EXT4_RELEASE_API \
	"https://api.github.com/repos/Nathantendo/FirefoNX/releases/latest"
/* Download staging under sdmc:/switch/firefox-nx/tmp before install. */
#define GX_IMAGE_FETCH_TMP_DIR GX_DEFAULT_DIR "/tmp"

enum {
	GX_IMAGE_FETCH_IDLE,
	GX_IMAGE_FETCH_RUNNING,
	GX_IMAGE_FETCH_VERIFYING,
	GX_IMAGE_FETCH_DONE,
	GX_IMAGE_FETCH_FAILED,
};

struct gx_image_fetch_status {
	int state;
	uint64_t done;
	uint64_t total;
	char error[160];
};

void gx_image_fetch_status(struct gx_image_fetch_status *out);
void gx_image_fetch_cancel(void);
/* Starts a background download if GX_IMAGE is missing. Returns 0 if already present. */
int gx_image_fetch_begin(void);
/* Blocks until the worker finishes. Returns 0 when GX_IMAGE exists. */
int gx_image_fetch_wait_done(void);
/* Wait for the worker without cancelling an in-flight download. */
void gx_image_fetch_join(void);
/* Wait for the worker and clear status (idle). */
void gx_image_fetch_reset(void);
void gx_image_fetch_shutdown(void);

#endif