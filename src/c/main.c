/*
 * Escale on a Pebble: the next departure, and its ticket's code on SELECT.
 *
 * The phone side (src/pkjs) reads Escale/watch.json from the user's Nextcloud and sends
 * the next departure in one AppMessage; the watch keeps the last one it got, so it shows
 * offline too. Only QR codes are drawn for now (src/c/vendor/qrcodegen, MIT).
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include <pebble.h>

#include "vendor/qrcodegen.h"

#define PERSIST_DEPARTURE 1
#define TEXT_LEN 96
#define CODE_LEN 401
#define QR_MAX_VERSION 10 /* 57 modules: 2 px each on a 144 px wide screen */

typedef struct {
    char title[TEXT_LEN];
    char when[8];
    char route[TEXT_LEN];
    char platform[24];
    char code[CODE_LEN];
    char code_format[12];
    char status[TEXT_LEN];
} Departure;

static Departure s_departure;
static Window *s_main_window, *s_code_window;
static TextLayer *s_title_layer, *s_when_layer, *s_route_layer, *s_platform_layer, *s_hint_layer;
static Layer *s_code_layer;
static TextLayer *s_code_said_layer;
static uint8_t s_qr[qrcodegen_BUFFER_LEN_FOR_VERSION(QR_MAX_VERSION)];
static bool s_qr_ok;

static void copy_tuple(DictionaryIterator *iter, uint32_t key, char *into, size_t size) {
    Tuple *t = dict_find(iter, key);
    if (t != NULL && t->type == TUPLE_CSTRING) {
        strncpy(into, t->value->cstring, size - 1);
        into[size - 1] = '\0';
    }
}

/* The QR code of the ticket, made once per departure. */
static void make_code(void) {
    s_qr_ok = false;
    if (s_departure.code[0] == '\0' || strcmp(s_departure.code_format, "qr") != 0) {
        return;
    }
    static uint8_t temp[qrcodegen_BUFFER_LEN_FOR_VERSION(QR_MAX_VERSION)];
    s_qr_ok = qrcodegen_encodeText(s_departure.code, temp, s_qr, qrcodegen_Ecc_LOW,
                                   qrcodegen_VERSION_MIN, QR_MAX_VERSION, qrcodegen_Mask_AUTO,
                                   true);
}

static void show_departure(void) {
    bool said = s_departure.status[0] != '\0';
    text_layer_set_text(s_title_layer, said ? "Escale" : s_departure.title);
    text_layer_set_text(s_when_layer, said ? "" : s_departure.when);
    text_layer_set_text(s_route_layer, said ? s_departure.status : s_departure.route);
    text_layer_set_text(s_platform_layer, said ? "" : s_departure.platform);
    text_layer_set_text(s_hint_layer, !said && s_departure.code[0] ? "SELECT: ticket" : "");
    make_code();
}

/* --- the code's window --- */

static void draw_code(Layer *layer, GContext *ctx) {
    GRect bounds = layer_get_bounds(layer);
    graphics_context_set_fill_color(ctx, GColorWhite);
    graphics_fill_rect(ctx, bounds, 0, GCornerNone);
    if (!s_qr_ok) {
        return;
    }
    int size = qrcodegen_getSize(s_qr);
    int quiet = 2; /* modules of white around it, as scanners need */
    int scale = (bounds.size.w < bounds.size.h ? bounds.size.w : bounds.size.h) / (size + 2 * quiet);
    if (scale < 1) {
        scale = 1;
    }
    int origin_x = (bounds.size.w - size * scale) / 2;
    int origin_y = (bounds.size.h - size * scale) / 2;
    graphics_context_set_fill_color(ctx, GColorBlack);
    for (int y = 0; y < size; y++) {
        for (int x = 0; x < size; x++) {
            if (qrcodegen_getModule(s_qr, x, y)) {
                graphics_fill_rect(ctx, GRect(origin_x + x * scale, origin_y + y * scale, scale, scale),
                                   0, GCornerNone);
            }
        }
    }
}

static void code_window_load(Window *window) {
    Layer *root = window_get_root_layer(window);
    GRect bounds = layer_get_bounds(root);
    window_set_background_color(window, GColorWhite);
    s_code_layer = layer_create(bounds);
    layer_set_update_proc(s_code_layer, draw_code);
    layer_add_child(root, s_code_layer);
    s_code_said_layer = text_layer_create(GRect(8, bounds.size.h / 2 - 30, bounds.size.w - 16, 60));
    text_layer_set_text_alignment(s_code_said_layer, GTextAlignmentCenter);
    text_layer_set_font(s_code_said_layer, fonts_get_system_font(FONT_KEY_GOTHIC_18));
    text_layer_set_text(s_code_said_layer,
                        s_qr_ok ? ""
                        : s_departure.code[0] == '\0' ? "No code for this ticket"
                        : strcmp(s_departure.code_format, "qr") != 0 ? "Only QR codes for now: show it in Escale"
                        : "Code too long for the watch");
    layer_add_child(root, text_layer_get_layer(s_code_said_layer));
}

static void code_window_unload(Window *window) {
    text_layer_destroy(s_code_said_layer);
    layer_destroy(s_code_layer);
}

/* --- the departure's window --- */

static void select_click(ClickRecognizerRef recognizer, void *context) {
    if (s_departure.status[0] == '\0' && s_departure.code[0] != '\0') {
        window_stack_push(s_code_window, true);
    }
}

