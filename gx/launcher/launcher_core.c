/*
 * Settings and browser launch (launch.txt) shared by launcher UIs.
 */
#include <switch.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include "../brand.h"
#include "../keys.h"
#include "../paths.h"
#include "launcher_api.h"
#include "update.h"
#ifdef GX_USE_BOREALIS
#include "borealis_loading.h"
#endif

static struct gx_launcher_settings settings = { 0, 1, 1, { 0 }, 1, 0, { 0 }, -1, 0, 0, 0, 0 };

static int launcher_system_is_dark(void)
{
	ColorSetId theme = ColorSetId_Light;

	if (R_SUCCEEDED(setsysInitialize())) {
		setsysGetColorSetId(&theme);
		setsysExit();
	}
	return theme == ColorSetId_Dark;
}

int gx_launcher_use_dark_theme(void)
{
	switch (settings.theme_mode) {
	case GX_THEME_LIGHT:
		return 0;
	case GX_THEME_DARK:
		return 1;
	default:
		return launcher_system_is_dark();
	}
}

struct gx_launcher_settings *gx_launcher_settings(void)
{
	return &settings;
}

void gx_launcher_load_settings(void)
{
	FILE *f = fopen(gx_app_path("settings.ini"), "r");
	char line[600];

	for (int i = 0; i < GX_INPUTS; i++)
		settings.keys[i] = gx_inputs[i].default_key;
	while (f && fgets(line, sizeof(line), f)) {
		char *v = strchr(line, '=');

		if (!v)
			continue;
		*v++ = 0;
		v[strcspn(v, "\r\n")] = 0;
		if (!strcmp(line, "diagnostics"))
			settings.diagnostics = !!atoi(v);
		else if (!strcmp(line, "async_disk"))
			settings.async_disk = !!atoi(v);
		else if (!strcmp(line, "priorities"))
			settings.priorities = !!atoi(v);
		else if (!strcmp(line, "check_updates"))
			settings.check_updates = !!atoi(v);
		else if (!strcmp(line, "update_channel")) {
			int ch = atoi(v);

			if (ch == GX_UPDATE_CHANNEL_STABLE || ch == GX_UPDATE_CHANNEL_NIGHTLY)
				settings.update_channel = ch;
		} else if (!strcmp(line, "installed_release_tag"))
			snprintf(settings.installed_release_tag, sizeof(settings.installed_release_tag), "%s", v);
		else if (!strcmp(line, "installed_release_channel")) {
			int ch = atoi(v);

			if (ch == GX_UPDATE_CHANNEL_STABLE || ch == GX_UPDATE_CHANNEL_NIGHTLY)
				settings.installed_release_channel = ch;
		} else if (!strcmp(line, "hires"))
			settings.hires = !!atoi(v);
		else if (!strcmp(line, "multiprocess"))
			settings.multiprocess = !!atoi(v);
		else if (!strcmp(line, "profile_mb"))
			settings.profile_mb = atoi(v);
		else if (!strcmp(line, "theme_mode")) {
			int mode = atoi(v);

			if (mode >= GX_THEME_FOLLOW_SYSTEM && mode <= GX_THEME_DARK)
				settings.theme_mode = mode;
		}
		else if (!strncmp(line, "key_", 4))
			for (int i = 0; i < GX_INPUTS; i++)
				if (!strcmp(line + 4, gx_inputs[i].setting))
					settings.keys[i] = (int)strtol(v, NULL, 0);
	}
	if (f)
		fclose(f);
	if (settings.theme_mode < GX_THEME_FOLLOW_SYSTEM || settings.theme_mode > GX_THEME_DARK)
		settings.theme_mode = GX_THEME_FOLLOW_SYSTEM;
}

