/*
 * FirefoNX loading UI: brand row (Firefox logo + name) and spinner.
 */
#include <borealis.hpp>
#include <borealis/core/assets.hpp>
#include <borealis/core/font.hpp>
#include <borealis/core/i18n.hpp>
#include <borealis/core/platform.hpp>
#include <borealis/core/application.hpp>
#include <borealis/core/box.hpp>
#include <borealis/views/applet_frame.hpp>
#include <borealis/views/image.hpp>
#include <borealis/views/label.hpp>
#include <borealis/views/progress_spinner.hpp>
#include <borealis/views/slider.hpp>
#include <atomic>
#include <cstdio>
#include <mutex>
#include <string>

extern "C" {
#include <switch.h>
#include "../brand.h"
#include "../paths.h"
#include "../version.h"
#include "borealis_handoff.h"
#include "borealis_loading.h"
#include "launcher_api.h"
}

namespace {

std::atomic<bool> g_bootSplashActive{ false };
std::atomic<bool> g_bootSplashCloseRequested{ false };
std::atomic<bool> g_bootCancelRequested{ false };
std::atomic<int> g_bootSplashPaintedFrames{ 0 };
constexpr int kMinSplashFramesBeforeHandoff = 12;
brls::Label* g_statusLabel       = nullptr;
brls::Label* g_progressStepLabel = nullptr;
brls::Slider* g_progressBar      = nullptr;
bool g_borealisInited            = false;
bool g_bootMode                  = false;

std::mutex g_pendingProgressLock;
int g_pendingProgressStep        = 0;
char g_pendingProgressName[64]   = "";
int g_pendingProgressTotal       = GX_BOOT_LIST_STEPS;

void noFocusOrHighlight(brls::View* view)
{
    if (!view)
        return;
    view->setFocusable(false);
    view->setHideHighlight(true);
    view->setHideHighlightBackground(true);
    view->setHideHighlightBorder(true);
    view->setHideClickAnimation(true);
}

void setListProgress(int step, int total, const char* stepName)
{
    if (total < 1)
        total = GX_BOOT_LIST_STEPS;
    if (step < 0)
        step = 0;
    if (step > total)
        step = total;

    if (g_progressBar)
        g_progressBar->setProgress(total > 0 ? (float)step / (float)total : 0.0f);

    if (g_progressStepLabel && stepName && stepName[0]) {
        char line[160];
        std::snprintf(line, sizeof(line), "%d / %d — %s", step, total, stepName);
        g_progressStepLabel->setText(line);
    }
}

void queueListProgress(int step, int total, const char* stepName)
{
    std::lock_guard<std::mutex> lock(g_pendingProgressLock);
    g_pendingProgressStep  = step;
    g_pendingProgressTotal = total > 0 ? total : GX_BOOT_LIST_STEPS;
    if (stepName)
        std::snprintf(g_pendingProgressName, sizeof(g_pendingProgressName), "%s", stepName);
    else
        g_pendingProgressName[0] = 0;
}

void applyPendingListProgress()
{
    int step, total;
    char name[64];

    {
        std::lock_guard<std::mutex> lock(g_pendingProgressLock);
        if (g_pendingProgressStep <= 0)
            return;
        step  = g_pendingProgressStep;
        total = g_pendingProgressTotal;
        std::snprintf(name, sizeof(name), "%s", g_pendingProgressName);
    }
    setListProgress(step, total, name);
}

brls::View* makeBrandRow(float titleSize, brls::JustifyContent justify)
{
    auto* row = new brls::Box(brls::Axis::ROW);
    row->setAlignItems(brls::AlignItems::CENTER);
    row->setJustifyContent(justify);

    auto* logo = new brls::Image();
    logo->setImageFromRes("img/firefox_logo.png");
    logo->setWidth(72);
    logo->setHeight(72);
    logo->setMarginRight(16);

    auto* title = new brls::Label();
    title->setText(GX_BRAND_NAME);
    title->setFontSize(titleSize);
    title->setHorizontalAlign(justify == brls::JustifyContent::CENTER ? brls::HorizontalAlign::CENTER
                                                                     : brls::HorizontalAlign::LEFT);

    row->addView(logo);
    row->addView(title);
    noFocusOrHighlight(logo);
    noFocusOrHighlight(title);
    noFocusOrHighlight(row);
    return row;
}

brls::View* makeLoadingBody(const char* status)
{
    auto* column = new brls::Box(brls::Axis::COLUMN);
    column->setGrow(1.0f);
    column->setAlignItems(brls::AlignItems::CENTER);
    column->setJustifyContent(brls::JustifyContent::CENTER);
    column->setPadding(48);

    column->addView(makeBrandRow(44, brls::JustifyContent::CENTER));

    auto* ver = new brls::Label();
    ver->setText(std::string("Version ") + GX_VERSION);
    ver->setFontSize(18);
    ver->setHorizontalAlign(brls::HorizontalAlign::CENTER);
    ver->setMarginTop(8);
    ver->setMarginBottom(48);
    noFocusOrHighlight(ver);
    column->addView(ver);

    auto* spinner = new brls::ProgressSpinner(brls::ProgressSpinnerSize::LARGE);
    spinner->setMarginBottom(24);
    noFocusOrHighlight(spinner);
    column->addView(spinner);

    g_statusLabel = new brls::Label();
    g_statusLabel->setText(status);
    g_statusLabel->setFontSize(22);
    g_statusLabel->setHorizontalAlign(brls::HorizontalAlign::CENTER);
    g_statusLabel->setSingleLine(false);
    noFocusOrHighlight(g_statusLabel);
    column->addView(g_statusLabel);

    g_progressBar = new brls::Slider();
    g_progressBar->setWidth(520);
    g_progressBar->setMarginTop(24);
    g_progressBar->setPointerSize(0);
    g_progressBar->setProgress(1.0f / (float)GX_BOOT_LIST_STEPS);
    noFocusOrHighlight(g_progressBar);

    g_progressStepLabel = new brls::Label();
    g_progressStepLabel->setFontSize(18);
    g_progressStepLabel->setHorizontalAlign(brls::HorizontalAlign::CENTER);
    g_progressStepLabel->setMarginTop(12);
    g_progressStepLabel->setTextColor(brls::Application::getTheme()["brls/list/listItem_value_color"]);
    noFocusOrHighlight(g_progressStepLabel);
    setListProgress(1, GX_BOOT_LIST_STEPS, "Preparing");

    column->addView(g_progressBar);
    column->addView(g_progressStepLabel);

    noFocusOrHighlight(column);

    auto* frame = new brls::AppletFrame(column);
    frame->setHeaderVisibility(brls::Visibility::GONE);
    noFocusOrHighlight(frame);
    return frame;
}

class LoadingActivity : public brls::Activity
{
    std::string status;

public:
    explicit LoadingActivity(std::string statusText) : status(std::move(statusText)) {}

