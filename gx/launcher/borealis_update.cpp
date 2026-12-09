/*
 * Update prompts and download progress for the Borealis launcher.
 */
#include <borealis.hpp>
#include <borealis/views/applet_frame.hpp>
#include <borealis/views/dialog.hpp>
#include <borealis/views/label.hpp>
#include <borealis/views/progress_spinner.hpp>
#include <borealis/views/slider.hpp>
#include <borealis/core/thread.hpp>
#include <cstdio>
#include <functional>
#include <string>

extern "C" {
#include <switch.h>
#include "../brand.h"
#include "../paths.h"
#include "../version.h"
#include "borealis_update.h"
#include "launcher_api.h"
#include "update.h"
}

namespace {

struct update_status g_us;
int g_updatePrompted    = 0;
int g_updateManual      = 0;
int g_updateDialogOpen  = 0;
int g_updateDownloading = 0;
brls::VoidEvent::Subscription g_tickToken;
bool g_tickLive              = false;

class UpdateDownloadActivity;

static void runOnNextMainLoop(std::function<void()> fn)
{
    brls::Threading::sync(std::move(fn));
}

static void openUpdatePromptDialog();

static const char* megabytes(uint64_t bytes)
{
    static char s[2][24];
    static int which;

    which ^= 1;
    if (bytes < (100ULL << 20))
        std::snprintf(s[which], sizeof(s[which]), "%.1f MB", bytes / 1048576.0);
    else
        std::snprintf(s[which], sizeof(s[which]), "%llu MB", (unsigned long long)(bytes >> 20));
    return s[which];
}

class UpdateDownloadActivity : public brls::Activity
{
    brls::Slider* bar         = nullptr;
    brls::Label* fileLabel    = nullptr;
    brls::Label* bytesLabel   = nullptr;
    brls::Label* headingLabel = nullptr;
    brls::VoidEvent::Subscription tick;
    bool tickLive = false;
    bool finished = false;

    void stopPolling()
    {
        if (!tickLive)
            return;
        tickLive = false;
        const brls::VoidEvent::Subscription sub = tick;
        runOnNextMainLoop([sub]() { brls::Application::getRunLoopEvent()->unsubscribe(sub); });
    }

    void closeActivity()
    {
        if (finished)
            return;
        finished = true;
        g_updateDownloading = false;
        stopPolling();
        brls::Application::popActivity(brls::TransitionAnimation::FADE);
    }

    void showError(const char* err)
    {
        auto* dialog = new brls::Dialog(err && err[0] ? err : "Update failed.");
        dialog->addButton("OK", [this] { closeActivity(); });
        dialog->open();
    }

    void pollDownload()
    {
        if (finished)
            return;
        update_status(&g_us);

        if (headingLabel) {
            if (g_us.state == UPDATE_DOWNLOADING) {
                if (g_us.total && g_us.done >= g_us.total)
                    headingLabel->setText("Verifying…");
                else
                    headingLabel->setText("Downloading update");
            } else if (g_us.state == UPDATE_INSTALLED)
                headingLabel->setText("Update ready");
            else if (g_us.state == UPDATE_FAILED)
                headingLabel->setText("Update failed");
            else
                headingLabel->setText("Preparing…");
        }
        if (fileLabel && g_us.file[0])
            fileLabel->setText(g_us.file);
        if (bar && g_us.total > 0)
            bar->setProgress((float)g_us.done / (float)g_us.total);
        if (bytesLabel) {
            char line[96];
            if (g_us.total > 0)
                std::snprintf(line, sizeof(line), "%s of %s", megabytes(g_us.done), megabytes(g_us.total));
            else
                std::snprintf(line, sizeof(line), "%s downloaded", megabytes(g_us.done));
            bytesLabel->setText(line);
        }

        if (g_us.state == UPDATE_INSTALLED) {
            char args[FS_MAX_PATH + 8];
            std::snprintf(args, sizeof(args), "\"%s\"", gx_self());
            envSetNextLoad(gx_self(), args);
            update_exit();
            brls::Application::quit();
            return;
        }
        if (g_us.state == UPDATE_IMAGE_DONE) {
            brls::Application::notify("Update files are ready.");
            closeActivity();
            return;
        }
        if (g_us.state == UPDATE_FAILED) {
            showError(g_us.error);
            stopPolling();
        }
    }

public:
    brls::View* createContentView() override
    {
        auto* column = new brls::Box(brls::Axis::COLUMN);
        column->setGrow(1.0f);
        column->setAlignItems(brls::AlignItems::CENTER);
        column->setJustifyContent(brls::JustifyContent::CENTER);
        column->setPadding(48);

        headingLabel = new brls::Label();
        headingLabel->setText("Downloading update");
        headingLabel->setFontSize(26);
        headingLabel->setHorizontalAlign(brls::HorizontalAlign::CENTER);
        headingLabel->setMarginBottom(16);
        column->addView(headingLabel);

        auto* spinner = new brls::ProgressSpinner(brls::ProgressSpinnerSize::LARGE);
        spinner->setMarginBottom(20);
        column->addView(spinner);

        fileLabel = new brls::Label();
        fileLabel->setFontSize(20);
        fileLabel->setHorizontalAlign(brls::HorizontalAlign::CENTER);
        fileLabel->setMarginBottom(12);
        column->addView(fileLabel);

        bar = new brls::Slider();
        bar->setWidth(520);
        bar->setPointerSize(0);
        bar->setFocusable(false);
        column->addView(bar);

        bytesLabel = new brls::Label();
        bytesLabel->setFontSize(18);
        bytesLabel->setHorizontalAlign(brls::HorizontalAlign::CENTER);
        bytesLabel->setMarginTop(12);
        bytesLabel->setText("Starting…");
        column->addView(bytesLabel);

        auto* frame = new brls::AppletFrame(column);
        frame->setHeaderVisibility(brls::Visibility::GONE);
        return frame;
    }

