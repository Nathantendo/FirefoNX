/*
 * About tab: branding, credits, Borealis thanks, and OSS license texts.
 */
#include <borealis.hpp>
#include <borealis/core/assets.hpp>
#include <borealis/core/util.hpp>
#include <borealis/views/applet_frame.hpp>
#include <borealis/views/cells/cell_detail.hpp>
#include <borealis/views/header.hpp>
#include <functional>
#include <string>

extern "C" {
#include "../brand.h"
#include "../version.h"
#include "borealis_loading.h"
}

namespace {

brls::AppletFrame *s_appletFrame = nullptr;

struct LicenseEntry {
	const char *component;
	const char *detail;
	const char *resourcePath;
	const char *preamble;
};

static const LicenseEntry kLicenses[] = {
    {
        "FirefoNX host",
        "GNU GPL v2 · Nathantendo, shodowlo",
        "licenses/gpl-2.0.txt",
        "FirefoNX / gx host (launcher, Linux loader, Wayland compositor, and Horizon integration)\n"
        "Copyright (C) Nathantendo, shodowlo",
    },
    {
        "Mozilla Firefox ESR",
        "Mozilla Public License 2.0",
        "licenses/mpl-2.0.txt",
        "Mozilla Firefox ESR\n"
        "Copyright Mozilla Foundation and contributors.\n\n"
        "Firefox and the Firefox logo are trademarks of the Mozilla Foundation. FirefoNX is not "
        "affiliated with Mozilla. Debian packages in the guest image may include additional works "
        "under their respective licenses.",
    },
    {
        "Linux kernel (LKL)",
        "GNU GPL v2",
        "licenses/gpl-2.0.txt",
        "Linux kernel, used through Linux as a Library (LKL).\n"
        "Copyright Linus Torvalds and many contributors.",
    },
    {
        "libnx / devkitPro",
        "ISC License (libnx); mixed (devkitPro)",
        "licenses/libnx-isc.txt",
        "libnx and devkitPro toolchains\n"
        "Copyright devkitPro contributors and Nintendo Switch homebrew authors.\n\n"
        "The text below is the libnx license. Other devkitPro packages may use different licenses.",
    },
    {
        "Borealis",
        "Apache License 2.0",
        "licenses/borealis-apache-2.0.txt",
        "Borealis UI library\n"
        "Copyright Natinusala, xfangfang, and Borealis contributors.",
    },
    {
        "Mesa 3D",
        "MIT and other permissive licenses",
        "licenses/mesa-mit.txt",
        "The Mesa 3D Graphics Library\n"
        "Copyright Mesa contributors.",
    },
    {
        "FreeType",
        "FreeType License (FTL) / GPLv2",
        "licenses/freetype-ftl.txt",
        "FreeType\n"
        "Copyright David Turner, Robert Wilhelm, and Werner Lemberg.",
    },
    {
        "libjpeg-turbo",
        "BSD-style license",
        "licenses/libjpeg-turbo-bsd.txt",
        "libjpeg-turbo\n"
        "Copyright libjpeg-turbo contributors.",
    },
    {
        "zlib",
        "zlib License",
        "licenses/zlib.txt",
        "zlib compression library\n"
        "Copyright Jean-loup Gailly and Mark Adler.",
    },
    {
        "GLFW",
        "zlib/libpng license",
        "licenses/glfw-zlib-libpng.txt",
        "GLFW\n"
        "Copyright GLFW contributors.",
    },
    {
        "Yoga Layout",
        "MIT License",
        "licenses/yoga-mit.txt",
        "Yoga Layout\n"
        "Copyright Meta Platforms, Inc. and affiliates.",
    },
    {
        "NanoVG",
        "zlib License",
        "licenses/nanovg-zlib.txt",
        "NanoVG\n"
        "Copyright Mikko Mononen.",
    },
    {
        "{fmt}",
        "MIT License",
        "licenses/fmt-mit.txt",
        "fmt — A modern formatting library\n"
        "Copyright Victor Zverovich and contributors.",
    },
    {
        "libromfs",
        "MIT License",
        "licenses/libromfs-mit.txt",
        "libromfs\n"
        "Copyright libromfs contributors.",
    },
    {
        "tweeny",
        "MIT License",
        "licenses/tweeny-mit.txt",
        "tweeny — C++ tweening library\n"
        "Copyright Moosetacular and contributors.",
    },
    {
        "Material Icons",
        "Apache License 2.0",
        "licenses/material-icons-apache-2.0.txt",
        "Material Icons font (Borealis resources)\n"
        "Copyright Google LLC.",
    },
};

static std::string loadEmbeddedLicense(const LicenseEntry &entry)
{
	std::string path = std::string(BRLS_RESOURCES) + entry.resourcePath;
	std::string text = brls::loadFileContents(path);
	if (text.empty())
		return "Could not load license file:\n" + path;

	while (!text.empty() && (text.back() == '\n' || text.back() == '\r'))
		text.pop_back();

	if (entry.preamble && entry.preamble[0])
		return std::string(entry.preamble) + "\n\n" + text;
	return text;
}

static NVGcolor themeColor(const char *key)
{
	return brls::Application::getTheme()[key];
}

static void noFocusOrHighlight(brls::View *view)
{
	if (!view)
		return;
	view->setFocusable(false);
	view->setHideHighlight(true);
	view->setHideHighlightBackground(true);
	view->setHideHighlightBorder(true);
	view->setHideClickAnimation(true);
}

static brls::Label *bodyLabel(const char *text, int fontSize = 16,
                              brls::HorizontalAlign align = brls::HorizontalAlign::LEFT)
{
	auto *label = new brls::Label();
	label->setText(text);
	label->setFontSize(fontSize);
	label->setSingleLine(false);
	label->setHorizontalAlign(align);
	return label;
}

static brls::Header *sectionHeader(const char *title, const char *subtitle = nullptr, float marginTop = 20.0f)
{
	auto *header = new brls::Header();
	header->setTitle(title);
	if (subtitle && subtitle[0])
		header->setSubtitle(subtitle);
	header->setMarginTop(marginTop);
	header->setMarginBottom(8);
	noFocusOrHighlight(header);
	return header;
}

static brls::Box *surfaceCard(float padding = 20.0f)
{
	auto *card = new brls::Box(brls::Axis::COLUMN);
	card->setPadding(padding);
	card->setCornerRadius(12);
	card->setMarginBottom(12);
	card->setBackgroundColor(themeColor("brls/sidebar/background"));
	return card;
}

static brls::Box *groupedListCard()
{
	return surfaceCard(4);
}

static void configureAppletFrameSection(brls::View *view, const char *sectionTitle)
{
	if (!view)
		return;
	brls::AppletFrameItem *item = view->getAppletFrameItem();
	item->title = sectionTitle;
	item->setIconFromRes("img/firefox_logo.png");
}

static void addActionRow(brls::Box *box, const char *title, const char *detail, std::function<void()> fn)
{
	auto *cell = new brls::DetailCell();
	cell->setText(title);
	cell->setDetailText(detail);
	cell->registerClickAction([fn](brls::View *) {
		fn();
		return true;
	});
	box->addView(cell);
}

static void addCreditLine(brls::Box *box, const char *name, const char *detail)
{
	auto *row = new brls::Box(brls::Axis::COLUMN);
	row->setMarginBottom(8);
	auto *who = bodyLabel(name, 17);
	auto *what = bodyLabel(detail, 14);
	what->setTextColor(themeColor("brls/list/listItem_value_color"));
	what->setMarginTop(2);
	noFocusOrHighlight(who);
	noFocusOrHighlight(what);
	row->addView(who);
	row->addView(what);
	noFocusOrHighlight(row);
	box->addView(row);
}

static brls::Box *makeCreditsPanel()
{
	auto *card = surfaceCard();
	addCreditLine(card, "Nathantendo & shodowlo", "Host, launcher, and integration");
	addCreditLine(card, "mnnobre", "lkl-switch");
	addCreditLine(card, "Mozilla", "Firefox ESR");
	addCreditLine(card, "Communities", "LKL, libnx, devkitPro, Mesa, Debian, nx-hbloader");
	addCreditLine(card, "ouncebrew", "Switch 2 tooling (kaiHEN, OunceVK, and related)");

	auto *thanks = bodyLabel("UI by Borealis — thanks to Natinusala, xfangfang, and contributors.", 14);
	thanks->setTextColor(themeColor("brls/list/listItem_value_color"));
	thanks->setMarginTop(12);
	noFocusOrHighlight(thanks);
	card->addView(thanks);
	return card;
}

static brls::View *makeLicenseDetailView(const std::string &title, const std::string &detail,
                                         const std::string &body)
{
	auto *scroll = new brls::ScrollingFrame();
	scroll->setGrow(1.0f);
	gx_borealis_configure_applet_frame_brand(scroll);
	auto *box = new brls::Box(brls::Axis::COLUMN);
	box->setPadding(24);
	scroll->setContentView(box);

	box->addView(sectionHeader(title.c_str(), detail.c_str(), 0));
	auto *text = bodyLabel(body.c_str(), 15);
	text->setMarginTop(8);
	box->addView(text);
	return scroll;
}

static void openLicenseDetail(const std::string &title, const std::string &detail, const std::string &body)
{
	if (!s_appletFrame) {
		brls::Application::notify("Could not open license view.");
		return;
	}
	s_appletFrame->pushContentView(makeLicenseDetailView(title, detail, body));
}

static void pushAboutSubview(brls::View *view)
{
	if (!s_appletFrame) {
		brls::Application::notify("Could not open About section.");
		return;
	}
	s_appletFrame->pushContentView(view);
}

static brls::Box *makeLicenseListCell(const LicenseEntry &entry)
{
	auto *cell = new brls::Box(brls::Axis::COLUMN);
	cell->setFocusable(true);
	cell->setAlignItems(brls::AlignItems::CENTER);
	cell->setPaddingTop(12.5f);
	cell->setPaddingBottom(12.5f);
	cell->setPaddingLeft(20.0f);
	cell->setPaddingRight(20.0f);

	auto *name = bodyLabel(entry.component, 17, brls::HorizontalAlign::CENTER);
	auto *detail = bodyLabel(entry.detail, 14, brls::HorizontalAlign::CENTER);
	detail->setTextColor(themeColor("brls/list/listItem_value_color"));
	detail->setMarginTop(4);
	cell->addView(name);
	cell->addView(detail);

	std::string licenseTitle = entry.component;
	std::string licenseDetail = entry.detail;
	std::string resourcePath = entry.resourcePath;
	std::string preamble = entry.preamble ? entry.preamble : "";
	cell->registerClickAction([licenseTitle, licenseDetail, resourcePath, preamble](brls::View *) {
		LicenseEntry e{licenseTitle.c_str(), licenseDetail.c_str(), resourcePath.c_str(),
		               preamble.empty() ? nullptr : preamble.c_str()};
		openLicenseDetail(licenseTitle, licenseDetail, loadEmbeddedLicense(e));
		return true;
	});
	return cell;
}

static brls::Box *makeLicensesPanel()
{
	auto *card = groupedListCard();
	for (const LicenseEntry &entry : kLicenses)
		card->addView(makeLicenseListCell(entry));
	return card;
}

static brls::View *makeCreditsSubview()
{
	auto *scroll = new brls::ScrollingFrame();
	scroll->setGrow(1.0f);
	configureAppletFrameSection(scroll, "Credits");

	auto *box = new brls::Box(brls::Axis::COLUMN);
	box->setPadding(20);
	box->setPaddingBottom(40);
	scroll->setContentView(box);

	box->addView(makeCreditsPanel());

	auto *footer = bodyLabel(
	    "Not affiliated with Mozilla, Debian, or Nintendo. Firefox® and the Firefox logo are trademarks of "
	    "the Mozilla Foundation.",
	    13);
	footer->setMarginTop(16);
	footer->setTextColor(themeColor("brls/list/listItem_value_color"));
	noFocusOrHighlight(footer);
	box->addView(footer);

	return scroll;
}

static brls::View *makeLicensesSubview()
{
	auto *scroll = new brls::ScrollingFrame();
	scroll->setGrow(1.0f);
	configureAppletFrameSection(scroll, "Open source licenses");

	auto *box = new brls::Box(brls::Axis::COLUMN);
	box->setPadding(20);
	box->setPaddingTop(8);
	box->setPaddingBottom(40);
	scroll->setContentView(box);

	box->addView(sectionHeader("Components", "Press A to read a notice", 0));
	box->addView(makeLicensesPanel());

	return scroll;
}

} // namespace