    brls::View* createContentView() override
    {
        return makeLoadingBody(status.c_str());
    }

    void onContentAvailable() override
    {
        registerAction("Cancel", brls::BUTTON_B,
            [](brls::View*)
            {
                if (g_bootMode)
                    gx_borealis_boot_splash_request_cancel();
                else
                    brls::Application::quit();
                return true;
            });
    }
};

int ensureBorealisReady(bool boot)
{
    if (g_borealisInited)
        return 1;
    g_bootMode = boot;

    if (boot)
        gx_borealis_prepare_browser_boot();

    gx_log_boot_step("borealis romfs");
    if (access("romfs:/font/switch_font.ttf", F_OK) != 0 && R_FAILED(romfsInit()))
        return 0;

    nwindowReleaseBuffers(nwindowGetDefault());
    brls::Platform::APP_LOCALE_DEFAULT = brls::LOCALE_EN_US;
    gx_log_boot_step("borealis Application::init");
    if (!brls::Application::init())
        return 0;

    gx_launcher_load_settings();
    gx_borealis_apply_launcher_theme();
    gx_log_boot_step("borealis createWindow");
    brls::Application::createWindow(GX_BRAND_NAME);
    brls::Application::setGlobalQuit(false);

    if (!brls::Application::getNVGContext()) {
        gx_log_boot_step("borealis nvg missing");
        return 0;
    }

    if (brls::Application::getFont(brls::FONT_REGULAR) == brls::FONT_INVALID)
        brls::Application::loadFontFromFile(brls::FONT_REGULAR, BRLS_ASSET("font/switch_font.ttf"));

    brls::loadTranslations();
    g_borealisInited = true;
    gx_log_boot_step("borealis ready");
    return 1;
}

void setStatus(const char* status)
{
    if (g_statusLabel && status)
        g_statusLabel->setText(status);
}

static void releaseBorealisDisplay()
{
    if (!g_borealisInited)
        return;
    if (auto* platform = brls::Application::getPlatform())
    {
        if (auto* video = platform->getVideoContext())
        {
            video->resetState();
            for (int i = 0; i < 3; i++)
            {
                video->clear(nvgRGB(0, 0, 0));
                video->endFrame();
            }
        }
    }
    gx_borealis_egl_teardown(1);
    brls::Application::quit();
    while (brls::Application::mainLoop())
        ;
    gx_borealis_egl_teardown(0);
    g_borealisInited        = false;
    g_statusLabel           = nullptr;
    g_progressStepLabel     = nullptr;
    g_progressBar           = nullptr;
    gx_host_window_after_borealis();
    g_bootSplashActive.store(false, std::memory_order_release);
    g_bootSplashPaintedFrames.store(0, std::memory_order_release);
}

} // namespace

