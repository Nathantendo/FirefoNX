#ifndef GX_BOREALIS_HANDOFF_H
#define GX_BOREALIS_HANDOFF_H

#include <switch.h>

#ifdef __cplusplus
extern "C" {
#endif

void gx_borealis_handoff_note_applet_hook(AppletHookCookie* cookie);
void gx_borealis_handoff_clear_applet_hook(void);
/* Call before browser boot Borealis init (after envSetNextLoad from launcher). */
void gx_borealis_prepare_browser_boot(void);

#ifdef __cplusplus
}
#endif

#endif