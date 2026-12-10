/*
 * FirefoNX launcher UI built with Borealis (Switch system-style controls).
 */
#include <borealis.hpp>
#include <borealis/core/assets.hpp>
#include <borealis/core/font.hpp>
#include <borealis/core/i18n.hpp>
#include <borealis/core/platform.hpp>
#include <borealis/core/thread.hpp>
#include <borealis/views/applet_frame.hpp>
#include <borealis/views/cells/cell_bool.hpp>
#include <borealis/views/cells/cell_detail.hpp>
#include <borealis/views/cells/cell_selector.hpp>
#include <borealis/views/dialog.hpp>
#include <borealis/views/progress_spinner.hpp>
#include <borealis/views/slider.hpp>
#include <borealis/views/sidebar.hpp>
#include <borealis/views/tab_frame.hpp>
#include <cstdio>
#include <functional>
#include <string>
#include <unistd.h>
#include <vector>

#include "borealis_about.h"
#include "borealis_update.h"

extern "C" {
#include <switch.h>
#include "../brand.h"
#include "../paths.h"
#include "../version.h"
#include "borealis_loading.h"
#include "image_fetch.h"
#include "launcher_api.h"
#include "launcher_bookmarks.h"
#include "update.h"
}

namespace {

int s_focusedBookmark     = -1;
int s_editBookmarkIndex   = -1;
struct gx_bookmark s_editDraft;
brls::TabFrame* s_mainTabs = nullptr;
bool s_themeRefreshPending   = false;
std::string s_pendingLaunchUrl;
bool s_missingPopupOffered = false;
bool s_experimentalNoticeOffered = false;
std::string s_deferredLaunchUrl;
bool s_deferredLaunchQueued = false;

void launchUrl(const char* url);
static void openMissingImageDownloadDialog(const char* urlAfter);

static void runOnNextMainLoop(std::function<void()> fn)
{
    brls::Threading::sync(std::move(fn));
}

static void pushActivityOnNextMainLoop(brls::Activity* activity, brls::TransitionAnimation animation)
{
    runOnNextMainLoop([activity, animation]() { brls::Application::pushActivity(activity, animation); });
}

static void runDeferredLaunch()
{
    s_deferredLaunchQueued = false;

    const std::string url = s_deferredLaunchUrl;
    s_deferredLaunchUrl.clear();

    if (!gx_launcher_has_firefox_image()) {
        openMissingImageDownloadDialog(url.empty() ? nullptr : url.c_str());
        return;
    }
    gx_image_fetch_shutdown();
    if (gx_launcher_launch(url.c_str())) {
        brls::Application::notify(gx_launcher_last_error());
        return;
    }
    brls::Application::quit();
}

static void offerMissingImagePopupOnce();

static void openExperimentalNoticeDialog()
{
    auto* dialog = new brls::Dialog(
        GX_BRAND_NAME " is experimental software.\n\n"
        "You may experience crashes, freezes, lost data, or other bugs. "
        "Features and performance can change between builds.\n\n"
        "Use at your own risk.");
    dialog->addButton("I understand", [] {
        gx_launcher_mark_warning_seen();
        s_experimentalNoticeOffered = true;
        runOnNextMainLoop([]() { offerMissingImagePopupOnce(); });
    });
    dialog->open();
}

static void offerExperimentalNoticeOnce()
{
    if (gx_launcher_has_seen_warning()) {
        offerMissingImagePopupOnce();
        return;
    }
    if (s_experimentalNoticeOffered)
        return;
    s_experimentalNoticeOffered = true;
    openExperimentalNoticeDialog();
}

void refreshBookmarksTab()
{
    if (!s_mainTabs)
        return;
    s_mainTabs->focusTab(0);
    s_mainTabs->focusTab(1);
}

static brls::Sidebar* mainTabsSidebar()
{
    if (!s_mainTabs)
        return nullptr;
    for (brls::View* child : s_mainTabs->getChildren())
    {
        if (auto* sidebar = dynamic_cast<brls::Sidebar*>(child))
            return sidebar;
    }
    return nullptr;
}

static int activeTabChildIndex()
{
    brls::Sidebar* sidebar = mainTabsSidebar();
    if (!sidebar)
        return 0;
    for (size_t i = 0; i < sidebar->getItemsSize(); i++)
    {
        if (brls::SidebarItem* item = sidebar->getItem(i))
        {
            if (item->isActive())
                return (int)i;
        }
    }
    return 0;
}

static void refreshSidebarTabLabels()
{
    brls::Sidebar* sidebar = mainTabsSidebar();
    if (!sidebar)
        return;
    for (size_t i = 0; i < sidebar->getItemsSize(); i++)
    {
        if (brls::SidebarItem* item = sidebar->getItem(i))
            item->setActive(item->isActive());
    }
}

static void rebuildAllLauncherTabs(int restoreIndex)
{
    brls::Sidebar* sidebar = mainTabsSidebar();
    if (!s_mainTabs || !sidebar)
        return;
    for (size_t i = 0; i < sidebar->getItemsSize(); i++)
    {
        if (sidebar->getItem(i))
            s_mainTabs->focusTab((int)i);
    }
    if (restoreIndex >= 0 && sidebar->getItem(restoreIndex))
        s_mainTabs->focusTab(restoreIndex);
}

static void refreshLauncherThemeUiInPlace()
{
    if (!s_mainTabs)
        return;
    int restore = activeTabChildIndex();
    gx_borealis_about_refresh_applet_frame_theme();
    refreshSidebarTabLabels();
    rebuildAllLauncherTabs(restore);
}

class ImageDownloadActivity : public brls::Activity
{
    brls::Slider* bar = nullptr;
    brls::Label* bytesLabel = nullptr;
    brls::VoidEvent::Subscription tick;
    bool finished = false;
    bool finishing = false;
    bool tickLive = false;

