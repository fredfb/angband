/**
 * \file main-android.c
 * \brief Android frontend for Angband
 *
 * This file implements the Android user interface for Angband,
 * providing a touch-friendly experience that minimizes keyboard usage.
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

#include "angband.h"
#include "buildid.h"
#include "init.h"
#include "main.h"
#include "savefile.h"
#include "ui-display.h"
#include "ui-game.h"
#include "ui-input.h"
#include "ui-prefs.h"
#include "ui-term.h"
#include "ui-init.h"
#include "game-event.h"

#include "android/android-controls.h"

#include <jni.h>
#include <android/log.h>
#include <pthread.h>
#include <unistd.h>

#define LOG_TAG "Angband"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, LOG_TAG, __VA_ARGS__)

/* Screen dimensions */
#define ANDROID_SCREEN_COLS 80
#define ANDROID_SCREEN_LINES 24

/* Maximum number of terminal windows */
#define MAX_TERM_DATA 1

/**
 * Extra data to associate with each "window"
 */
typedef struct term_data {
	term t;
	int cols;
	int rows;
} term_data;

/* Terminal data array */
static term_data data[MAX_TERM_DATA];

/* Screen buffer for rendering */
static struct {
	wchar_t chars[ANDROID_SCREEN_LINES][ANDROID_SCREEN_COLS];
	int attrs[ANDROID_SCREEN_LINES][ANDROID_SCREEN_COLS];
	bool dirty[ANDROID_SCREEN_LINES];
} screen_buffer;

/* Color data for Android (ARGB format) */
static uint32_t color_data[MAX_COLORS];

/* Event queue */
static struct {
	ui_event events[256];
	int head;
	int tail;
	pthread_mutex_t mutex;
} event_queue;

/* Global state */
static struct {
	bool initialized;
	bool paused;
	int screen_width;
	int screen_height;
	int char_width;
	int char_height;
	JavaVM *jvm;
	jobject activity;
} g_android;

/*
 * =========================================================================
 * JNI Interface Functions (Called from Java)
 * =========================================================================
 */

/**
 * Queue an event (thread-safe)
 */
static void queue_event(ui_event *event)
{
	pthread_mutex_lock(&event_queue.mutex);

	int next = (event_queue.head + 1) % 256;
	if (next != event_queue.tail) {
		event_queue.events[event_queue.head] = *event;
		event_queue.head = next;
	}

	pthread_mutex_unlock(&event_queue.mutex);
}

/**
 * Dequeue an event (thread-safe)
 */
static bool dequeue_event(ui_event *event)
{
	bool has_event = false;

	pthread_mutex_lock(&event_queue.mutex);

	if (event_queue.tail != event_queue.head) {
		*event = event_queue.events[event_queue.tail];
		event_queue.tail = (event_queue.tail + 1) % 256;
		has_event = true;
	}

	pthread_mutex_unlock(&event_queue.mutex);

	return has_event;
}

/**
 * Called from Java when touch event occurs
 */
JNIEXPORT void JNICALL
Java_org_angband_AngbandActivity_nativeTouchEvent(JNIEnv *env, jobject obj,
                                                   jint x, jint y, jboolean pressed)
{
	/* Process through control system */
	virtual_button *btn = android_controls_get_button_at(x, y);

	if (btn && pressed) {
		/* Button was pressed - queue keypress event */
		ui_event event;
		event.type = EVT_KBRD;
		event.key.code = btn->keycode;
		event.key.mods = btn->mods;
		queue_event(&event);

		LOGI("Button pressed: %s (key=%c)", btn->label, btn->keycode);
	} else if (!btn) {
		/* Direct map touch - convert to mouse event */
		int game_x = x / g_android.char_width;
		int game_y = y / g_android.char_height;

		/* Only process if within game area */
		if (game_x >= 0 && game_x < ANDROID_SCREEN_COLS &&
		    game_y >= 0 && game_y < ANDROID_SCREEN_LINES) {

			ui_event event;
			event.type = EVT_MOUSE;
			event.mouse.button = 1;
			event.mouse.x = game_x;
			event.mouse.y = game_y;
			event.mouse.mods = 0;
			queue_event(&event);
		}
	}

	android_controls_process_touch(x, y, pressed);
}

/**
 * Called from Java when key event occurs (for hardware keyboard support)
 */
