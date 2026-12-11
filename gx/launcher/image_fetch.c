/*
 * Fetch firefox.ext4 from GitHub when it is not on the SD card.
 */
#include <switch.h>
#include <curl/curl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include "../brand.h"
#include "../paths.h"
#include "../version.h"
#include "image_fetch.h"
#include "launcher_net.h"
#include "update.h"

static Mutex lock;
static int lock_ready;
static struct gx_image_fetch_status st;
static Thread worker;
static int worker_on;
static volatile int cancel_wanted;

static void lock_init_once(void)
{
	if (!lock_ready) {
		mutexInit(&lock);
		lock_ready = 1;
	}
}

static int net_up(void)
{
	return gx_launcher_net_init();
}

void gx_image_fetch_status(struct gx_image_fetch_status *out)
{
	lock_init_once();
	mutexLock(&lock);
	*out = st;
	mutexUnlock(&lock);
}

void gx_image_fetch_cancel(void)
{
	__atomic_store_n(&cancel_wanted, 1, __ATOMIC_SEQ_CST);
}

static CURL *easy(const char *url)
{
	CURL *c = curl_easy_init();

	if (!c)
		return NULL;
	curl_easy_setopt(c, CURLOPT_URL, url);
	curl_easy_setopt(c, CURLOPT_FOLLOWLOCATION, 1L);
	curl_easy_setopt(c, CURLOPT_USERAGENT, GX_PKG_SLUG "/" GX_VERSION);
	curl_easy_setopt(c, CURLOPT_FAILONERROR, 1L);
	curl_easy_setopt(c, CURLOPT_CONNECTTIMEOUT, 15L);
	curl_easy_setopt(c, CURLOPT_LOW_SPEED_LIMIT, 1024L);
	curl_easy_setopt(c, CURLOPT_LOW_SPEED_TIME, 45L);
	return c;
}

static int progress_cb(void *arg, curl_off_t total, curl_off_t now, curl_off_t upt, curl_off_t upn)
{
	(void)arg;
	(void)upt;
	(void)upn;
	if (__atomic_load_n(&cancel_wanted, __ATOMIC_SEQ_CST))
		return 1;
	mutexLock(&lock);
	st.done = (uint64_t)now;
	if (total > 0)
		st.total = (uint64_t)total;
	mutexUnlock(&lock);
	return 0;
}

static void set_failed(const char *why)
{
	mutexLock(&lock);
	snprintf(st.error, sizeof(st.error), "%s", why);
	st.state = GX_IMAGE_FETCH_FAILED;
	mutexUnlock(&lock);
}

struct text_buf {
	char *data;
	size_t len, room;
};

static size_t to_text_buf(void *p, size_t size, size_t n, void *arg)
{
	struct text_buf *t = arg;
	size_t add = size * n;

	if (t->len + add + 1 > t->room)
		return 0;
	memcpy(t->data + t->len, p, add);
	t->len += add;
	t->data[t->len] = 0;
	return add;
}

/* First `64-hex` in GitHub release notes (markdown inline code). */
static int parse_release_notes_sha256(const char *text, char out[65])
{
	const char *p = text;

	for (p = strchr(text, '`'); p; p = strchr(p + 1, '`')) {
		const char *hex = p + 1;
		int i;

		for (i = 0; i < 64; i++) {
			char c = hex[i];

			if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F')))
				break;
		}
		if (i == 64 && hex[64] == '`') {
			for (int j = 0; j < 64; j++) {
				char c = hex[j];

				out[j] = (c >= 'A' && c <= 'F') ? (char)(c - 'A' + 'a') : c;
			}
			out[64] = 0;
			return 1;
		}
	}
	return 0;
}

static int json_unquote(const char **pp, char *out, size_t out_len)
{
	const char *p = *pp;

	if (!p || *p != '"')
		return 0;
	for (p++; *p && *p != '"'; p++) {
		size_t n = strlen(out);

		if (n + 1 >= out_len)
			return 0;
		if (*p == '\\' && p[1]) {
			out[n] = *++p;
			out[n + 1] = 0;
		} else {
			out[n] = *p;
			out[n + 1] = 0;
		}
	}
	if (*p != '"')
		return 0;
	*pp = p + 1;
	return out[0] != 0;
}

static int copy_json_quoted_value(const char *at, char *out, size_t outlen)
{
	const char *start;

	if (!at)
		return 0;
	at = strchr(at, ':');
	if (!at)
		return 0;
	for (++at; *at == ' ' || *at == '\t'; at++)
		;
	if (*at != '"')
		return 0;
	for (start = ++at; *at && *at != '"'; at++)
		if (*at == '\\')
			at++;
	if (*at != '"')
		return 0;
	if ((size_t)(at - start) + 1 > outlen)
		return 0;
	memcpy(out, start, (size_t)(at - start));
	out[at - start] = 0;
	return 1;
}