    void stopPolling()
    {
        if (!tickLive)
            return;
        tickLive = false;
        const brls::VoidEvent::Subscription sub = tick;
        runOnNextMainLoop([sub]() { brls::Application::getRunLoopEvent()->unsubscribe(sub); });
    }

    static void afterDownloadUiClosed(bool ok, const std::string& pending, const std::string& errMsg)
    {
        gx_image_fetch_reset();
        if (ok) {
            brls::Application::notify("Firefox system image ready.");
            if (!pending.empty())
                launchUrl(pending.c_str());
        } else {
            brls::Application::notify(errMsg);
        }
    }

    void finishFetchSynced(bool ok, std::string errMsg)
    {
        if (finished)
            return;
        finished = true;
        stopPolling();
        gx_image_fetch_join();

        std::string pending = s_pendingLaunchUrl;
        s_pendingLaunchUrl.clear();

        auto done = [ok, pending, errMsg]() { afterDownloadUiClosed(ok, pending, errMsg); };
        if (!brls::Application::popActivity(brls::TransitionAnimation::FADE, done) &&
            !brls::Application::popActivity(brls::TransitionAnimation::NONE, done))
            done();
    }

    void finishFetch(bool ok, const char* err)
    {
        if (finished || finishing)
            return;
        finishing = true;
        std::string errMsg = (err && err[0]) ? err : "Download failed.";
        runOnNextMainLoop([this, ok, errMsg = std::move(errMsg)]() mutable { finishFetchSynced(ok, std::move(errMsg)); });
    }

