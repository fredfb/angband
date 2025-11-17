/**
 * \file android-controls.c
 * \brief Touch controls implementation for Android interface
 */

#include "angband.h"
#include "android-controls.h"
#include <string.h>
#include <stdlib.h>

/* Global control state */
static struct {
	virtual_button buttons[CTRL_MAX];
	control_layout_mode current_layout;
	context_menu menu;
	control_region dpad_region;
	control_region actions_region;
	int screen_width;
	int screen_height;
	bool initialized;
	touch_event last_touch;
} g_controls;

/* Key mappings for controls */
static const struct {
	android_ctrl_button button;
	uint32_t keycode;
	uint8_t mods;
	const char *label;
} control_mappings[] = {
	/* D-Pad */
	{ CTRL_DPAD_UP,        '8', 0, "↑" },
	{ CTRL_DPAD_DOWN,      '2', 0, "↓" },
	{ CTRL_DPAD_LEFT,      '4', 0, "←" },
	{ CTRL_DPAD_RIGHT,     '6', 0, "→" },
	{ CTRL_DPAD_UPLEFT,    '7', 0, "↖" },
	{ CTRL_DPAD_UPRIGHT,   '9', 0, "↗" },
	{ CTRL_DPAD_DOWNLEFT,  '1', 0, "↙" },
	{ CTRL_DPAD_DOWNRIGHT, '3', 0, "↘" },
	{ CTRL_DPAD_CENTER,    '5', 0, "·" },

	/* Action buttons */
	{ CTRL_ACTION_A,    'g', 0, "Get" },
	{ CTRL_ACTION_B,    'd', 0, "Drop" },
	{ CTRL_ACTION_X,    'l', 0, "Look" },
	{ CTRL_ACTION_Y,    'i', 0, "Inv" },

	/* Special buttons */
	{ CTRL_REST,     'R', 0, "Rest" },
	{ CTRL_SEARCH,   's', 0, "Search" },
	{ CTRL_MAP,      'M', 0, "Map" },
	{ CTRL_CHAR,     'C', 0, "Char" },
	{ CTRL_SPELL,    'm', 0, "Magic" },
	{ CTRL_EQUIP,    'e', 0, "Equip" },
	{ CTRL_MENU,    KC_ENTER, 0, "Menu" },

	/* Quick actions */
	{ CTRL_PICKUP,   ',', 0, "," },
	{ CTRL_RUN,      '.', 0, "Run" },
	{ CTRL_FIRE,     'f', 0, "Fire" },
	{ CTRL_TARGET,   '*', 0, "Target" },
};

/* Initialize button at position */
static void init_button(virtual_button *btn, android_ctrl_button id,
                       int x, int y, int w, int h)
{
	btn->id = id;
	btn->region.x = x;
	btn->region.y = y;
	btn->region.width = w;
	btn->region.height = h;
	btn->region.visible = true;
	btn->region.alpha = 0.7f;
	btn->pressed = false;
	btn->enabled = true;

	/* Find and set key mapping */
	for (size_t i = 0; i < N_ELEMENTS(control_mappings); i++) {
		if (control_mappings[i].button == id) {
			btn->keycode = control_mappings[i].keycode;
			btn->mods = control_mappings[i].mods;
			my_strcpy(btn->label, control_mappings[i].label,
			         sizeof(btn->label));
			break;
		}
	}
}

