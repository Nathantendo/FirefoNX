/*
 * Product name and SD-card paths for the homebrew tile and launcher.
 * Switch 2 keeps upstream "Firefox Ounce"; Switch 1 builds use "FirefoNX".
 */
#ifndef GX_BRAND_H
#define GX_BRAND_H

#ifdef __SWITCH2__
#define GX_BRAND_NAME "Firefox Ounce"
#define GX_PKG_SLUG "firefox-ounce"
#else
#define GX_BRAND_NAME "FirefoNX"
#define GX_PKG_SLUG "firefox-nx"
#endif

#define GX_PROGRAM GX_PKG_SLUG ".nro"
#define GX_LOG GX_PKG_SLUG ".log"
#define GX_DEFAULT_DIR "sdmc:/switch/" GX_PKG_SLUG

/* Homebrew Menu author field (NACP) */
#define GX_AUTHOR "Nathantendo, shodowlo"

#endif