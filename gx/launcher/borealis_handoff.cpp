/*
 * Survive envSetNextLoad (heap persists, BSS resets): record the launcher
 * applet hook so the --browser boot can appletUnhook before its own Borealis
 * runs appletMainLoop. Without this, PR #54-style _exit handoffs leave a stale
 * hook and Atmosphere aborts inside appletMainLoop on the boot splash.
 */
#include <cstddef>
#include <cstdlib>
#include <cstring>

extern "C" {
#include <switch.h>
#include "../paths.h"
}

#define GX_HANDOFF_MAGIC 0x4758464eu

struct AppletHandoff {
    uint32_t     magic;
    int          active;
    AppletHookCookie cookie;
};

static AppletHandoff* findHandoffInHeap(void)
{
    extern char* fake_heap_start;
    extern char* fake_heap_end;
    char* start = fake_heap_start;
    char* end   = fake_heap_end;

    if (!start || !end || end <= start)
        return NULL;
    for (char* p = start; p + (ptrdiff_t)sizeof(AppletHandoff) <= end; p += sizeof(void*)) {
        AppletHandoff* h = reinterpret_cast<AppletHandoff*>(p);
        if (h->magic == GX_HANDOFF_MAGIC && h->active)
            return h;
    }
    return NULL;
}

static AppletHandoff* handoffSlot()
{
    static AppletHandoff* slot;
    if (!slot) {
        slot = findHandoffInHeap();
        if (!slot)
            slot = static_cast<AppletHandoff*>(calloc(1, sizeof(AppletHandoff)));
    }
    return slot;
}

extern "C" void gx_borealis_handoff_note_applet_hook(AppletHookCookie* cookie)
{
    AppletHandoff* h = handoffSlot();
    if (!h || !cookie)
        return;
    h->magic   = GX_HANDOFF_MAGIC;
    h->active  = 1;
    h->cookie  = *cookie;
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
    AppletHandoff* h = handoffSlot();
    if (h && h->magic == GX_HANDOFF_MAGIC && h->active) {
        appletUnhook(&h->cookie);
        h->active = 0;
        h->magic  = 0;
    }
}

extern "C" void gx_borealis_prepare_browser_boot(void)
{
    AppletHandoff* h = findHandoffInHeap();
    if (h && h->magic == GX_HANDOFF_MAGIC && h->active) {
        appletUnhook(&h->cookie);
        h->active = 0;
        h->magic  = 0;
        gx_log_boot_step("browser boot unhook launcher applet");
    }
}