/* Layout buttons for normal gameplay */
static void layout_normal_mode(int screen_w, int screen_h)
{
	/* D-Pad on left side, bottom third */
	int dpad_size = screen_h / 4;
	int dpad_x = 20;
	int dpad_y = screen_h - dpad_size - 20;
	int btn_size = dpad_size / 3;

	g_controls.dpad_region.x = dpad_x;
	g_controls.dpad_region.y = dpad_y;
	g_controls.dpad_region.width = dpad_size;
	g_controls.dpad_region.height = dpad_size;
	g_controls.dpad_region.visible = true;

	/* D-Pad buttons in 3x3 grid */
	init_button(&g_controls.buttons[CTRL_DPAD_UPLEFT],
	           CTRL_DPAD_UPLEFT,
	           dpad_x, dpad_y, btn_size, btn_size);

	init_button(&g_controls.buttons[CTRL_DPAD_UP],
	           CTRL_DPAD_UP,
	           dpad_x + btn_size, dpad_y, btn_size, btn_size);

	init_button(&g_controls.buttons[CTRL_DPAD_UPRIGHT],
	           CTRL_DPAD_UPRIGHT,
	           dpad_x + btn_size * 2, dpad_y, btn_size, btn_size);

	init_button(&g_controls.buttons[CTRL_DPAD_LEFT],
	           CTRL_DPAD_LEFT,
	           dpad_x, dpad_y + btn_size, btn_size, btn_size);

	init_button(&g_controls.buttons[CTRL_DPAD_CENTER],
	           CTRL_DPAD_CENTER,
	           dpad_x + btn_size, dpad_y + btn_size, btn_size, btn_size);

	init_button(&g_controls.buttons[CTRL_DPAD_RIGHT],
	           CTRL_DPAD_RIGHT,
	           dpad_x + btn_size * 2, dpad_y + btn_size, btn_size, btn_size);

	init_button(&g_controls.buttons[CTRL_DPAD_DOWNLEFT],
	           CTRL_DPAD_DOWNLEFT,
	           dpad_x, dpad_y + btn_size * 2, btn_size, btn_size);

	init_button(&g_controls.buttons[CTRL_DPAD_DOWN],
	           CTRL_DPAD_DOWN,
	           dpad_x + btn_size, dpad_y + btn_size * 2, btn_size, btn_size);

	init_button(&g_controls.buttons[CTRL_DPAD_DOWNRIGHT],
	           CTRL_DPAD_DOWNRIGHT,
	           dpad_x + btn_size * 2, dpad_y + btn_size * 2, btn_size, btn_size);

	/* Action buttons on right side */
	int action_size = screen_h / 6;
	int action_x = screen_w - action_size - 20;
	int action_y = screen_h - action_size * 2 - 40;

	g_controls.actions_region.x = action_x;
	g_controls.actions_region.y = action_y;
	g_controls.actions_region.width = action_size * 2;
	g_controls.actions_region.height = action_size * 2;
	g_controls.actions_region.visible = true;

	/* Action buttons in diamond layout */
	init_button(&g_controls.buttons[CTRL_ACTION_Y],
	           CTRL_ACTION_Y,
	           action_x + action_size / 2, action_y,
	           action_size, action_size);

	init_button(&g_controls.buttons[CTRL_ACTION_X],
	           CTRL_ACTION_X,
	           action_x, action_y + action_size / 2,
	           action_size, action_size);

	init_button(&g_controls.buttons[CTRL_ACTION_B],
	           CTRL_ACTION_B,
	           action_x + action_size, action_y + action_size / 2,
	           action_size, action_size);

	init_button(&g_controls.buttons[CTRL_ACTION_A],
	           CTRL_ACTION_A,
	           action_x + action_size / 2, action_y + action_size,
	           action_size, action_size);

	/* Top bar buttons */
	int top_btn_w = screen_w / 8;
	int top_btn_h = 60;
	int top_y = 10;

	init_button(&g_controls.buttons[CTRL_MAP],
	           CTRL_MAP,
	           10, top_y, top_btn_w, top_btn_h);

	init_button(&g_controls.buttons[CTRL_CHAR],
	           CTRL_CHAR,
	           20 + top_btn_w, top_y, top_btn_w, top_btn_h);

	init_button(&g_controls.buttons[CTRL_SPELL],
	           CTRL_SPELL,
	           30 + top_btn_w * 2, top_y, top_btn_w, top_btn_h);

	init_button(&g_controls.buttons[CTRL_REST],
	           CTRL_REST,
	           40 + top_btn_w * 3, top_y, top_btn_w, top_btn_h);

	init_button(&g_controls.buttons[CTRL_SEARCH],
	           CTRL_SEARCH,
	           screen_w - top_btn_w * 2 - 20, top_y, top_btn_w, top_btn_h);

	init_button(&g_controls.buttons[CTRL_MENU],
	           CTRL_MENU,
	           screen_w - top_btn_w - 10, top_y, top_btn_w, top_btn_h);
}

bool android_controls_init(int screen_width, int screen_height)
{
	if (g_controls.initialized) {
		return true;
	}

	memset(&g_controls, 0, sizeof(g_controls));

	g_controls.screen_width = screen_width;
	g_controls.screen_height = screen_height;
	g_controls.current_layout = LAYOUT_NORMAL;

	/* Initialize all buttons */
	layout_normal_mode(screen_width, screen_height);

	/* Initialize menu */
	g_controls.menu.visible = false;
	g_controls.menu.count = 0;
	g_controls.menu.selected = -1;

	g_controls.initialized = true;

	return true;
}

void android_controls_cleanup(void)
{
	g_controls.initialized = false;
	memset(&g_controls, 0, sizeof(g_controls));
}

void android_controls_set_layout(control_layout_mode mode)
{
	if (mode >= LAYOUT_MAX) return;

	g_controls.current_layout = mode;

	/* Adjust button visibility based on layout */
	switch (mode) {
		case LAYOUT_TARGETING:
			/* Show minimal controls during targeting */
			for (int i = 0; i < CTRL_MAX; i++) {
				g_controls.buttons[i].region.visible = false;
			}
			/* Only show directional controls */
			for (int i = CTRL_DPAD_UP; i <= CTRL_DPAD_CENTER; i++) {
				g_controls.buttons[i].region.visible = true;
			}
			g_controls.buttons[CTRL_TARGET].region.visible = true;
			break;

		case LAYOUT_TEXT:
			/* Hide most controls, show only essential */
			for (int i = 0; i < CTRL_MAX; i++) {
				g_controls.buttons[i].region.visible = false;
			}
			g_controls.buttons[CTRL_MENU].region.visible = true;
			break;

		default:
			/* Restore all buttons */
			for (int i = 0; i < CTRL_MAX; i++) {
				g_controls.buttons[i].region.visible = true;
			}
			break;
	}
}