    void onContentAvailable() override
    {
        registerAction("Cancel", brls::BUTTON_B, [](brls::View*) {
            update_cancel();
            return true;
        });
        update_install_latest();
        tick     = brls::Application::getRunLoopEvent()->subscribe([this]() { pollDownload(); });
        tickLive = true;
        pollDownload();
    }

    ~UpdateDownloadActivity() override
    {
        stopPolling();
        g_updateDownloading = false;
    }
};

static void openUpdatePromptDialog()
{
    if (g_updateDialogOpen || g_updateDownloading)
        return;
    g_updateDialogOpen = true;

    char body[512];
    const char* label = g_us.latest_tag[0] ? g_us.latest_tag : g_us.latest;
    std::snprintf(body, sizeof(body),
        "%s %s is available.\n\n"
        "You have %s. Download size: about %s.\n"
        "Your profile, settings, and downloads are kept.",
        GX_BRAND_NAME, label, GX_VERSION, megabytes(g_us.update_bytes));

    auto* dialog = new brls::Dialog(body);
    dialog->addButton("Later", [] { g_updateDialogOpen = false; });
    dialog->addButton("Update", [] {
        g_updateDialogOpen  = false;
        g_updateDownloading = true;
        brls::Application::pushActivity(new UpdateDownloadActivity(), brls::TransitionAnimation::FADE);
    });
    dialog->open();
}

static void onUpdateChecked()
{
    if (g_us.state != UPDATE_CHECKED || g_updatePrompted)
        return;
    g_updatePrompted = 1;
    if (g_us.newer) {
        openUpdatePromptDialog();
        return;
    }
    if (g_updateManual) {
        g_updateManual = 0;
        if (g_us.latest[0])
            brls::Application::notify(std::string(GX_BRAND_NAME) + " is up to date");
        else {
            const char* why = g_us.error[0] ? g_us.error : "no connection";
            char msg[200];
            std::snprintf(msg, sizeof(msg), "No release found (%s)", why);
            brls::Application::notify(msg);
        }
    }
}

static void pumpUpdateState()
{
    update_status(&g_us);
    onUpdateChecked();
}

static void tickCallback()
{
    pumpUpdateState();
}

static void ensureTick()
{
    if (g_tickLive)
        return;
    g_tickToken = brls::Application::getRunLoopEvent()->subscribe([]() { tickCallback(); });
    g_tickLive  = true;
}

} // namespace

extern "C" {

void gx_borealis_update_on_start(void)
{
    ensureTick();
    if (gx_launcher_settings()->check_updates)
        update_check();
}

int gx_borealis_update_pump(void)
{
    pumpUpdateState();
    return 0;
}

void gx_borealis_update_check_now(void)
{
    ensureTick();
    if (g_us.state == UPDATE_DOWNLOADING || g_updateDownloading)
        return;
    if (g_us.state == UPDATE_CHECKING) {
        g_updateManual = 1;
        brls::Application::notify("Checking for updates…");
        return;
    }
    g_updateManual   = 1;
    g_updatePrompted = 0;
    brls::Application::notify("Checking for updates…");
    update_check();
}

} // extern "C"