extern "C" {

void gx_borealis_apply_launcher_theme(void)
{
    if (!brls::Application::getPlatform())
        return;
    brls::ThemeVariant variant = gx_launcher_use_dark_theme() ? brls::ThemeVariant::DARK
                                                              : brls::ThemeVariant::LIGHT;
    brls::Application::getPlatform()->setThemeVariant(variant);
}

void gx_borealis_launch_loading_show(void)
{
    g_bootMode = false;
    if (brls::Application::getPlatform() && brls::Application::getNVGContext())
        g_borealisInited = true;
    else if (!ensureBorealisReady(false))
        return;
    brls::Application::pushActivity(new LoadingActivity("Starting Firefox…"),
        brls::TransitionAnimation::NONE);
    gx_borealis_launch_loading_pump(12);
}

void gx_borealis_launch_loading_pump(int frames)
{
    if (!g_borealisInited)
        return;
    for (int i = 0; i < frames; i++) {
        applyPendingListProgress();
        brls::Application::mainLoop();
    }
    setStatus("Preparing browser…");
    for (int i = 0; i < frames; i++) {
        applyPendingListProgress();
        brls::Application::mainLoop();
    }
}

void gx_borealis_launcher_prepare_browser_reload(void)
{
    /* Initial import: quit the Borealis UI only; envSetNextLoad reloads the NRO
     * with a fresh BSS. releaseBorealisDisplay() (#4de1d58) tears down EGL and
     * the native window before reload and regressed into an instant crash on the
     * browser loading splash while mounting firefox.ext4. */
    if (!g_borealisInited) {
        brls::Application::quit();
        return;
    }
    g_bootMode = false;
    applyPendingListProgress();
    for (int i = 0; i < 4; i++)
        brls::Application::mainLoop();
    brls::Application::quit();
}

int gx_borealis_boot_splash_open(void)
{
    g_bootCancelRequested.store(false, std::memory_order_release);
    if (!ensureBorealisReady(true)) {
        gx_log_boot_step("borealis ensure failed");
        return 0;
    }
    gx_log_boot_step("borealis push loading");
    brls::Application::pushActivity(new LoadingActivity("Preparing browser…"),
        brls::TransitionAnimation::NONE);
    g_bootSplashPaintedFrames.store(0, std::memory_order_release);
    g_bootSplashActive.store(true, std::memory_order_release);
    queueListProgress(1, GX_BOOT_LIST_STEPS, "Preparing");
    applyPendingListProgress();
    for (int i = 0; i < 4; i++)
        gx_borealis_boot_splash_tick();
    gx_log_boot_step("borealis splash open");
    return 1;
}

void gx_borealis_boot_splash_set(const char* status)
{
    setStatus(status ? status : "Loading…");
}

void gx_borealis_boot_splash_list_progress(int step, int total, const char* step_name)
{
    queueListProgress(step, total, step_name ? step_name : "");
}

void gx_borealis_boot_splash_request_cancel(void)
{
    g_bootCancelRequested.store(true, std::memory_order_release);
}

int gx_borealis_boot_splash_cancel_requested(void)
{
    return g_bootCancelRequested.load(std::memory_order_acquire) ? 1 : 0;
}

static void shutdownBootSplash()
{
    releaseBorealisDisplay();
}

void gx_borealis_boot_splash_tick(void)
{
    if (!g_borealisInited || !g_bootSplashActive.load(std::memory_order_acquire))
        return;
    applyPendingListProgress();
    if (g_bootSplashCloseRequested.exchange(false, std::memory_order_acq_rel))
    {
        shutdownBootSplash();
        return;
    }
    brls::Application::mainLoop();
    g_bootSplashPaintedFrames.fetch_add(1, std::memory_order_relaxed);
}

void gx_borealis_boot_splash_pump_if_active(void)
{
    if (!g_bootSplashActive.load(std::memory_order_acquire))
        return;
    gx_borealis_boot_splash_tick();
}

int gx_borealis_boot_splash_ready_for_handoff(void)
{
    if (!g_bootSplashActive.load(std::memory_order_acquire))
        return 1;
    return g_bootSplashPaintedFrames.load(std::memory_order_acquire) >= kMinSplashFramesBeforeHandoff ? 1 : 0;
}

void gx_borealis_boot_splash_close(void)
{
    if (!g_bootSplashActive.load(std::memory_order_acquire))
        return;
    g_bootSplashCloseRequested.store(true, std::memory_order_release);
}

void gx_borealis_boot_splash_drain_close(void)
{
    if (!g_bootSplashActive.load(std::memory_order_acquire))
        return;
    gx_borealis_boot_splash_close();
    for (int i = 0; i < 240 && g_bootSplashActive.load(std::memory_order_acquire); i++)
        gx_borealis_boot_splash_tick();
}

void gx_borealis_boot_splash_wait_closed(void)
{
    for (int i = 0; i < 6000; i++)
    {
        if (!g_bootSplashActive.load(std::memory_order_acquire))
            return;
        svcSleepThread(16666666ULL);
    }
}

void gx_borealis_boot_splash_release_for_ui(void)
{
    gx_borealis_boot_splash_close();
    gx_borealis_boot_splash_wait_closed();
}

int gx_borealis_boot_splash_active(void)
{
    return g_bootSplashActive.load(std::memory_order_acquire) ? 1 : 0;
}

} // extern "C"

void gx_borealis_configure_applet_frame_brand(brls::View* view)
{
    if (!view)
        return;
    brls::AppletFrameItem* item = view->getAppletFrameItem();
    item->title                 = GX_BRAND_NAME;
    item->setIconFromRes("img/firefox_logo.png");
}

brls::View* gx_borealis_make_home_header(bool centered)
{
    const brls::JustifyContent justify =
        centered ? brls::JustifyContent::CENTER : brls::JustifyContent::FLEX_START;
    const brls::HorizontalAlign textAlign =
        centered ? brls::HorizontalAlign::CENTER : brls::HorizontalAlign::LEFT;

    auto* column = new brls::Box(brls::Axis::COLUMN);
    column->setMarginBottom(16);
    if (centered)
        column->setAlignItems(brls::AlignItems::CENTER);
    column->addView(makeBrandRow(36, justify));

    auto* ver = new brls::Label();
    ver->setText(std::string("Version ") + GX_VERSION);
    ver->setFontSize(16);
    ver->setHorizontalAlign(textAlign);
    ver->setMarginTop(4);
    if (!centered)
        ver->setMarginLeft(88);
    ver->setTextColor(brls::Application::getTheme()["brls/list/listItem_value_color"]);
    column->addView(ver);
    return column;
}