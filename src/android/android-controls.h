/**
 * \file android-controls.h
 * \brief Touch controls for Android interface
 *
 * This file defines the virtual control system for Android,
 * providing a touch-friendly interface that avoids full keyboard usage.
 *
 * Copyright (c) 2025 Angband Android Port
 *
 * This work is free software; you can redistribute it and/or modify it
 * under the terms of either:
 *
 * a) the GNU General Public License as published by the Free Software
 *    Foundation, version 2, or
 *
 * b) the "Angband licence":
 *    This software may be copied and distributed for educational, research,
 *    and not for profit purposes provided that this copyright and statement
 *    are included in all such copies.  Other copyrights may also apply.
 */

#ifndef ANDROID_CONTROLS_H
#define ANDROID_CONTROLS_H

#include <stdbool.h>
#include <stdint.h>

/* Control button types */
typedef enum {
	CTRL_DPAD_UP = 0,
	CTRL_DPAD_DOWN,
	CTRL_DPAD_LEFT,
	CTRL_DPAD_RIGHT,
	CTRL_DPAD_UPLEFT,
	CTRL_DPAD_UPRIGHT,
	CTRL_DPAD_DOWNLEFT,
	CTRL_DPAD_DOWNRIGHT,
	CTRL_DPAD_CENTER,

	/* Action buttons */
	CTRL_ACTION_A,      /* Primary action (Get/Use) */
	CTRL_ACTION_B,      /* Secondary action (Drop/Cancel) */
	CTRL_ACTION_X,      /* Look/Examine */
	CTRL_ACTION_Y,      /* Inventory */

	/* Special buttons */
	CTRL_REST,          /* Rest */
	CTRL_SEARCH,        /* Search */
	CTRL_MAP,           /* Map overview */
	CTRL_CHAR,          /* Character screen */
	CTRL_SPELL,         /* Cast spell/Use ability */
	CTRL_EQUIP,         /* Equipment */
	CTRL_MENU,          /* Game menu */

	/* Quick actions */
	CTRL_PICKUP,        /* Quick pickup */
	CTRL_RUN,           /* Run mode toggle */
	CTRL_FIRE,          /* Fire/Throw */
	CTRL_TARGET,        /* Target selection */

	CTRL_MAX
} android_ctrl_button;

/* Control layout regions */
typedef struct {
	int x, y;           /* Top-left corner */
	int width, height;  /* Dimensions */
	bool visible;       /* Visibility state */
	float alpha;        /* Transparency (0.0-1.0) */
} control_region;

/* Virtual button definition */
typedef struct {
	android_ctrl_button id;
	control_region region;
	char label[16];     /* Button label */
	uint32_t keycode;   /* Mapped keycode */
	uint8_t mods;       /* Modifier keys */
	bool pressed;       /* Current press state */
	bool enabled;       /* Whether button is enabled */
} virtual_button;

/* Touch gesture types */
typedef enum {
	GESTURE_NONE = 0,
	GESTURE_TAP,
	GESTURE_DOUBLE_TAP,
	GESTURE_LONG_PRESS,
	GESTURE_SWIPE_UP,
	GESTURE_SWIPE_DOWN,
	GESTURE_SWIPE_LEFT,
	GESTURE_SWIPE_RIGHT,
	GESTURE_PINCH_IN,
	GESTURE_PINCH_OUT
} gesture_type;

/* Touch event structure */
typedef struct {
	int x, y;           /* Touch coordinates */
	int dx, dy;         /* Delta from last position */
	gesture_type gesture;
	uint32_t timestamp; /* Event timestamp */
	bool active;        /* Touch is active */
} touch_event;

/* Control layout modes */
typedef enum {
	LAYOUT_NORMAL = 0,  /* Standard gameplay */
	LAYOUT_TARGETING,   /* Targeting mode */
	LAYOUT_INVENTORY,   /* Inventory/equipment screen */
	LAYOUT_TEXT,        /* Text input mode (minimal) */
	LAYOUT_MAX
} control_layout_mode;

/* Initialize the control system */
bool android_controls_init(int screen_width, int screen_height);

/* Cleanup the control system */
void android_controls_cleanup(void);

/* Set the current layout mode */
void android_controls_set_layout(control_layout_mode mode);

/* Get the current layout mode */
control_layout_mode android_controls_get_layout(void);

/* Process a touch event */
bool android_controls_process_touch(int x, int y, bool pressed);

/* Process a gesture */
void android_controls_process_gesture(gesture_type gesture, int x, int y);

/* Update control visibility based on context */
void android_controls_update_context(bool in_combat, bool has_target);

/* Get button at coordinates */
virtual_button *android_controls_get_button_at(int x, int y);

/* Enable/disable a specific button */
void android_controls_set_button_enabled(android_ctrl_button button, bool enabled);

/* Set button visibility */
void android_controls_set_button_visible(android_ctrl_button button, bool visible);

/* Render controls (called by drawing code) */
void android_controls_render(void);

/* Get the D-pad region */
control_region *android_controls_get_dpad_region(void);

/* Get action buttons region */
control_region *android_controls_get_actions_region(void);

/* Convert screen coordinates to game coordinates */
void android_screen_to_game_coords(int *x, int *y, int screen_x, int screen_y);

/* Convert game coordinates to screen coordinates */
void android_game_to_screen_coords(int *screen_x, int *screen_y, int x, int y);

/* Vibrate feedback (if enabled) */
void android_controls_vibrate(int duration_ms);

/* Context menu for extended actions */
typedef struct {
	char items[16][32]; /* Menu item labels */
	uint32_t keys[16];  /* Associated keycodes */
	int count;          /* Number of items */
	int selected;       /* Currently selected item */
	bool visible;       /* Menu visibility */
	int x, y;           /* Menu position */
} context_menu;

/* Show context menu at position */
void android_controls_show_menu(int x, int y);

/* Hide context menu */
void android_controls_hide_menu(void);

/* Get context menu */
context_menu *android_controls_get_menu(void);

/* Add item to context menu */
void android_controls_menu_add_item(const char *label, uint32_t keycode);

/* Clear context menu */
void android_controls_menu_clear(void);

#endif /* ANDROID_CONTROLS_H */