control_layout_mode android_controls_get_layout(void)
{
	return g_controls.current_layout;
}

/* Check if point is inside region */
static bool point_in_region(int x, int y, const control_region *region)
{
	return (x >= region->x && x < region->x + region->width &&
	        y >= region->y && y < region->y + region->height);
}

virtual_button *android_controls_get_button_at(int x, int y)
{
	for (int i = 0; i < CTRL_MAX; i++) {
		virtual_button *btn = &g_controls.buttons[i];
		if (btn->region.visible && btn->enabled &&
		    point_in_region(x, y, &btn->region)) {
			return btn;
		}
	}
	return NULL;
}

bool android_controls_process_touch(int x, int y, bool pressed)
{
	/* Check if touch is on context menu */
	if (g_controls.menu.visible && pressed) {
		if (point_in_region(x, y, (control_region*)&g_controls.menu)) {
			/* Handle menu selection */
			int item_height = 50;
			int item_idx = (y - g_controls.menu.y) / item_height;
			if (item_idx >= 0 && item_idx < g_controls.menu.count) {
				g_controls.menu.selected = item_idx;
				return true;
			}
		} else {
			/* Touch outside menu - close it */
			android_controls_hide_menu();
			return true;
		}
	}

	/* Find button at touch position */
	virtual_button *btn = android_controls_get_button_at(x, y);

	if (btn) {
		btn->pressed = pressed;
		return true;
	}

	/* Update touch state */
	g_controls.last_touch.x = x;
	g_controls.last_touch.y = y;
	g_controls.last_touch.active = pressed;

	return false;
}

void android_controls_process_gesture(gesture_type gesture, int x, int y)
{
	switch (gesture) {
		case GESTURE_DOUBLE_TAP:
			/* Double tap could be for examining */
			break;

		case GESTURE_LONG_PRESS:
			/* Long press shows context menu */
			android_controls_show_menu(x, y);
			break;

		case GESTURE_SWIPE_UP:
		case GESTURE_SWIPE_DOWN:
		case GESTURE_SWIPE_LEFT:
		case GESTURE_SWIPE_RIGHT:
			/* Swipes could scroll map or menus */
			break;

		default:
			break;
	}
}

void android_controls_update_context(bool in_combat, bool has_target)
{
	/* Adjust button prominence based on context */
	if (in_combat) {
		g_controls.buttons[CTRL_FIRE].region.alpha = 1.0f;
		g_controls.buttons[CTRL_REST].region.alpha = 0.3f;
	} else {
		g_controls.buttons[CTRL_FIRE].region.alpha = 0.7f;
		g_controls.buttons[CTRL_REST].region.alpha = 0.7f;
	}

	g_controls.buttons[CTRL_TARGET].enabled = has_target;
}

void android_controls_set_button_enabled(android_ctrl_button button, bool enabled)
{
	if (button < CTRL_MAX) {
		g_controls.buttons[button].enabled = enabled;
	}
}

void android_controls_set_button_visible(android_ctrl_button button, bool visible)
{
	if (button < CTRL_MAX) {
		g_controls.buttons[button].region.visible = visible;
	}
}

control_region *android_controls_get_dpad_region(void)
{
	return &g_controls.dpad_region;
}

control_region *android_controls_get_actions_region(void)
{
	return &g_controls.actions_region;
}

void android_screen_to_game_coords(int *x, int *y, int screen_x, int screen_y)
{
	/* This will depend on the actual rendering setup */
	/* For now, simple placeholder */
	*x = screen_x;
	*y = screen_y;
}

void android_game_to_screen_coords(int *screen_x, int *screen_y, int x, int y)
{
	/* This will depend on the actual rendering setup */
	/* For now, simple placeholder */
	*screen_x = x;
	*screen_y = y;
}

void android_controls_vibrate(int duration_ms)
{
	/* To be implemented via JNI callback */
	(void)duration_ms;
}

void android_controls_show_menu(int x, int y)
{
	g_controls.menu.visible = true;
	g_controls.menu.x = x;
	g_controls.menu.y = y;
	g_controls.menu.selected = -1;
}

void android_controls_hide_menu(void)
{
	g_controls.menu.visible = false;
	g_controls.menu.count = 0;
	g_controls.menu.selected = -1;
}

context_menu *android_controls_get_menu(void)
{
	return &g_controls.menu;
}

void android_controls_menu_add_item(const char *label, uint32_t keycode)
{
	if (g_controls.menu.count >= 16) return;

	int idx = g_controls.menu.count++;
	my_strcpy(g_controls.menu.items[idx], label, 32);
	g_controls.menu.keys[idx] = keycode;
}

void android_controls_menu_clear(void)
{
	g_controls.menu.count = 0;
	g_controls.menu.selected = -1;
}

void android_controls_render(void)
{
	/* Rendering will be done by the Android-specific drawing code */
	/* This function is called to update control state before rendering */
}
