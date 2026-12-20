// Autobot watchface for Pebble Time 2 (emery, 200x228 color)
// Emblem image + time, date, battery, Bluetooth status,
// and Tempest weather (via phone) in the top-left corner.
#include <pebble.h>

#define EMBLEM_TOP 10

static Window *s_window;
static Layer *s_canvas;
static char s_time[8];
static char s_date[16];
static int s_battery = 100;
static bool s_connected = true;

// ---- Tempest weather (strings already formatted by the phone) ----
#define WEATHER_REFRESH_MIN 10
static char s_temp[8] = "--";
static char s_humidity[8] = "";
static char s_wind[12] = "";

// ---- Emblem: bitmap from resources/images/emblem.png (red on transparent) ----
static GBitmap *s_emblem;

static void draw_emblem(GContext *ctx, GRect bounds) {
  // Recolour the red palette entry: grey when the phone disconnects
  GColor *palette = gbitmap_get_palette(s_emblem);
  for (int i = 0; i < 2; i++) {
    if (palette[i].a != 0) palette[i] = s_connected ? GColorRed : GColorDarkGray;
  }
  GSize sz = gbitmap_get_bounds(s_emblem).size;
  GRect dest = GRect((bounds.size.w - sz.w) / 2, EMBLEM_TOP, sz.w, sz.h);
  graphics_context_set_compositing_mode(ctx, GCompOpSet);
  graphics_draw_bitmap_in_rect(ctx, s_emblem, dest);
}

static void canvas_update(Layer *layer, GContext *ctx) {
  GRect b = layer_get_bounds(layer);
  graphics_context_set_fill_color(ctx, GColorBlack);
  graphics_fill_rect(ctx, b, 0, GCornerNone);

  draw_emblem(ctx, b);

  // Weather, top-left corner
  graphics_context_set_text_color(ctx, GColorWhite);
  graphics_draw_text(ctx, s_temp, fonts_get_system_font(FONT_KEY_GOTHIC_24_BOLD),
                     GRect(4, 0, 50, 28), GTextOverflowModeFill, GTextAlignmentLeft, NULL);
  graphics_context_set_text_color(ctx, GColorCyan);
  graphics_draw_text(ctx, s_humidity, fonts_get_system_font(FONT_KEY_GOTHIC_18),
                     GRect(4, 26, 50, 22), GTextOverflowModeFill, GTextAlignmentLeft, NULL);
  graphics_context_set_text_color(ctx, GColorLightGray);
  graphics_draw_text(ctx, s_wind, fonts_get_system_font(FONT_KEY_GOTHIC_18),
                     GRect(4, 46, 50, 22), GTextOverflowModeFill, GTextAlignmentLeft, NULL);

  // Red divider
  graphics_context_set_fill_color(ctx, GColorRed);
  graphics_fill_rect(ctx, GRect(20, 116, b.size.w - 40, 2), 0, GCornerNone);

  // Time
  graphics_context_set_text_color(ctx, GColorWhite);
  graphics_draw_text(ctx, s_time, fonts_get_system_font(FONT_KEY_LECO_42_NUMBERS),
                     GRect(0, 122, b.size.w, 50), GTextOverflowModeFill, GTextAlignmentCenter, NULL);

  // Date
  graphics_context_set_text_color(ctx, GColorLightGray);
  graphics_draw_text(ctx, s_date, fonts_get_system_font(FONT_KEY_GOTHIC_24_BOLD),
                     GRect(0, 172, b.size.w, 30), GTextOverflowModeFill, GTextAlignmentCenter, NULL);

  // Battery bar ("energon" level)
  GRect bar = GRect(40, 210, b.size.w - 80, 8);
  graphics_context_set_stroke_color(ctx, GColorDarkGray);
  graphics_context_set_stroke_width(ctx, 1);
  graphics_draw_round_rect(ctx, bar, 3);
  int fill_w = (bar.size.w - 4) * s_battery / 100;
  GColor level = s_battery > 20 ? GColorCyan : GColorOrange;
  graphics_context_set_fill_color(ctx, level);
  graphics_fill_rect(ctx, GRect(bar.origin.x + 2, bar.origin.y + 2, fill_w, bar.size.h - 4), 1, GCornersAll);
}

