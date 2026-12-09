/*
 * In-process applet hook bookkeeping for Borealis on Switch. The hook is
 * removed in SwitchPlatform's destructor via Application::exit(); do not
 * appletUnhook here before quit (double-unhook aborts Atmosphere).
 */
#include <cstdlib>

extern "C" {
#include <switch.h>
}

#define GX_HANDOFF_MAGIC 0x4758464eu

struct AppletHandoff {
    uint32_t         magic;
    int              active;
    AppletHookCookie cookie;
};

static AppletHandoff* handoffSlot()
{
    static AppletHandoff* slot;
    if (!slot)
        slot = static_cast<AppletHandoff*>(calloc(1, sizeof(AppletHandoff)));
    return slot;
}

extern "C" void gx_borealis_handoff_note_applet_hook(AppletHookCookie* cookie)
{
    AppletHandoff* h = handoffSlot();
    if (!h || !cookie)
        return;
    h->magic  = GX_HANDOFF_MAGIC;
    h->active = 1;
    h->cookie = *cookie;
}

extern "C" void gx_borealis_handoff_clear_applet_hook(void)
{
    AppletHandoff* h = handoffSlot();
    if (!h)
        return;
    h->active = 0;
    h->magic  = 0;
}

extern "C" void gx_borealis_launcher_finish_before_reload(void)
{
}

extern "C" void gx_borealis_prepare_browser_boot(void)
{
}