void gx_borealis_about_set_applet_frame(brls::AppletFrame *frame)
{
	s_appletFrame = frame;
}

void gx_borealis_about_refresh_applet_frame_theme(void)
{
	if (!s_appletFrame)
		return;
	brls::Theme theme = brls::Application::getTheme();
	s_appletFrame->setBackgroundColor(theme["brls/background"]);
	if (brls::Box *header = s_appletFrame->getHeader())
		header->setLineColor(theme["brls/applet_frame/separator"]);
}

brls::View *gx_borealis_make_about_tab()
{
	auto *scroll = new brls::ScrollingFrame();
	auto *box = new brls::Box(brls::Axis::COLUMN);
	box->setPadding(8);
	box->setPaddingBottom(32);
	scroll->setContentView(box);

	box->addView(gx_borealis_make_home_header());

	auto *tagline = bodyLabel(
	    "Firefox for Nintendo Switch — Debian ESR on Linux (LKL) with a Wayland compositor.", 17);
	tagline->setMarginTop(4);
	tagline->setMarginBottom(16);
	noFocusOrHighlight(tagline);
	box->addView(tagline);

	addActionRow(box, "Credits", "People and projects", [] { pushAboutSubview(makeCreditsSubview()); });
	addActionRow(box, "Open source licenses", "Third-party notices",
	             [] { pushAboutSubview(makeLicensesSubview()); });

	return scroll;
}