JNIEXPORT void JNICALL
Java_org_angband_AngbandActivity_nativeKeyEvent(JNIEnv *env, jobject obj,
                                                 jint keycode, jint mods)
{
	ui_event event;
	event.type = EVT_KBRD;
	event.key.code = keycode;
	event.key.mods = mods;
	queue_event(&event);
}

/**
 * Called from Java to get screen buffer for rendering
 */
JNIEXPORT jintArray JNICALL
Java_org_angband_AngbandActivity_nativeGetScreenChars(JNIEnv *env, jobject obj,
                                                       jint row)
{
	if (row < 0 || row >= ANDROID_SCREEN_LINES) {
		return NULL;
	}

	jintArray result = (*env)->NewIntArray(env, ANDROID_SCREEN_COLS);
	if (result == NULL) {
		return NULL;
	}

	jint *data = (*env)->GetIntArrayElements(env, result, NULL);
	for (int i = 0; i < ANDROID_SCREEN_COLS; i++) {
		data[i] = screen_buffer.chars[row][i];
	}
	(*env)->ReleaseIntArrayElements(env, result, data, 0);

	return result;
}

/**
 * Called from Java to get screen attributes for rendering
 */
JNIEXPORT jintArray JNICALL
Java_org_angband_AngbandActivity_nativeGetScreenAttrs(JNIEnv *env, jobject obj,
                                                       jint row)
{
	if (row < 0 || row >= ANDROID_SCREEN_LINES) {
		return NULL;
	}

	jintArray result = (*env)->NewIntArray(env, ANDROID_SCREEN_COLS);
	if (result == NULL) {
		return NULL;
	}

	jint *data = (*env)->GetIntArrayElements(env, result, NULL);
	for (int i = 0; i < ANDROID_SCREEN_COLS; i++) {
		data[i] = screen_buffer.attrs[row][i];
	}
	(*env)->ReleaseIntArrayElements(env, result, data, 0);

	return result;
}

/**
 * Called from Java to check if row is dirty
 */
JNIEXPORT jboolean JNICALL
Java_org_angband_AngbandActivity_nativeIsRowDirty(JNIEnv *env, jobject obj,
                                                   jint row)
{
	if (row < 0 || row >= ANDROID_SCREEN_LINES) {
		return JNI_FALSE;
	}

	return screen_buffer.dirty[row] ? JNI_TRUE : JNI_FALSE;
}

/**
 * Called from Java to clear dirty flags
 */
JNIEXPORT void JNICALL
Java_org_angband_AngbandActivity_nativeClearDirty(JNIEnv *env, jobject obj)
{
	for (int i = 0; i < ANDROID_SCREEN_LINES; i++) {
		screen_buffer.dirty[i] = false;
	}
}

/**
 * Called from Java when app is paused
 */
JNIEXPORT void JNICALL
Java_org_angband_AngbandActivity_nativePause(JNIEnv *env, jobject obj)
{
	LOGI("Game paused");
	g_android.paused = true;
}

/**
 * Called from Java when app is resumed
 */
JNIEXPORT void JNICALL
Java_org_angband_AngbandActivity_nativeResume(JNIEnv *env, jobject obj)
{
	LOGI("Game resumed");
	g_android.paused = false;
}

/*
 * =========================================================================
 * Terminal Hook Functions
 * =========================================================================
 */

/**
 * Initialize a terminal
 */
static void Term_init_android(term *t)
{
	LOGI("Term_init_android");
}

/**
 * Cleanup a terminal
 */
static void Term_nuke_android(term *t)
{
	LOGI("Term_nuke_android");
}

/**
 * Process events
 */
static errr CheckEvents(bool wait)
{
	ui_event event;

	/* If waiting, block until we have an event */
	if (wait) {
		while (!dequeue_event(&event) && !g_android.paused) {
			usleep(10000); /* 10ms sleep */
		}
	} else {
		/* Non-blocking check */
		if (!dequeue_event(&event)) {
			return 1;
		}
	}

	/* Process the event */
	switch (event.type) {
		case EVT_KBRD:
			Term_keypress(event.key.code, event.key.mods);
			break;

		case EVT_MOUSE:
			Term_mousepress(event.mouse.x, event.mouse.y, event.mouse.button);
			break;

		default:
			break;
	}

	return 0;
}

/**
 * Initialize color table
 */
static void init_color_data(void)
{
	for (int i = 0; i < MAX_COLORS; i++) {
		uint8_t r = angband_color_table[i][1];
		uint8_t g = angband_color_table[i][2];
		uint8_t b = angband_color_table[i][3];

		/* ARGB format for Android */
		color_data[i] = 0xFF000000 | (r << 16) | (g << 8) | b;
	}
}