void gx_launcher_save_settings(void)
{
	FILE *f = fopen(gx_app_path("settings.ini"), "w");

	if (!f)
		return;
	fprintf(f,
		"diagnostics=%d\nasync_disk=%d\npriorities=%d\ncheck_updates=%d\nupdate_channel=%d\nhires=%d\nmultiprocess=%d\ntheme_mode=%d\n",
		settings.diagnostics, settings.async_disk, settings.priorities, settings.check_updates,
		settings.update_channel, settings.hires, settings.multiprocess, settings.theme_mode);
	if (settings.installed_release_tag[0])
		fprintf(f, "installed_release_tag=%s\ninstalled_release_channel=%d\n",
		    settings.installed_release_tag, settings.installed_release_channel);
	fprintf(f, "profile_mb=%d\n", settings.profile_mb);
	for (int i = 0; i < GX_INPUTS; i++)
		fprintf(f, "key_%s=%d\n", gx_inputs[i].setting, settings.keys[i]);
	fclose(f);
}

#define GX_APPDATA_INI "appdata.ini"

/* -1: read from disk; 0/1: cached for this process. */
static int warning_seen_cache = -1;

int gx_launcher_has_seen_warning(void)
{
	FILE *f;
	char line[256];
	char path[FS_MAX_PATH + 32];

	if (warning_seen_cache >= 0)
		return warning_seen_cache;
	snprintf(path, sizeof(path), "%s/%s", gx_app_dir(), GX_APPDATA_INI);
	if (!access(gx_app_path("experimental_notice.ok"), F_OK)) {
		warning_seen_cache = 1;
		return 1;
	}
	f = fopen(path, "r");
	if (!f) {
		warning_seen_cache = 0;
		return 0;
	}
	while (fgets(line, sizeof(line), f)) {
		char *v = strchr(line, '=');

		if (!v)
			continue;
		*v++ = 0;
		v[strcspn(v, "\r\n")] = 0;
		if (!strcmp(line, "has_seen_warning")) {
			int seen = !!atoi(v);

			fclose(f);
			warning_seen_cache = seen;
			return seen;
		}
	}
	fclose(f);
	warning_seen_cache = 0;
	return 0;
}

void gx_launcher_mark_warning_seen(void)
{
	FILE *f;
	char path[FS_MAX_PATH + 32];

	warning_seen_cache = 1;
	snprintf(path, sizeof(path), "%s", gx_app_dir());
	mkdir(path, 0777);
	snprintf(path, sizeof(path), "%s/%s", gx_app_dir(), GX_APPDATA_INI);
	f = fopen(path, "w");
	if (!f)
		return;
	fprintf(f, "has_seen_warning=1\n");
	fflush(f);
	fsync(fileno(f));
	fclose(f);
	remove(gx_app_path("experimental_notice.ok"));
}

void gx_launcher_clear_launch_files(void)
{
	remove(gx_app_path("launch.txt"));
	remove(gx_app_path("launch.txt.part"));
}

static int write_launch_command(const char *out)
{
	char dir[FS_MAX_PATH], final[FS_MAX_PATH + 16], part[FS_MAX_PATH + 20];
	FILE *f;

	/* Same canonical folder as virtio mount (gx_image_path in host_nx.c). */
	(void)gx_image_path();
	snprintf(dir, sizeof(dir), "%s", gx_app_dir());
	mkdir(dir, 0777);
	snprintf(final, sizeof(final), "%s/launch.txt", dir);
	snprintf(part, sizeof(part), "%s/launch.txt.part", dir);
	gx_launcher_clear_launch_files();
	remove(part);
	f = fopen(part, "w");
	if (!f || fputs(out, f) < 0) {
		if (f)
			fclose(f);
		remove(part);
		gx_launcher_clear_launch_files();
		return -1;
	}
	fflush(f);
	fsync(fileno(f));
	fclose(f);
	remove(final);
	if (rename(part, final)) {
		remove(part);
		gx_launcher_clear_launch_files();
		return -1;
	}
	return 0;
}

static int start_browser(const char *command_line);

int gx_launcher_preflight(void)
{
	FILE *old;

	remove(gx_app_path("gx.nro"));
	if ((old = fopen(gx_app_path("programs.txt"), "r"))) {
		char first[32] = "";
		int built = fgets(first, sizeof(first), old) && !strncmp(first, "[Chromium NX]", 13);

		fclose(old);
		if (built)
			remove(gx_app_path("programs.txt"));
	}
	/* Leftover launch.txt from a cancelled reload or crash makes the next
	 * launcher entry jump straight into a broken browser boot. */
	gx_launcher_clear_launch_files();
	return 0;
}