static int sha_ext4_from_manifest(const char *tag, char sha_out[65])
{
	char url[384], data[768];
	struct text_buf t = { data, 0, sizeof(data) };
	CURL *c;
	CURLcode rc;
	const char *line;

	sha_out[0] = 0;
	if (!tag || !tag[0])
		return 0;
	snprintf(url, sizeof(url), "https://github.com/%s/releases/download/%s/manifest.txt", UPDATE_REPO, tag);
	c = easy(url);
	if (!c)
		return 0;
	curl_easy_setopt(c, CURLOPT_TIMEOUT, 30L);
	curl_easy_setopt(c, CURLOPT_WRITEFUNCTION, to_text_buf);
	curl_easy_setopt(c, CURLOPT_WRITEDATA, &t);
	rc = curl_easy_perform(c);
	curl_easy_cleanup(c);
	if (rc != CURLE_OK)
		return 0;
	for (line = strtok(data, "\r\n"); line; line = strtok(NULL, "\r\n")) {
		unsigned long long size;
		char name[64];

		if (strncmp(line, "file=", 5))
			continue;
		if (sscanf(line + 5, "%63s %llu %64s", name, &size, sha_out) == 3 && !strcmp(name, GX_IMAGE) &&
		    strlen(sha_out) == 64)
			return 1;
	}
	sha_out[0] = 0;
	return 0;
}

/* CI builds are prereleases: /releases/latest is empty; walk the list instead. */
static int fetch_ext4_release(char *url, size_t url_len, char sha_out[65])
{
	char data[65536], asset_name[48], body[8192];
	struct text_buf t = { data, 0, sizeof(data) };
	const char *tag;
	CURL *c;
	CURLcode rc;

	sha_out[0] = url[0] = 0;
	if (!net_up())
		return 0;
	snprintf(asset_name, sizeof(asset_name), "\"name\": \"%s\"", GX_IMAGE);
	c = easy(GX_FIREFOX_EXT4_RELEASES_API);
	if (!c)
		return 0;
	curl_easy_setopt(c, CURLOPT_TIMEOUT, 45L);
	curl_easy_setopt(c, CURLOPT_WRITEFUNCTION, to_text_buf);
	curl_easy_setopt(c, CURLOPT_WRITEDATA, &t);
	curl_easy_setopt(c, CURLOPT_ACCEPT_ENCODING, "");
	rc = curl_easy_perform(c);
	curl_easy_cleanup(c);
	if (rc != CURLE_OK || !data[0])
		return 0;

	for (tag = strstr(data, "\"tag_name\""); tag; tag = strstr(tag + 10, "\"tag_name\"")) {
		const char *next = strstr(tag + 10, "\"tag_name\"");
		const char *asset = tag;
		const char *body_key = strstr(tag, "\"body\":");
		const char *url_key;
		const char *q;
		char release_tag[64];

		if (!copy_json_quoted_value(tag, release_tag, sizeof(release_tag)))
			continue;
		if (next && body_key && body_key >= next)
			body_key = NULL;
		while (asset && (!next || asset < next)) {
			asset = strstr(asset, asset_name);
			if (!asset || (next && asset >= next))
				break;
			url_key = strstr(asset, "\"browser_download_url\":");
			if (!url_key || url_key - asset > 2048)
				break;
			q = strchr(url_key + 24, '"');
			if (!q || !json_unquote(&q, url, url_len))
				break;
			body[0] = 0;
			if (body_key) {
				q = strchr(body_key + 7, '"');
				if (q)
					(void)json_unquote(&q, body, sizeof(body));
			}
			if (!parse_release_notes_sha256(body, sha_out) && !sha_ext4_from_manifest(release_tag, sha_out))
				sha_out[0] = 0;
			return url[0] != 0;
		}
	}
	return 0;
}

