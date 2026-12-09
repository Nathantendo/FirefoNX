#ifndef GX_BOREALIS_HANDOFF_H
#define GX_BOREALIS_HANDOFF_H

#include <switch.h>

#ifdef __cplusplus
extern "C" {
#endif

void gx_borealis_handoff_note_applet_hook(AppletHookCookie* cookie);
void gx_borealis_handoff_clear_applet_hook(void);
/* After envSetNextLoad returns in the launcher, before Application::quit(). */
void gx_borealis_launcher_finish_before_reload(void);
/* Optional safety net on --browser if a launcher hook survived the reload. */
void gx_borealis_prepare_browser_boot(void);

#ifdef __cplusplus
}
#endif

#endif