int gx_launcher_ask(const char *header, const char *hint, const char *initial, char *out, size_t len)
{
	SwkbdConfig kbd;
	Result rc;

	if (R_FAILED(swkbdCreate(&kbd, 0)))
		return 0;
	swkbdConfigMakePresetDefault(&kbd);
	swkbdConfigSetType(&kbd, SwkbdType_Normal);
	swkbdConfigSetHeaderText(&kbd, header);
	swkbdConfigSetGuideText(&kbd, hint);
	if (initial)
		swkbdConfigSetInitialText(&kbd, initial);
	rc = swkbdShow(&kbd, out, len);
	swkbdClose(&kbd);
	return R_SUCCEEDED(rc) && out[0];
}

void gx_launcher_to_url(const char *in, char *out, size_t len)
{
	int address = !strchr(in, ' ') && strchr(in, '.') && in[strlen(in) - 1] != '.';

	if (address) {
		snprintf(out, len, "%s%s", strstr(in, "://") ? "" : "https://", in);
		return;
	}
	size_t n = snprintf(out, len, "https://www.google.com/search?q=");

	for (const unsigned char *p = (const unsigned char *)in; *p && n + 4 < len; p++) {
		if ((*p >= 'a' && *p <= 'z') || (*p >= 'A' && *p <= 'Z') || (*p >= '0' && *p <= '9') ||
		    strchr("-_.~", *p))
			out[n++] = *p;
		else if (*p == ' ')
			out[n++] = '+';
		else
			n += snprintf(out + n, len - n, "%%%02X", *p);
	}
	out[n] = 0;
}

static char launch_error[160];
static int go_tv, go_private;
static int go_full, go_mode = 1, go_portrait;

void gx_launcher_clear_go_flags(void)
{
	go_tv = go_private = go_full = go_portrait = 0;
	go_mode = 1;
}

void gx_launcher_set_go_private(int on)
{
	go_private = on;
}

void gx_launcher_set_go_tv(int on)
{
	go_tv = on;
}

void gx_launcher_set_go_full(int on)
{
	go_full = on;
}

void gx_launcher_set_go_mode(int mode)
{
	go_mode = mode;
}

void gx_launcher_set_go_portrait(int on)
{
	go_portrait = on;
}

const char *gx_launcher_last_error(void)
{
	return launch_error;
}

int gx_launcher_has_firefox_image(void)
{
	char canonical[FS_MAX_PATH];

	snprintf(canonical, sizeof(canonical), "%s/" GX_IMAGE, GX_DEFAULT_DIR);
	return access(gx_app_path(GX_IMAGE), F_OK) == 0 || access(canonical, F_OK) == 0;
}

#ifdef __SWITCH2__
#define FIREFOX_COMMAND \
	"-w -c3 MOZ_CRASHREPORTER_DISABLE=1 MOZ_DISABLE_CONTENT_SANDBOX=1 MOZ_DISABLE_RDD_SANDBOX=1 " \
	"MOZ_DISABLE_SOCKET_PROCESS_SANDBOX=1 MOZ_DISABLE_GMP_SANDBOX=1 MOZ_DISABLE_UTILITY_SANDBOX=1 " \
	"MOZ_ENABLE_WAYLAND=1 MOZ_FORCE_DISABLE_E10S=1 " \
	"WGPU_ALLOW_UNDERLYING_NONCOMPLIANT_ADAPTER=1 LD_LIBRARY_PATH=/run/gx " \
	"@" GX_IMAGE " =" GX_PROFILE " /usr/lib/firefox-esr/firefox-esr "