static int hash_file(const char *path, char out[65])
{
	static const char hex[] = "0123456789abcdef";
	FILE *f = fopen(path, "rb");
	Sha256Context ctx;
	u8 hash[SHA256_HASH_SIZE];
	unsigned char *buf = malloc(1 << 20);
	size_t n;
	uint64_t hashed = 0;
	struct stat sb;

	if (!f || !buf) {
		if (f)
			fclose(f);
		free(buf);
		return 0;
	}
	if (!stat(path, &sb)) {
		mutexLock(&lock);
		st.total = (uint64_t)sb.st_size;
		st.done = 0;
		mutexUnlock(&lock);
	}
	sha256ContextCreate(&ctx);
	while ((n = fread(buf, 1, 1 << 20, f)) > 0 &&
	       !__atomic_load_n(&cancel_wanted, __ATOMIC_SEQ_CST)) {
		sha256ContextUpdate(&ctx, buf, n);
		hashed += n;
		mutexLock(&lock);
		st.done = hashed;
		mutexUnlock(&lock);
	}
	fclose(f);
	free(buf);
	if (__atomic_load_n(&cancel_wanted, __ATOMIC_SEQ_CST))
		return 0;
	sha256ContextGetHash(&ctx, hash);
	for (int i = 0; i < SHA256_HASH_SIZE; i++) {
		out[i * 2] = hex[hash[i] >> 4];
		out[i * 2 + 1] = hex[hash[i] & 15];
	}
	out[64] = 0;
	return 1;
}

static void remember_hash(const char *path, const char *sha)
{
	char cache[1100];
	struct stat sb;
	FILE *f;

	snprintf(cache, sizeof(cache), "%s.sha256", path);
	if (stat(path, &sb) || !(f = fopen(cache, "w")))
		return;
	fprintf(f, "%llu %lld %s\n", (unsigned long long)sb.st_size, (long long)sb.st_mtime, sha);
	fclose(f);
}

static void fetch_paths(char *install_dir, char *tmp_dir, char *part, char *staging, char *final)
{
	char idir[FS_MAX_PATH];
	char tdir[FS_MAX_PATH];

	snprintf(idir, sizeof(idir), "%s", GX_DEFAULT_DIR);
	snprintf(tdir, sizeof(tdir), "%s", GX_IMAGE_FETCH_TMP_DIR);
	if (install_dir)
		snprintf(install_dir, FS_MAX_PATH, "%s", idir);
	if (tmp_dir)
		snprintf(tmp_dir, FS_MAX_PATH, "%s", tdir);
	if (final)
		snprintf(final, FS_MAX_PATH, "%.*s/" GX_IMAGE,
			 (int)(FS_MAX_PATH - sizeof("/" GX_IMAGE)), idir);
	if (staging)
		snprintf(staging, FS_MAX_PATH, "%.*s/" GX_IMAGE,
			 (int)(FS_MAX_PATH - sizeof("/" GX_IMAGE)), tdir);
	if (part)
		snprintf(part, FS_MAX_PATH, "%.*s/" GX_IMAGE ".part",
			 (int)(FS_MAX_PATH - sizeof("/" GX_IMAGE ".part")), tdir);
}

static int ensure_dirs(const char *install_dir, const char *tmp_dir)
{
	if (mkdir(install_dir, 0777) && errno != EEXIST)
		return 0;
	if (mkdir(tmp_dir, 0777) && errno != EEXIST)
		return 0;
	return 1;
}