    void pollFetch()
    {
        if (finished || finishing)
            return;
        struct gx_image_fetch_status fetchSt;
        gx_image_fetch_status(&fetchSt);
        if (bar && fetchSt.total > 0)
            bar->setProgress((float)fetchSt.done / (float)fetchSt.total);
        if (bytesLabel) {
            char line[96];
            if (fetchSt.state == GX_IMAGE_FETCH_VERIFYING) {
                if (fetchSt.total > 0)
                    snprintf(line, sizeof(line), "Verifying checksum… %llu / %llu MB",
                        (unsigned long long)(fetchSt.done >> 20), (unsigned long long)(fetchSt.total >> 20));
                else
                    snprintf(line, sizeof(line), "Verifying checksum…");
            } else if (fetchSt.total > 0)
                snprintf(line, sizeof(line), "%llu / %llu MB",
                    (unsigned long long)(fetchSt.done >> 20), (unsigned long long)(fetchSt.total >> 20));
            else
                snprintf(line, sizeof(line), "%llu MB downloaded", (unsigned long long)(fetchSt.done >> 20));
            bytesLabel->setText(line);
        }
        if (bar && fetchSt.state == GX_IMAGE_FETCH_VERIFYING && fetchSt.total > 0)
            bar->setProgress((float)fetchSt.done / (float)fetchSt.total);
        if (fetchSt.state == GX_IMAGE_FETCH_DONE)
            finishFetch(true, nullptr);
        else if (fetchSt.state == GX_IMAGE_FETCH_FAILED)
            finishFetch(false, fetchSt.error);
    }

public:
    brls::View* createContentView() override
    {
        auto* column = new brls::Box(brls::Axis::COLUMN);
        column->setGrow(1.0f);
        column->setAlignItems(brls::AlignItems::CENTER);
        column->setJustifyContent(brls::JustifyContent::CENTER);
        column->setPadding(48);

        auto* title = new brls::Label();
        title->setText("Downloading Firefox system image");
        title->setFontSize(26);
        title->setHorizontalAlign(brls::HorizontalAlign::CENTER);
        title->setMarginBottom(20);
        column->addView(title);

        auto* spinner = new brls::ProgressSpinner(brls::ProgressSpinnerSize::LARGE);
        spinner->setMarginBottom(20);
        column->addView(spinner);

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
            gx_image_fetch_cancel();
            s_pendingLaunchUrl.clear();
            brls::Application::popActivity();
            return true;
        });
        int began = gx_image_fetch_begin();
        if (began < 0) {
            runOnNextMainLoop([]() {
                brls::Application::notify("Download could not start.");
                brls::Application::popActivity();
            });
            return;
        }
        if (began == 0) {
            finishFetch(true, nullptr);
            return;
        }
        tick     = brls::Application::getRunLoopEvent()->subscribe([this]() { pollFetch(); });
        tickLive = true;
        pollFetch();
    }

    ~ImageDownloadActivity() override { stopPolling(); }
};

static void openMissingImageDownloadDialog(const char* urlAfter)
{
    if (urlAfter)
        s_pendingLaunchUrl = urlAfter;
    else
        s_pendingLaunchUrl.clear();

    auto* dialog = new brls::Dialog(
        GX_IMAGE " was not found next to this app on the SD card.\n\n"
        "FirefoNX can download it from GitHub (Nathantendo/firefox_ext4). "
        "The file is large, requires Wi‑Fi, and is checked against the SHA-256 "
        "shown in backticks on that release.");
    dialog->addButton("Not now", [] { s_pendingLaunchUrl.clear(); });
    dialog->addButton("Download", [] {
        pushActivityOnNextMainLoop(new ImageDownloadActivity(), brls::TransitionAnimation::FADE);
    });
    dialog->open();
}

static void offerMissingImagePopupOnce()
{
    if (s_missingPopupOffered || gx_launcher_has_firefox_image())
        return;
    s_missingPopupOffered = true;
    openMissingImageDownloadDialog(nullptr);
}

void launchUrl(const char* url)
{
    s_deferredLaunchUrl = url ? url : "";
    if (s_deferredLaunchQueued)
        return;
    s_deferredLaunchQueued = true;
    runOnNextMainLoop([]() { runDeferredLaunch(); });
}

brls::AppletFrame* wrapApplet(const char* title, brls::View* body)
{
    auto* frame = new brls::AppletFrame(body);
    frame->setTitle(title);
    return frame;
}

void addActionRow(brls::Box* box, const char* title, const char* detail, std::function<void()> fn)
{
    auto* cell = new brls::DetailCell();
    cell->setText(title);
    cell->setDetailText(detail);
    cell->registerClickAction([fn](brls::View*) {
        fn();
        return true;
    });
    box->addView(cell);
}

void normalizeUrlInput(const char* in, char* out, size_t outLen)
{
    snprintf(out, outLen, "%s%s", strstr(in, "://") ? "" : "https://", in);
}