static void up_click(ClickRecognizerRef recognizer, void *context) {
    DictionaryIterator *out;
    if (app_message_outbox_begin(&out) == APP_MSG_OK) { /* ask the phone again */
        dict_write_cstring(out, MESSAGE_KEY_STATUS, "refresh");
        app_message_outbox_send();
    }
}

static void click_config(void *context) {
    window_single_click_subscribe(BUTTON_ID_SELECT, select_click);
    window_single_click_subscribe(BUTTON_ID_UP, up_click);
}

static TextLayer *text_at(Layer *root, GRect frame, const char *font, GTextAlignment align) {
    TextLayer *layer = text_layer_create(frame);
    text_layer_set_background_color(layer, GColorClear);
    text_layer_set_text_color(layer, GColorBlack);
    text_layer_set_font(layer, fonts_get_system_font(font));
    text_layer_set_text_alignment(layer, align);
    text_layer_set_overflow_mode(layer, GTextOverflowModeWordWrap);
    layer_add_child(root, text_layer_get_layer(layer));
    return layer;
}

static void main_window_load(Window *window) {
    Layer *root = window_get_root_layer(window);
    GRect b = layer_get_bounds(root);
    int inset = PBL_IF_ROUND_ELSE(18, 6);
    int w = b.size.w - 2 * inset;
    int top = PBL_IF_ROUND_ELSE(24, 4);
    s_title_layer = text_at(root, GRect(inset, top, w, 28), FONT_KEY_GOTHIC_24_BOLD, PBL_IF_ROUND_ELSE(GTextAlignmentCenter, GTextAlignmentLeft));
    s_when_layer = text_at(root, GRect(inset, top + 26, w, 44), FONT_KEY_BITHAM_42_BOLD, PBL_IF_ROUND_ELSE(GTextAlignmentCenter, GTextAlignmentLeft));
    s_route_layer = text_at(root, GRect(inset, top + 74, w, 46), FONT_KEY_GOTHIC_18, PBL_IF_ROUND_ELSE(GTextAlignmentCenter, GTextAlignmentLeft));
    s_platform_layer = text_at(root, GRect(inset, top + 118, w, 26), FONT_KEY_GOTHIC_24_BOLD, PBL_IF_ROUND_ELSE(GTextAlignmentCenter, GTextAlignmentLeft));
    s_hint_layer = text_at(root, GRect(inset, b.size.h - PBL_IF_ROUND_ELSE(40, 22), w, 20), FONT_KEY_GOTHIC_14, PBL_IF_ROUND_ELSE(GTextAlignmentCenter, GTextAlignmentRight));
    show_departure();
}

static void main_window_unload(Window *window) {
    text_layer_destroy(s_title_layer);
    text_layer_destroy(s_when_layer);
    text_layer_destroy(s_route_layer);
    text_layer_destroy(s_platform_layer);
    text_layer_destroy(s_hint_layer);
}

/* --- messages from the phone --- */

static void inbox_received(DictionaryIterator *iter, void *context) {
    Tuple *status = dict_find(iter, MESSAGE_KEY_STATUS);
    memset(&s_departure, 0, sizeof(s_departure));
    copy_tuple(iter, MESSAGE_KEY_TITLE, s_departure.title, sizeof(s_departure.title));
    copy_tuple(iter, MESSAGE_KEY_WHEN, s_departure.when, sizeof(s_departure.when));
    copy_tuple(iter, MESSAGE_KEY_ROUTE, s_departure.route, sizeof(s_departure.route));
    copy_tuple(iter, MESSAGE_KEY_PLATFORM, s_departure.platform, sizeof(s_departure.platform));
    copy_tuple(iter, MESSAGE_KEY_CODE, s_departure.code, sizeof(s_departure.code));
    copy_tuple(iter, MESSAGE_KEY_CODE_FORMAT, s_departure.code_format, sizeof(s_departure.code_format));
    if (status != NULL) {
        copy_tuple(iter, MESSAGE_KEY_STATUS, s_departure.status, sizeof(s_departure.status));
    }
    if (s_departure.status[0] == '\0') { /* kept for offline: not a status line */
        persist_write_data(PERSIST_DEPARTURE, &s_departure, sizeof(s_departure));
    }
    show_departure();
}

static void init(void) {
    if (persist_exists(PERSIST_DEPARTURE)) {
        persist_read_data(PERSIST_DEPARTURE, &s_departure, sizeof(s_departure));
    } else {
        strncpy(s_departure.status, "Waiting for the phone…", sizeof(s_departure.status) - 1);
    }
    s_main_window = window_create();
    window_set_click_config_provider(s_main_window, click_config);
    window_set_window_handlers(s_main_window, (WindowHandlers){
        .load = main_window_load, .unload = main_window_unload,
    });
    s_code_window = window_create();
    window_set_window_handlers(s_code_window, (WindowHandlers){
        .load = code_window_load, .unload = code_window_unload,
    });
    app_message_register_inbox_received(inbox_received);
    app_message_open(1024, 64);
    window_stack_push(s_main_window, true);
}

static void deinit(void) {
    window_destroy(s_code_window);
    window_destroy(s_main_window);
}

int main(void) {
    init();
    app_event_loop();
    deinit();
}
