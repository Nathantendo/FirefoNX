/*
 * Borealis loading splash (launcher handoff and browser boot).
 */
#ifndef GX_BOREALIS_LOADING_H
#define GX_BOREALIS_LOADING_H

#ifdef __cplusplus
extern "C" {
#endif

/* Apply launcher theme from settings (and system theme when set to Follow System). */
void gx_borealis_apply_launcher_theme(void);
/* Apply theme and rebuild visible launcher UI (call after the user changes theme in Settings). */
void gx_borealis_refresh_launcher_theme_ui(void);

/* Launcher: show splash and run frames before envSetNextLoad. */
void gx_borealis_launch_loading_show(void);
void gx_borealis_launch_loading_pump(int frames);
/* Tear down Borealis and release the native window before the browser reload. */
void gx_borealis_launcher_prepare_browser_reload(void);

/* Browser (--browser): replace the text console during early boot. */
/* 1 Preparing · 2 Host setup · 3 Memory · 4 Linux kernel · 5 Firefox image ·
 * 6 Browser environment · 7 Starting Firefox · 8 Browser window */
#define GX_BOOT_LIST_STEPS 8
int gx_borealis_boot_splash_open(void);
void gx_borealis_boot_splash_set(const char *status);
/* Boot phase hooks for host_nx.c (updates step label on the main thread). */
void gx_borealis_boot_splash_list_progress(int step, int total, const char *step_name);
void gx_borealis_boot_splash_request_cancel(void);
int gx_borealis_boot_splash_cancel_requested(void);
void gx_borealis_boot_splash_tick(void);
/* Pump the splash on the main thread during long boot (before appletMainLoop). */
void gx_borealis_boot_splash_pump_if_active(void);
/* True after the loading UI has painted a few frames (safe to hand off to Wayland). */
int gx_borealis_boot_splash_ready_for_handoff(void);
void gx_borealis_boot_splash_close(void);
/* Close and run mainLoop until Borealis has released the display (main thread). */
void gx_borealis_boot_splash_drain_close(void);
void gx_borealis_boot_splash_wait_closed(void);
void gx_borealis_boot_splash_release_for_ui(void);
int gx_borealis_boot_splash_active(void);
/* After Borealis (deko3d) exits, before Mesa EGL uses the native window. */
void gx_host_window_after_borealis(void);
/* While on (on the calling thread), GLFW's eglTerminate is skipped. */
void gx_borealis_egl_teardown(int on);

#ifdef __cplusplus
}
namespace brls {
class View;
}
brls::View* gx_borealis_make_home_header(bool centered = false);
void gx_borealis_configure_applet_frame_brand(brls::View* view);
#endif

#endif