class BookmarkEditActivity : public brls::Activity
{
public:
    brls::View* createContentView() override
    {
        auto* scroll = new brls::ScrollingFrame();
        auto* box    = new brls::Box(brls::Axis::COLUMN);
        box->setPadding(8);
        scroll->setContentView(box);

        auto* nameCell = new brls::DetailCell();
        nameCell->setText("Name");
        nameCell->setDetailText(s_editDraft.name);
        nameCell->registerClickAction([nameCell](brls::View*) {
            char in[128] = "";
            if (s_editDraft.name[0])
                snprintf(in, sizeof(in), "%s", s_editDraft.name);
            if (!gx_launcher_ask("Bookmark name", "A short label for this site", in, in, sizeof(in)))
                return true;
            snprintf(s_editDraft.name, sizeof(s_editDraft.name), "%s", in);
            nameCell->setDetailText(s_editDraft.name);
            return true;
        });
        box->addView(nameCell);

        auto* urlCell = new brls::DetailCell();
        urlCell->setText("Address");
        urlCell->setDetailText(s_editDraft.url);
        urlCell->registerClickAction([urlCell](brls::View*) {
            char in[512] = "";
            if (s_editDraft.url[0])
                snprintf(in, sizeof(in), "%s", s_editDraft.url);
            if (!gx_launcher_ask("Web address", "https://…", s_editDraft.url[0] ? in : "", in, sizeof(in)))
                return true;
            normalizeUrlInput(in, s_editDraft.url, sizeof(s_editDraft.url));
            urlCell->setDetailText(s_editDraft.url);
            return true;
        });
        box->addView(urlCell);

        auto* fullCell = new brls::BooleanCell();
        fullCell->init("Open in full screen", s_editDraft.full_screen != 0, [](bool on) {
            s_editDraft.full_screen = on ? 1 : 0;
        });
        box->addView(fullCell);

        auto* portraitCell = new brls::BooleanCell();
        portraitCell->init("Portrait layout", s_editDraft.portrait != 0, [](bool on) {
            s_editDraft.portrait = on ? 1 : 0;
        });
        box->addView(portraitCell);

        std::vector<std::string> modes = { "Browser", "Keyboard & mouse", "Controller" };
        auto* modeCell                 = new brls::SelectorCell();
        modeCell->init("Controls", modes, s_editDraft.control_mode, [](int selected) {
            s_editDraft.control_mode = selected;
        });
        box->addView(modeCell);

        addActionRow(box, "Save bookmark", "Keep changes", [] {
            int rc = s_editBookmarkIndex >= 0 ? gx_bookmark_set(s_editBookmarkIndex, &s_editDraft)
                                              : gx_bookmark_add(&s_editDraft);
            if (rc != 0)
            {
                brls::Application::notify("Name and address are required (max 32 bookmarks).");
                return;
            }
            brls::Application::popActivity();
            refreshBookmarksTab();
        });

        if (s_editBookmarkIndex >= 0)
        {
            addActionRow(box, "Delete bookmark", "Remove from this list", [] {
                auto* dialog = new brls::Dialog("Delete this bookmark?");
                dialog->addButton("Cancel", [] {});
                dialog->addButton("Delete", [] {
                    gx_bookmark_remove(s_editBookmarkIndex);
                    brls::Application::popActivity();
                    refreshBookmarksTab();
                });
                dialog->open();
            });
        }

        addActionRow(box, "Cancel", "Back to bookmarks", [] { brls::Application::popActivity(); });

        return wrapApplet(s_editBookmarkIndex >= 0 ? "Edit bookmark" : "Add bookmark", scroll);
    }
};

void openBookmarkEditor(int index)
{
    s_editBookmarkIndex = index;
    if (index >= 0)
        s_editDraft = *gx_bookmark_get(index);
    else
        memset(&s_editDraft, 0, sizeof(s_editDraft));
    brls::Application::pushActivity(new BookmarkEditActivity(), brls::TransitionAnimation::NONE);
}

brls::View* makeBrowseTab()
{
    auto* scroll = new brls::ScrollingFrame();
    auto* box    = new brls::Box(brls::Axis::COLUMN);
    box->setPadding(8);
    scroll->setContentView(box);

    box->addView(gx_borealis_make_home_header(true));

    addActionRow(box, "Search or enter address", "Keyboard", [] {
        char in[512] = "";
        if (!gx_launcher_ask(GX_BRAND_NAME, "Search or enter a web address", "", in, sizeof in))
            return;
        char url[1024];
        gx_launcher_to_url(in, url, sizeof url);
        gx_launcher_clear_go_flags();
        launchUrl(url);
    });
    addActionRow(box, "Start page", "Firefox home", [] {
        gx_launcher_clear_go_flags();
        launchUrl("");
    });
    addActionRow(box, "Private window", "No saved history", [] {
        gx_launcher_clear_go_flags();
        gx_launcher_set_go_private(1);
        launchUrl("");
    });

    return scroll;
}