#else
#define FIREFOX_COMMAND \
	"-w -c3 MOZ_CRASHREPORTER_DISABLE=1 MOZ_DISABLE_CONTENT_SANDBOX=1 MOZ_DISABLE_RDD_SANDBOX=1 " \
	"MOZ_DISABLE_SOCKET_PROCESS_SANDBOX=1 MOZ_DISABLE_GMP_SANDBOX=1 MOZ_DISABLE_UTILITY_SANDBOX=1 " \
	"MOZ_ENABLE_WAYLAND=1 MOZ_FORCE_DISABLE_E10S=1 " \
	"@" GX_IMAGE " =" GX_PROFILE " /usr/lib/firefox-esr/firefox-esr "
#endif

const char *gx_launcher_default_browser_command(void)
{
	static char cmd[4096];

	snprintf(cmd, sizeof(cmd), "%s--profile /root/ffprofile --no-remote", FIREFOX_COMMAND);
	return cmd;
}

static int start_browser(const char *command_line)
{
	char args[FS_MAX_PATH + 32];

	if (!command_line || !command_line[0]) {
		snprintf(launch_error, sizeof(launch_error), "no launch command");
		return -1;
	}
	if (write_launch_command(command_line)) {
		snprintf(launch_error, sizeof(launch_error), "cannot write launch.txt");
		return -1;
	}
	gx_log_boot_begin("launcher envSetNextLoad");
	snprintf(args, sizeof(args), "\"%s\" --browser", gx_self());
	if (R_FAILED(envSetNextLoad(gx_self(), args))) {
		gx_launcher_clear_launch_files();
		snprintf(launch_error, sizeof(launch_error), "the loader cannot start the browser");
		return -1;
	}
	/* First-import handoff: return and let the Borealis main loop call
	 * Application::quit() once (runDeferredLaunch). _exit or prepare_* here
	 * left EGL/window state inconsistent and crashed on the browser splash. */
	return 0;
}

int gx_launcher_launch(const char *url)
{
	static char cmd[4096], out[4600];
	char *p, opts[256] = "";

	if (!url)
		url = "";

#ifdef __SWITCH2__
	{
		u64 sys = 0;

		if (R_SUCCEEDED(svcGetInfo(&sys, InfoType_SystemResourceSizeTotal, CUR_PROCESS_HANDLE, 0)) && !sys) {
			snprintf(launch_error, sizeof(launch_error),
				 "This game cannot lend " GX_BRAND_NAME " its memory: start hbmenu from another game");
			return -1;
		}
	}
#endif

	/* settings.multiprocess is Chromium-only (-P); Firefox always uses libgxproc vfork. */
	snprintf(cmd, sizeof(cmd), "%s--profile /root/ffprofile --no-remote%s", FIREFOX_COMMAND,
		 go_private ? " --private-window" : "");
	p = cmd;
	if (settings.diagnostics)
		strcat(opts, "-p ");
	/* -xd sync virtio-blk (async_disk off); -xp guest thread priorities off. */
	if (!settings.async_disk || !settings.priorities) {
		strcat(opts, "-x");
		if (!settings.async_disk)
			strcat(opts, "d");
		if (!settings.priorities)
			strcat(opts, "p");
		strcat(opts, " ");
	}
	if (settings.profile_mb > 0)
		snprintf(opts + strlen(opts), sizeof(opts) - strlen(opts), "-S%d ", settings.profile_mb);
#ifdef __SWITCH2__
	if (settings.hires)
		strcat(opts, "-4 ");
#else
	if (!settings.hires)
		strcat(opts, "-l ");
#endif
	snprintf(opts + strlen(opts), sizeof(opts) - strlen(opts), "-M%d ", go_mode);
	if (go_full)
		strcat(opts, "-F ");
	if (go_tv)
		strcat(opts, "-T ");
	if (go_portrait)
		strcat(opts, "-R ");
	for (int i = 0; i < GX_INPUTS; i++)
		if (settings.keys[i] != gx_inputs[i].default_key) {
			strcat(opts, "-K");
			for (int j = 0; j < GX_INPUTS; j++)
				snprintf(opts + strlen(opts), sizeof(opts) - strlen(opts), "%s%d", j ? "," : "",
					 settings.keys[j]);
			strcat(opts, " ");
			break;
		}
	snprintf(out, sizeof(out), "%s%s%s%s\n", opts, p, url[0] ? " " : "", url);
	return start_browser(out);
}