/*
 * Borealis UI for release updates (gx/launcher/update.c).
 */
#ifndef GX_BOREALIS_UPDATE_H
#define GX_BOREALIS_UPDATE_H

#ifdef __cplusplus
extern "C" {
#endif

/* Start a background check when settings allow it. */
void gx_borealis_update_on_start(void);
/* Poll update state from the main loop. 1: relaunch this NRO to apply. */
int gx_borealis_update_pump(void);
/* Settings: run a check and show the result. */
void gx_borealis_update_check_now(void);

#ifdef __cplusplus
}
#endif

#endif