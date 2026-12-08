/*
 * About tab: branding, credits, Borealis thanks, and OSS license texts.
 */
#include <borealis.hpp>
#include <borealis/core/assets.hpp>
#include <borealis/core/util.hpp>
#include <borealis/views/applet_frame.hpp>
#include <borealis/views/cells/cell_detail.hpp>
#include <borealis/views/header.hpp>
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

static brls::Label *bodyLabel(const char *text, int fontSize = 16)
{
	auto *label = new brls::Label();
	label->setText(text);
	label->setFontSize(fontSize);
	label->setSingleLine(false);
	label->setHorizontalAlign(brls::HorizontalAlign::LEFT);
	return label;
}

static brls::Header *sectionHeader(const char *title, const char *subtitle = nullptr)
{
	auto *header = new brls::Header();
	header->setTitle(title);
	if (subtitle && subtitle[0])
		header->setSubtitle(subtitle);
	header->setMarginTop(8);
	header->setMarginBottom(4);
	noFocusOrHighlight(header);
	return header;
}

static brls::Box *surfaceCard()
{
	auto *card = new brls::Box(brls::Axis::COLUMN);
	card->setPadding(16);
	card->setCornerRadius(8);
	card->setMarginBottom(8);
	card->setBackgroundColor(themeColor("brls/sidebar/background"));
	return card;
}

static void addCreditLine(brls::Box *box, const char *name, const char *detail)
{
	auto *row = new brls::Box(brls::Axis::COLUMN);
	row->setMarginBottom(10);
	auto *who = bodyLabel(name, 18);
	auto *what = bodyLabel(detail, 15);
	what->setTextColor(themeColor("brls/list/listItem_value_color"));
	what->setMarginTop(2);
	noFocusOrHighlight(who);
	noFocusOrHighlight(what);
	row->addView(who);
	row->addView(what);
	noFocusOrHighlight(row);
	box->addView(row);
}

static brls::View *makeLicenseDetailView(const std::string &title, const std::string &detail,
                                         const std::string &body)
{
	auto *scroll = new brls::ScrollingFrame();
	scroll->setGrow(1.0f);
	gx_borealis_configure_applet_frame_brand(scroll);
	auto *box = new brls::Box(brls::Axis::COLUMN);
	box->setPadding(20);
	scroll->setContentView(box);

	box->addView(sectionHeader(title.c_str(), detail.c_str()));
	auto *text = bodyLabel(body.c_str(), 16);
	text->setMarginTop(4);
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

} // namespace

void gx_borealis_about_set_applet_frame(brls::AppletFrame *frame)
{
	s_appletFrame = frame;
}

brls::View *gx_borealis_make_about_tab()
{
	auto *scroll = new brls::ScrollingFrame();
	auto *box = new brls::Box(brls::Axis::COLUMN);
	box->setPadding(12);
	box->setPaddingBottom(32);
	scroll->setContentView(box);

	box->addView(gx_borealis_make_home_header());

	auto *tagline = bodyLabel(
	    "Firefox on Nintendo Switch — Linux as a library, Debian Firefox ESR, and a Wayland compositor on the "
	    "console GPU.",
	    17);
	tagline->setMarginTop(4);
	tagline->setMarginBottom(16);
	noFocusOrHighlight(tagline);
	box->addView(tagline);

	box->addView(sectionHeader("Credits", "People and projects behind FirefoNX"));
	auto *creditsCard = surfaceCard();
	addCreditLine(creditsCard, "Nathantendo & shodowlo", "FirefoNX host, launcher, and integration");
	addCreditLine(creditsCard, "mnnobre", "lkl-switch — Linux inside an NRO");
	addCreditLine(creditsCard, "Mozilla", "Firefox ESR");
	addCreditLine(creditsCard, "Communities", "LKL, libnx, devkitPro, Mesa, Debian, nx-hbloader");
	addCreditLine(creditsCard, "ouncebrew", "kaiHEN, ounce-devkit, libounce & OunceVK (Switch 2)");
	box->addView(creditsCard);

	auto *thanksCard = surfaceCard();
	thanksCard->setPadding(20);
	box->addView(sectionHeader("Thank you — Borealis team", nullptr));
	thanksCard->addView(bodyLabel(
	    "Heartfelt thanks to Natinusala, xfangfang, and everyone who builds and maintains Borealis — the "
	    "open-source, Switch-style UI toolkit this home library is built on. Your work is what makes FirefoNX "
	    "feel at home on the console.",
	    17));
	box->addView(thanksCard);

	box->addView(sectionHeader("Open source licenses", "Press A to read a component's notice"));
	auto *hint = bodyLabel("B goes back from a license screen.", 14);
	hint->setTextColor(themeColor("brls/list/listItem_value_color"));
	hint->setMarginBottom(6);
	noFocusOrHighlight(hint);
	box->addView(hint);

	for (const LicenseEntry &entry : kLicenses) {
		auto *cell = new brls::DetailCell();
		cell->setText(entry.component);
		cell->setDetailText(entry.detail);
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
		box->addView(cell);
	}

	auto *footer = bodyLabel(
	    "FirefoNX is not affiliated with Mozilla, Debian, or Nintendo. Firefox® and the Firefox logo are "
	    "trademarks of the Mozilla Foundation.",
	    14);
	footer->setMarginTop(20);
	footer->setTextColor(themeColor("brls/list/listItem_value_color"));
	noFocusOrHighlight(footer);
	box->addView(footer);

	return scroll;
}