static void worker_main(void *unused)
{
	char install_dir[FS_MAX_PATH];
	char tmp_dir[FS_MAX_PATH];
	char final[FS_MAX_PATH];
	char staging[FS_MAX_PATH];
	char part[FS_MAX_PATH + 16];
	char expected[65];
	char download[512];
	struct stat sb;
	uint64_t resumed = 0;
	CURLcode rc = CURLE_OK;
	FILE *f = NULL;
	CURL *c = NULL;

	(void)unused;
	__atomic_store_n(&cancel_wanted, 0, __ATOMIC_SEQ_CST);
	fetch_paths(install_dir, tmp_dir, part, staging, final);

	if (!net_up()) {
		set_failed("Network is not available");
		return;
	}
	if (!ensure_dirs(install_dir, tmp_dir)) {
		set_failed("Cannot create download folder on the SD card");
		return;
	}

	if (!access(final, F_OK)) {
		mutexLock(&lock);
		st.state = GX_IMAGE_FETCH_DONE;
		st.done = st.total = 0;
		mutexUnlock(&lock);
		return;
	}

	if (!fetch_ext4_release(download, sizeof(download), expected)) {
		set_failed("Could not find firefox.ext4 on GitHub");
		return;
	}

	if (!stat(part, &sb))
		resumed = (uint64_t)sb.st_size;

	c = easy(download);
	if (!c) {
		set_failed("Cannot start download");
		return;
	}
	if (!(f = fopen(part, resumed ? "ab" : "wb"))) {
		curl_easy_cleanup(c);
		set_failed("Cannot write to the SD card");
		return;
	}
	{
		static char buffer[1 << 20];

		setvbuf(f, buffer, _IOFBF, sizeof(buffer));
	}
	curl_easy_setopt(c, CURLOPT_WRITEFUNCTION, fwrite);
	curl_easy_setopt(c, CURLOPT_WRITEDATA, f);
	curl_easy_setopt(c, CURLOPT_NOPROGRESS, 0L);
	curl_easy_setopt(c, CURLOPT_XFERINFOFUNCTION, progress_cb);
	curl_easy_setopt(c, CURLOPT_XFERINFODATA, NULL);
	if (resumed)
		curl_easy_setopt(c, CURLOPT_RESUME_FROM_LARGE, (curl_off_t)resumed);

	appletSetAutoSleepDisabled(true);
	rc = curl_easy_perform(c);
	appletSetAutoSleepDisabled(false);
	if (fclose(f) && rc == CURLE_OK)
		rc = CURLE_WRITE_ERROR;

	if (rc == CURLE_ABORTED_BY_CALLBACK) {
		curl_easy_cleanup(c);
		set_failed("Download cancelled");
		return;
	}
	if (rc != CURLE_OK) {
		if (rc == CURLE_HTTP_RETURNED_ERROR)
			set_failed("Download failed (HTTP error)");
		else if (rc == CURLE_WRITE_ERROR)
			set_failed("SD card is full or cannot be written");
		else
			set_failed("Download failed: check your connection");
		curl_easy_cleanup(c);
		return;
	}
	curl_easy_cleanup(c);

	remove(staging);
	if (rename(part, staging)) {
		set_failed("Cannot stage download");
		return;
	}

	mutexLock(&lock);
	st.state = GX_IMAGE_FETCH_VERIFYING;
	mutexUnlock(&lock);

	{
		char got[65];

		if (!hash_file(staging, got)) {
			remove(staging);
			set_failed(__atomic_load_n(&cancel_wanted, __ATOMIC_SEQ_CST) ? "Download cancelled" : "Could not verify download");
			return;
		}
		if (expected[0] && memcmp(got, expected, 64)) {
			remove(staging);
			set_failed("Download failed SHA-256 check");
			return;
		}
	}

	remove(final);
	if (rename(staging, final)) {
		remove(staging);
		set_failed("Cannot install image in " GX_DEFAULT_DIR);
		return;
	}
	remember_hash(final, expected);
	gx_paths_note_image_installed();

	mutexLock(&lock);
	st.state = GX_IMAGE_FETCH_DONE;
	mutexUnlock(&lock);
}

static void join_worker(void)
{
	if (!worker_on)
		return;
	threadWaitForExit(&worker);
	threadClose(&worker);
	worker_on = 0;
}

int gx_image_fetch_begin(void)
{
	char final[FS_MAX_PATH];

	lock_init_once();
	fetch_paths(NULL, NULL, NULL, NULL, final);
	if (!access(final, F_OK))
		return 0;
	mutexLock(&lock);
	if (st.state == GX_IMAGE_FETCH_RUNNING) {
		mutexUnlock(&lock);
		return 1;
	}
	memset(&st, 0, sizeof(st));
	st.state = GX_IMAGE_FETCH_RUNNING;
	mutexUnlock(&lock);

	join_worker();
	if (R_FAILED(threadCreate(&worker, worker_main, NULL, NULL, 0x80000, 0x2C, -2)) ||
	    R_FAILED(threadStart(&worker))) {
		set_failed("Cannot start download");
		return -1;
	}
	worker_on = 1;
	return 1;
}

int gx_image_fetch_wait_done(void)
{
	struct gx_image_fetch_status copy;
	char final[FS_MAX_PATH];

	fetch_paths(NULL, NULL, NULL, NULL, final);
	if (!access(final, F_OK))
		return 0;
	join_worker();
	gx_image_fetch_status(&copy);
	if (!access(final, F_OK))
		return 0;
	if (copy.state == GX_IMAGE_FETCH_FAILED && copy.error[0])
		return -1;
	return -1;
}

void gx_image_fetch_join(void)
{
	join_worker();
}

void gx_image_fetch_reset(void)
{
	lock_init_once();
	join_worker();
	mutexLock(&lock);
	memset(&st, 0, sizeof(st));
	mutexUnlock(&lock);
}

void gx_image_fetch_shutdown(void)
{
	struct gx_image_fetch_status copy;

	lock_init_once();
	gx_image_fetch_status(&copy);
	if (copy.state == GX_IMAGE_FETCH_RUNNING || copy.state == GX_IMAGE_FETCH_VERIFYING)
		gx_image_fetch_cancel();
	join_worker();
	mutexLock(&lock);
	memset(&st, 0, sizeof(st));
	mutexUnlock(&lock);
	gx_launcher_net_shutdown();
}