/**
 * Handle special terminal actions
 */
static errr Term_xtra_android(int n, int v)
{
	switch (n) {
		case TERM_XTRA_EVENT:
			return CheckEvents(v);

		case TERM_XTRA_FLUSH:
			while (!CheckEvents(false));
			return 0;

		case TERM_XTRA_CLEAR:
			/* Clear the screen buffer */
			for (int y = 0; y < ANDROID_SCREEN_LINES; y++) {
				for (int x = 0; x < ANDROID_SCREEN_COLS; x++) {
					screen_buffer.chars[y][x] = ' ';
					screen_buffer.attrs[y][x] = COLOUR_DARK;
				}
				screen_buffer.dirty[y] = true;
			}
			return 0;

		case TERM_XTRA_SHAPE:
			/* Cursor visibility - not applicable for touch interface */
			return 0;

		case TERM_XTRA_FRESH:
			/* Refresh - handled by Java rendering thread */
			return 0;

		case TERM_XTRA_NOISE:
			/* Beep sound */
			/* TODO: Call Java method to play sound */
			return 0;

		case TERM_XTRA_BORED:
			return CheckEvents(0);

		case TERM_XTRA_REACT:
			init_color_data();
			return 0;

		case TERM_XTRA_ALIVE:
			/* Handle suspend/resume */
			return 0;

		case TERM_XTRA_DELAY:
			if (v > 0) {
				usleep(v * 1000);
			}
			return 0;
	}

	return 1;
}

/**
 * Display cursor (not used in touch interface)
 */
static errr Term_curs_android(int x, int y)
{
	/* Cursor display handled by Java side */
	return 0;
}

/**
 * Erase characters
 */
static errr Term_wipe_android(int x, int y, int n)
{
	if (y < 0 || y >= ANDROID_SCREEN_LINES) return 1;
	if (x < 0 || x >= ANDROID_SCREEN_COLS) return 1;

	for (int i = 0; i < n && (x + i) < ANDROID_SCREEN_COLS; i++) {
		screen_buffer.chars[y][x + i] = ' ';
		screen_buffer.attrs[y][x + i] = COLOUR_DARK;
	}

	screen_buffer.dirty[y] = true;

	return 0;
}

/**
 * Draw text
 */
static errr Term_text_android(int x, int y, int n, int a, const wchar_t *s)
{
	if (y < 0 || y >= ANDROID_SCREEN_LINES) return 1;
	if (x < 0 || x >= ANDROID_SCREEN_COLS) return 1;

	int color = a % MAX_COLORS;

	for (int i = 0; i < n && (x + i) < ANDROID_SCREEN_COLS; i++) {
		screen_buffer.chars[y][x + i] = s[i];
		screen_buffer.attrs[y][x + i] = color;
	}

	screen_buffer.dirty[y] = true;

	return 0;
}

/*
 * =========================================================================
 * Initialization Functions
 * =========================================================================
 */

/**
 * Link terminal data
 */
static void term_data_link(int i)
{
	term_data *td = &data[i];
	term *t = &td->t;

	td->cols = ANDROID_SCREEN_COLS;
	td->rows = ANDROID_SCREEN_LINES;

	/* Initialize the term */
	term_init(t, td->cols, td->rows, 256);

	/* Use software cursor */
	t->soft_cursor = true;

	/* Never bored */
	t->never_bored = true;

	/* Set up hooks */
	t->init_hook = Term_init_android;
	t->nuke_hook = Term_nuke_android;
	t->xtra_hook = Term_xtra_android;
	t->curs_hook = Term_curs_android;
	t->wipe_hook = Term_wipe_android;
	t->text_hook = Term_text_android;

	/* Link back to term_data */
	t->data = (void *)td;

	/* Activate the terminal */
	Term_activate(t);

	/* Set global pointer */
	angband_term[i] = t;
}

/**
 * Initialize Android frontend
 */