brls::View* makeBookmarksTab()
{
    gx_bookmarks_reload();

    auto* scroll = new brls::ScrollingFrame();
    auto* box    = new brls::Box(brls::Axis::COLUMN);
    box->setPadding(8);
    scroll->setContentView(box);

    addActionRow(box, "Add bookmark", "New site", [] { openBookmarkEditor(-1); });

    s_focusedBookmark = -1;
    const int count   = gx_bookmark_count();
    if (count == 0)
    {
        auto* empty = new brls::Label();
        empty->setText("No bookmarks yet. Add one with the button above.");
        empty->setFontSize(18);
        empty->setSingleLine(false);
        empty->setMarginTop(16);
        box->addView(empty);
    }

    for (int i = 0; i < count; i++)
    {
        const struct gx_bookmark* b = gx_bookmark_get(i);
        if (!b)
            continue;
        auto* cell = new brls::DetailCell();
        cell->setText(b->name);
        cell->setDetailText(b->url);
        cell->registerClickAction([i](brls::View*) {
            gx_bookmark_apply_launch_flags(i);
            const struct gx_bookmark* entry = gx_bookmark_get(i);
            if (entry)
                launchUrl(entry->url);
            return true;
        });
        cell->getFocusEvent()->subscribe([i](bool focused) {
            if (focused)
                s_focusedBookmark = i;
        });
        box->addView(cell);
    }

    box->registerAction("Edit", brls::BUTTON_Y, [](brls::View*) {
        if (s_focusedBookmark >= 0)
            openBookmarkEditor(s_focusedBookmark);
        return true;
    });

    return scroll;
}

brls::View* makeSettingsTab()
{
    auto* scroll = new brls::ScrollingFrame();
    auto* box    = new brls::Box(brls::Axis::COLUMN);
    box->setPadding(8);
    scroll->setContentView(box);
    struct gx_launcher_settings* s = gx_launcher_settings();

    auto addBool = [&](const char* title, int* field) {
        auto* cell = new brls::BooleanCell();
        cell->init(title, *field != 0, [field](bool on) {
            *field = on ? 1 : 0;
            gx_launcher_save_settings();
        });
        box->addView(cell);
    };

    addBool("Check for updates on start", &s->check_updates);

    std::vector<std::string> updateChannels = { "Stable", "Nightly" };
    int channelSelection                    = s->update_channel;
    if (channelSelection != GX_UPDATE_CHANNEL_STABLE && channelSelection != GX_UPDATE_CHANNEL_NIGHTLY)
        channelSelection = GX_UPDATE_CHANNEL_STABLE;
    auto* channelCell = new brls::SelectorCell();
    channelCell->init("Update channel", updateChannels, channelSelection, [s](int selected) {
        if (selected != GX_UPDATE_CHANNEL_STABLE && selected != GX_UPDATE_CHANNEL_NIGHTLY)
            selected = GX_UPDATE_CHANNEL_STABLE;
        s->update_channel = selected;
        gx_launcher_save_settings();
    });
    box->addView(channelCell);

    char updateCheckDetail[48];
    std::snprintf(updateCheckDetail, sizeof(updateCheckDetail), "Version %s", GX_VERSION);
    addActionRow(box, "Check for updates now", updateCheckDetail,
        [] { gx_borealis_update_check_now(); });

    std::vector<std::string> themeModes = { "Follow System", "Light", "Dark" };
    int themeSelection                  = s->theme_mode;
    if (themeSelection < GX_THEME_FOLLOW_SYSTEM || themeSelection > GX_THEME_DARK)
        themeSelection = GX_THEME_FOLLOW_SYSTEM;
    auto* themeCell = new brls::SelectorCell();
    themeCell->init("Change theme mode", themeModes, themeSelection, [s](int selected) {
        if (selected < GX_THEME_FOLLOW_SYSTEM || selected > GX_THEME_DARK)
            selected = GX_THEME_FOLLOW_SYSTEM;
        s->theme_mode = selected;
        gx_launcher_save_settings();
        gx_borealis_refresh_launcher_theme_ui();
    });
    box->addView(themeCell);

    addBool("Diagnostics (-p)", &s->diagnostics);
    addBool("Async disk reads", &s->async_disk);
    addBool("Thread priorities", &s->priorities);
#ifndef __SWITCH2__
    bool lowResTv = !s->hires;
    auto* tv      = new brls::BooleanCell();
    tv->init("720p on TV (-l)", lowResTv, [s](bool on) {
        s->hires = !on;
        gx_launcher_save_settings();
    });
    box->addView(tv);
#else
    addBool("4K on TV (-4)", &s->hires);
#endif

    addActionRow(box, "Quit", "Return to Home Menu", [] { brls::Application::quit(); });

    return scroll;
}

