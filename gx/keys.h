/*
 * keys - the keyboard and mouse mode's bindings, shared by the launcher
 * (gx/launcher/main.c, where they are changed) and the browser (host_nx.c,
 * which acts on them, and overlay.c, which shows them).
 *
 * What a pad input gives is a key by its Linux number; the mouse's buttons
 * are 0x110 and up as in Linux, and the wheel has two numbers of ours.
 */
#ifndef GX_KEYS_H
#define GX_KEYS_H

#define GX_WHEEL_UP 0x150
#define GX_WHEEL_DOWN 0x151
/* Actions (not Linux key codes): chords and page scroll in keyboard & mouse mode. */
#define GX_CTRL_C 0x160
#define GX_CTRL_R 0x161
#define GX_NAV_BACK 0x162
#define GX_KEY_PAGE_UP 0x163
#define GX_KEY_PAGE_DOWN 0x164
#define GX_KEY_PAGE_LEFT 0x165
#define GX_KEY_PAGE_RIGHT 0x166

struct gx_key {
	int code;
	const char *name;
};

static const struct gx_key gx_keys[] = {
	{ 0, "None" },
	{ 0x110, "Left click" }, { 0x111, "Right click" }, { 0x112, "Middle click" },
	{ GX_WHEEL_UP, "Wheel up" }, { GX_WHEEL_DOWN, "Wheel down" },
	{ GX_CTRL_C, "Ctrl+C" }, { GX_CTRL_R, "Ctrl+R" }, { GX_NAV_BACK, "Back" },
	{ GX_KEY_PAGE_UP, "Page up" }, { GX_KEY_PAGE_DOWN, "Page down" },
	{ GX_KEY_PAGE_LEFT, "Page left" }, { GX_KEY_PAGE_RIGHT, "Page right" },
	{ 57, "Space" }, { 28, "Enter" }, { 1, "Escape" }, { 15, "Tab" }, { 14, "Backspace" },
	{ 42, "Shift" }, { 29, "Ctrl" }, { 56, "Alt" },
	{ 103, "Up" }, { 108, "Down" }, { 105, "Left" }, { 106, "Right" },
	{ 30, "A" }, { 48, "B" }, { 46, "C" }, { 32, "D" }, { 18, "E" }, { 33, "F" }, { 34, "G" },
	{ 35, "H" }, { 23, "I" }, { 36, "J" }, { 37, "K" }, { 38, "L" }, { 50, "M" }, { 49, "N" },
	{ 24, "O" }, { 25, "P" }, { 16, "Q" }, { 19, "R" }, { 31, "S" }, { 20, "T" }, { 22, "U" },
	{ 47, "V" }, { 17, "W" }, { 45, "X" }, { 21, "Y" }, { 44, "Z" },
	{ 2, "1" }, { 3, "2" }, { 4, "3" }, { 5, "4" }, { 6, "5" }, { 7, "6" }, { 8, "7" },
	{ 9, "8" }, { 10, "9" }, { 11, "0" },
	{ 59, "F1" }, { 60, "F2" }, { 61, "F3" }, { 62, "F4" }, { 63, "F5" }, { 64, "F6" },
	{ 65, "F7" }, { 66, "F8" }, { 67, "F9" }, { 68, "F10" }, { 87, "F11" }, { 88, "F12" },
	{ 12, "-" }, { 13, "=" }, { 26, "[" }, { 27, "]" }, { 39, ";" }, { 40, "'" },
	{ 41, "`" }, { 43, "\\" }, { 51, "," }, { 52, "." }, { 53, "/" },
};
#define GX_KEY_COUNT ((int)(sizeof(gx_keys) / sizeof(gx_keys[0])))

static inline const char *gx_key_name(int code)
{
	for (int i = 0; i < GX_KEY_COUNT; i++)
		if (gx_keys[i].code == code)
			return gx_keys[i].name;
	return "?";
}

/* The pad's inputs that can be bound, in the order of the launcher's list
 * and of gx's -K option; + is the overlay's and the right stick the mouse's. */
enum {
	GX_IN_LS_UP, GX_IN_LS_DOWN, GX_IN_LS_LEFT, GX_IN_LS_RIGHT,
	GX_IN_A, GX_IN_B, GX_IN_X, GX_IN_Y,
	GX_IN_L, GX_IN_R, GX_IN_ZL, GX_IN_ZR,
	GX_IN_UP, GX_IN_DOWN, GX_IN_LEFT, GX_IN_RIGHT,
	GX_IN_MINUS, GX_IN_L3, GX_IN_R3,
	GX_INPUTS
};

static const struct {
	const char *name;      /* as the launcher and the overlay show it */
	const char *setting;   /* its name in settings.ini */
	int default_key;
} gx_inputs[GX_INPUTS] = {
	{ "L stick up", "ls_up", 0 },
	{ "L stick down", "ls_down", 0 },
	{ "L stick left", "ls_left", 0 },
	{ "L stick right", "ls_right", 0 },
	{ "A", "a", 0x110 },                 /* left click */
	{ "B", "b", GX_NAV_BACK },
	{ "X", "x", GX_CTRL_R },
	{ "Y", "y", GX_CTRL_C },
	{ "L", "l", GX_WHEEL_UP },
	{ "R", "r", GX_WHEEL_DOWN },
	{ "ZL", "zl", 0x110 },               /* left click */
	{ "ZR", "zr", 0x111 },               /* right click */
	{ "D-pad up", "up", GX_KEY_PAGE_UP },
	{ "D-pad down", "down", GX_KEY_PAGE_DOWN },
	{ "D-pad left", "left", GX_KEY_PAGE_LEFT },
	{ "D-pad right", "right", GX_KEY_PAGE_RIGHT },
	{ "-", "minus", 1 },                 /* Escape */
	{ "L3", "l3", 0 },
	{ "R3", "r3", 0 },
};

#endif