static errr init_android(void)
{
	LOGI("Initializing Android frontend");

	/* Initialize color data */
	init_color_data();

	/* Initialize screen buffer */
	memset(&screen_buffer, 0, sizeof(screen_buffer));
	for (int y = 0; y < ANDROID_SCREEN_LINES; y++) {
		for (int x = 0; x < ANDROID_SCREEN_COLS; x++) {
			screen_buffer.chars[y][x] = ' ';
			screen_buffer.attrs[y][x] = COLOUR_DARK;
		}
	}

	/* Initialize event queue */
	pthread_mutex_init(&event_queue.mutex, NULL);
	event_queue.head = 0;
	event_queue.tail = 0;

	/* Create main terminal */
	term_data_link(0);

	return 0;
}

/**
 * Initialize file paths for Android
 */
static void init_android_files(const char *lib_path)
{
	/* Use the path provided by Java */
	init_file_paths(lib_path, lib_path, lib_path);

	/* Create necessary directories */
	create_needed_dirs();
}

/*
 * =========================================================================
 * Main Entry Point (Called from Java via JNI)
 * =========================================================================
 */

/**
 * Initialize the game (called from Java)
 */
JNIEXPORT jboolean JNICALL
Java_org_angband_AngbandActivity_nativeInit(JNIEnv *env, jobject obj,
                                             jint width, jint height,
                                             jstring libPath)
{
	LOGI("nativeInit called: %dx%d", width, height);

	if (g_android.initialized) {
		LOGI("Already initialized");
		return JNI_TRUE;
	}

	/* Store Java VM reference */
	(*env)->GetJavaVM(env, &g_android.jvm);

	/* Store activity reference */
	g_android.activity = (*env)->NewGlobalRef(env, obj);

	/* Store screen dimensions */
	g_android.screen_width = width;
	g_android.screen_height = height;

	/* Calculate character size */
	g_android.char_width = width / ANDROID_SCREEN_COLS;
	g_android.char_height = height / ANDROID_SCREEN_LINES;

	/* Get library path */
	const char *lib_path_str = (*env)->GetStringUTFChars(env, libPath, NULL);
	char path_buffer[1024];
	my_strcpy(path_buffer, lib_path_str, sizeof(path_buffer));
	(*env)->ReleaseStringUTFChars(env, libPath, lib_path_str);

	/* Initialize controls */
	if (!android_controls_init(width, height)) {
		LOGE("Failed to initialize controls");
		return JNI_FALSE;
	}

	/* Initialize terminal */
	if (init_android() != 0) {
		LOGE("Failed to initialize terminal");
		return JNI_FALSE;
	}

	/* Set system name */
	ANGBAND_SYS = "android";

	/* Set up file paths */
	init_android_files(path_buffer);

	/* Set command hook */
	cmd_get_hook = textui_get_cmd;

	/* Initialize game */
	init_display();
	init_angband();
	textui_init();

	g_android.initialized = true;
	g_android.paused = false;

	LOGI("Initialization complete");

	return JNI_TRUE;
}

/**
 * Main game loop iteration (called from Java rendering thread)
 */
JNIEXPORT void JNICALL
Java_org_angband_AngbandActivity_nativeStep(JNIEnv *env, jobject obj)
{
	if (!g_android.initialized || g_android.paused) {
		return;
	}

	/* Process any pending events */
	CheckEvents(false);
}

/**
 * Start the game (called from Java)
 */
JNIEXPORT void JNICALL
Java_org_angband_AngbandActivity_nativeStartGame(JNIEnv *env, jobject obj)
{
	LOGI("Starting game");

	/* Play the game */
	play_game(GAME_LOAD);

	LOGI("Game ended");
}

/**
 * Cleanup (called from Java)
 */
JNIEXPORT void JNICALL
Java_org_angband_AngbandActivity_nativeCleanup(JNIEnv *env, jobject obj)
{
	LOGI("Cleanup");

	if (!g_android.initialized) {
		return;
	}

	/* Cleanup UI */
	textui_cleanup();

	/* Cleanup game */
	cleanup_angband();

	/* Cleanup controls */
	android_controls_cleanup();

	/* Cleanup event queue */
	pthread_mutex_destroy(&event_queue.mutex);

	/* Release global refs */
	if (g_android.activity) {
		(*env)->DeleteGlobalRef(env, g_android.activity);
		g_android.activity = NULL;
	}

	g_android.initialized = false;
}

/**
 * Get color for attribute
 */
JNIEXPORT jint JNICALL
Java_org_angband_AngbandActivity_nativeGetColor(JNIEnv *env, jobject obj,
                                                 jint attr)
{
	if (attr < 0 || attr >= MAX_COLORS) {
		return color_data[COLOUR_WHITE];
	}

	return color_data[attr];
}