class FirefoxMainActivity : public brls::Activity
{
public:
    brls::View* createContentView() override
    {
        auto* tabs = new brls::TabFrame();
        s_mainTabs = tabs;
        tabs->addTab("Browse", makeBrowseTab);
        tabs->addTab("Bookmarks", makeBookmarksTab);
        tabs->addSeparator();
        tabs->addTab("Settings", makeSettingsTab);
        tabs->addTab("About", gx_borealis_make_about_tab);

        /* Root AppletFrame maps B to quit when there is nowhere to pop. Absorb B
         * here so Browse/Bookmarks/Settings/About do not exit the app (use + or
         * Settings → Quit). Tab content still handles B to return to the sidebar. */
        tabs->registerAction(
            "", brls::BUTTON_B, [](brls::View*) { return true; }, true, false, brls::SOUND_NONE);

        gx_borealis_configure_applet_frame_brand(tabs);
        auto* frame = new brls::AppletFrame(tabs);
        gx_borealis_about_set_applet_frame(frame);
        return frame;
    }
};

} // namespace

extern "C" void gx_borealis_refresh_launcher_theme_ui(void)
{
    gx_borealis_apply_launcher_theme();
    /* rebuildAllLauncherTabs() destroys the Settings tab (and the theme
     * SelectorCell) if this runs inside the selector callback. */
    if (s_themeRefreshPending)
        return;
    s_themeRefreshPending = true;
    runOnNextMainLoop([]() {
        s_themeRefreshPending = false;
        refreshLauncherThemeUiInPlace();
    });
}

extern "C" int launcher_main(int argc, char** argv)
{
    (void)argc;
    (void)argv;

    if (gx_launcher_preflight())
        return 0;

    gx_launcher_load_settings();

    if (access("romfs:/font/switch_font.ttf", F_OK) != 0 && R_FAILED(romfsInit()))
        return 1;

    brls::Platform::APP_LOCALE_DEFAULT = brls::LOCALE_EN_US;

    if (!brls::Application::init())
        return 1;

    gx_borealis_apply_launcher_theme();
    brls::Application::createWindow(GX_BRAND_NAME);
    brls::Application::setGlobalQuit(true);

    if (!brls::Application::getNVGContext())
        return 1;

    if (brls::Application::getFont(brls::FONT_REGULAR) == brls::FONT_INVALID)
        brls::Application::loadFontFromFile(brls::FONT_REGULAR, BRLS_ASSET("font/switch_font.ttf"));

    brls::loadTranslations();

    brls::Application::pushActivity(new FirefoxMainActivity(), brls::TransitionAnimation::NONE);
    /* After pushActivity returns the launcher is on the stack; opening a dialog here
     * avoids nesting pushActivity inside willAppear (dialog underneath) or inside
     * runLoopEvent.fire() (reentrant push / unsafe unsubscribe). */
    offerExperimentalNoticeOnce();
    gx_borealis_update_on_start();

    while (brls::Application::mainLoop())
        gx_borealis_update_pump();

    update_exit();
    /* mainLoop already ran Application::exit(); return would run C++ static
     * destructors again and abort when leaving to Home or after handoff. */
    fflush(NULL);
    _exit(0);
}