static void update_time(void) {
  time_t now = time(NULL);
  struct tm *t = localtime(&now);
  strftime(s_time, sizeof(s_time), clock_is_24h_style() ? "%H:%M" : "%I:%M", t);
  if (!clock_is_24h_style() && s_time[0] == '0') memmove(s_time, s_time + 1, sizeof(s_time) - 1);
  strftime(s_date, sizeof(s_date), "%a %b %d", t);
  layer_mark_dirty(s_canvas);
}

static void request_weather(void) {
  DictionaryIterator *out;
  if (app_message_outbox_begin(&out) != APP_MSG_OK) return;
  dict_write_uint8(out, MESSAGE_KEY_REQUEST_WEATHER, 1);
  app_message_outbox_send();
}

static void copy_tuple(DictionaryIterator *it, uint32_t key, char *dest, size_t size, uint32_t persist_key) {
  Tuple *t = dict_find(it, key);
  if (!t) return;
  strncpy(dest, t->value->cstring, size - 1);
  dest[size - 1] = '\0';
  persist_write_string(persist_key, dest);
}

static void inbox_received(DictionaryIterator *it, void *context) {
  copy_tuple(it, MESSAGE_KEY_TEMP, s_temp, sizeof(s_temp), 1);
  copy_tuple(it, MESSAGE_KEY_HUMIDITY, s_humidity, sizeof(s_humidity), 2);
  copy_tuple(it, MESSAGE_KEY_WIND, s_wind, sizeof(s_wind), 3);
  layer_mark_dirty(s_canvas);
}

static void tick_handler(struct tm *t, TimeUnits changed) {
  update_time();
  if (t->tm_min % WEATHER_REFRESH_MIN == 0) request_weather();
}

static void battery_handler(BatteryChargeState state) {
  s_battery = state.charge_percent;
  layer_mark_dirty(s_canvas);
}

static void bt_handler(bool connected) {
  if (s_connected && !connected) vibes_double_pulse();
  s_connected = connected;
  layer_mark_dirty(s_canvas);
}

static void window_load(Window *window) {
  Layer *root = window_get_root_layer(window);
  s_canvas = layer_create(layer_get_bounds(root));
  layer_set_update_proc(s_canvas, canvas_update);
  layer_add_child(root, s_canvas);
}

static void window_unload(Window *window) { layer_destroy(s_canvas); }

static void init(void) {
  s_emblem = gbitmap_create_with_resource(RESOURCE_ID_IMAGE_EMBLEM);

  s_window = window_create();
  window_set_background_color(s_window, GColorBlack);
  window_set_window_handlers(s_window, (WindowHandlers){.load = window_load, .unload = window_unload});
  window_stack_push(s_window, true);

  s_battery = battery_state_service_peek().charge_percent;
  s_connected = connection_service_peek_pebble_app_connection();
  update_time();

  // Show last known weather until fresh data arrives
  if (persist_exists(1)) persist_read_string(1, s_temp, sizeof(s_temp));
  if (persist_exists(2)) persist_read_string(2, s_humidity, sizeof(s_humidity));
  if (persist_exists(3)) persist_read_string(3, s_wind, sizeof(s_wind));

  app_message_register_inbox_received(inbox_received);
  app_message_open(256, 64);  // room for settings Clay sends

  tick_timer_service_subscribe(MINUTE_UNIT, tick_handler);
  battery_state_service_subscribe(battery_handler);
  connection_service_subscribe((ConnectionHandlers){.pebble_app_connection_handler = bt_handler});
}

static void deinit(void) {
  tick_timer_service_unsubscribe();
  battery_state_service_unsubscribe();
  connection_service_unsubscribe();
  window_destroy(s_window);
  gbitmap_destroy(s_emblem);
}

int main(void) {
  init();
  app_event_loop();
  deinit();
}
