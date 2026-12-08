/*
 * About tab: branding, credits, Borealis thanks, and OSS license texts.
 */
#include <borealis.hpp>
#include <borealis/core/assets.hpp>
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
	const char *body;
};

static const LicenseEntry kLicenses[] = {
    {
        "FirefoNX host",
        "GNU GPL v2 · Nathantendo, shodowlo",
        "FirefoNX / gx host (launcher, Linux loader, Wayland compositor, and Horizon integration)\n"
        "Copyright (C) Nathantendo, shodowlo\n\n"
        "This program is free software; you can redistribute it and/or modify it under the terms of the GNU "
        "General Public License as published by the Free Software Foundation; either version 2 of the License, "
        "or (at your option) any later version.\n\n"
        "This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even "
        "the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public "
        "License for more details.\n\n"
        "You should have received a copy of the GNU General Public License along with this program. If not, see "
        "https://www.gnu.org/licenses/old-licenses/gpl-2.0.html",
    },
    {
        "Mozilla Firefox ESR",
        "Mozilla Public License 2.0",
        "Mozilla Firefox ESR\n"
        "Copyright Mozilla Foundation and contributors.\n\n"
        "Firefox is made available under the Mozilla Public License 2.0 (MPL-2.0). Debian packages in the guest "
        "image may include additional works under their respective licenses; see sources.debian.org.\n\n"
        "Firefox and the Firefox logo are trademarks of the Mozilla Foundation. FirefoNX is not affiliated with "
        "Mozilla.",
    },
    {
        "Linux kernel (LKL)",
        "GNU GPL v2",
        "Linux kernel, used through Linux as a Library (LKL).\n"
        "Copyright Linus Torvalds and many contributors.\n\n"
        "Licensed under the GNU General Public License version 2. See https://www.gnu.org/licenses/gpl-2.0.html",
    },
    {
        "libnx / devkitPro",
        "ISC License (libnx); mixed (devkitPro)",
        "libnx and devkitPro toolchains\n"
        "Copyright devkitPro contributors and Nintendo Switch homebrew authors.\n\n"
        "libnx is distributed under the ISC License (see third_party_licenses/libnx-isc.txt in the FirefoNX "
        "repository). Other devkitPro tooling may be under GPLv3 or other licenses as stated in each package.",
    },
    {
        "Borealis",
        "Apache License 2.0",
        "Borealis UI library\n"
        "Copyright Natinusala, xfangfang, and Borealis contributors.\n\n"
        "Licensed under the Apache License, Version 2.0. You may obtain a copy of the License at\n"
        "http://www.apache.org/licenses/LICENSE-2.0\n\n"
        "Unless required by applicable law or agreed to in writing, software distributed under the License is "
        "distributed on an \"AS IS\" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.",
    },
    {
        "Mesa 3D",
        "MIT and other permissive licenses",
        "The Mesa 3D Graphics Library\n"
        "Copyright Mesa contributors.\n\n"
        "Mesa components are under MIT, BSD, and other licenses as noted in Mesa source distributions.",
    },
    {
        "FreeType",
        "FreeType License (FTL) / GPLv2",
        "FreeType\n"
        "Copyright David Turner, Robert Wilhelm, and Werner Lemberg.\n\n"
        "Distributed under the FreeType Project LICENSE (FTL) or GPLv2, at your option, as described in the FreeType "
        "distribution.",
    },
    {
        "libjpeg-turbo",
        "BSD-style license",
        "libjpeg-turbo\n"
        "Copyright libjpeg-turbo contributors.\n\n"
        "See the libjpeg-turbo LICENSE.md in its source distribution.",
    },
    {
        "zlib",
        "zlib License",
        "zlib compression library\n"
        "Copyright Jean-loup Gailly and Mark Adler.\n\n"
        "This software is provided 'as-is', without any express or implied warranty.",
    },
    {
        "GLFW",
        "zlib/libpng license",
        "GLFW\n"
        "Copyright GLFW contributors.\n\n"
        "Licensed under the zlib/libpng license. See GLFW's LICENSE.md.",
    },
    {
        "Yoga Layout",
        "MIT License",
        "Yoga Layout\n"
        "Copyright Meta Platforms, Inc. and affiliates.\n\n"
        "Permission is hereby granted, free of charge, to any person obtaining a copy of this software and associated "
        "documentation files, to deal in the Software without restriction, subject to the conditions in the MIT "
        "License.",
    },
    {
        "NanoVG",
        "zlib License",
        "NanoVG\n"
        "Copyright Mikko Mononen.\n\n"
        "Licensed under the zlib license.",
    },
    {
        "{fmt}",
        "MIT License",
        "fmt — A modern formatting library\n"
        "Copyright Victor Zverovich and contributors.\n\n"
        "Distributed under the MIT License.",
    },
    {
        "libromfs",
        "MIT License",
        "libromfs\n"
        "Copyright libromfs contributors.\n\n"
        "Distributed under the MIT License.",
    },
    {
        "tweeny",
        "MIT License",
        "tweeny — C++ tweening library\n"
        "Copyright Moosetacular.\n\n"
        "Distributed under the MIT License.",
    },
    {
        "Material Icons",
        "Apache License 2.0",
        "Material Icons font (Borealis resources)\n"
        "Copyright Google LLC.\n\n"
        "Licensed under the Apache License, Version 2.0.",
    },
};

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
		std::string licenseBody = entry.body;
		cell->registerClickAction([licenseTitle, licenseDetail, licenseBody](brls::View *) {
			openLicenseDetail(licenseTitle, licenseDetail, licenseBody);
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