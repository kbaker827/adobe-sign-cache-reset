// Autobot watchface for Pebble Time 2 (emery, 200x228 color)
// Original robot-hero emblem + time, date, battery, Bluetooth status.
#include <pebble.h>

#define EMBLEM_TOP 12

static Window *s_window;
static Layer *s_canvas;
static char s_time[8];
static char s_date[16];
static int s_battery = 100;
static bool s_connected = true;

// ---- Emblem shapes (x centred on 0, y from 0 to ~100) ----
static GPoint s_helmet_pts[] = {{-30, 8}, {30, 8}, {38, 26}, {36, 72}, {20, 96}, {-20, 96}, {-36, 72}, {-38, 26}};
static GPoint s_fin_l_pts[]  = {{-48, 18}, {-38, 30}, {-38, 64}, {-46, 58}};
static GPoint s_fin_r_pts[]  = {{48, 18}, {38, 30}, {38, 64}, {46, 58}};
static GPoint s_crest_pts[]  = {{-7, 0}, {7, 0}, {4, 32}, {-4, 32}};
static GPoint s_visor_pts[]  = {{-30, 38}, {-4, 38}, {-4, 50}, {-26, 50}};
static GPoint s_visor2_pts[] = {{30, 38}, {4, 38}, {4, 50}, {26, 50}};
static GPoint s_face_pts[]   = {{-18, 58}, {18, 58}, {14, 88}, {-14, 88}};

#define PATH_INFO(pts) {.num_points = ARRAY_LENGTH(pts), .points = pts}
static const GPathInfo HELMET = PATH_INFO(s_helmet_pts);
static const GPathInfo FIN_L  = PATH_INFO(s_fin_l_pts);
static const GPathInfo FIN_R  = PATH_INFO(s_fin_r_pts);
static const GPathInfo CREST  = PATH_INFO(s_crest_pts);
static const GPathInfo VISOR  = PATH_INFO(s_visor_pts);
static const GPathInfo VISOR2 = PATH_INFO(s_visor2_pts);
static const GPathInfo FACE   = PATH_INFO(s_face_pts);

static GPath *s_helmet, *s_fin_l, *s_fin_r, *s_crest, *s_visor, *s_visor2, *s_face;

static void fill_path(GContext *ctx, GPath *path, GColor color) {
  graphics_context_set_fill_color(ctx, color);
  gpath_draw_filled(ctx, path);
}

static void draw_emblem(GContext *ctx, GRect bounds) {
  GPoint origin = GPoint(bounds.size.w / 2, EMBLEM_TOP);
  GPath *all[] = {s_helmet, s_fin_l, s_fin_r, s_crest, s_visor, s_visor2, s_face};
  for (unsigned i = 0; i < ARRAY_LENGTH(all); i++) gpath_move_to(all[i], origin);

  // Emblem goes grey when the phone disconnects
  GColor main  = s_connected ? GColorRed : GColorDarkGray;
  GColor metal = s_connected ? GColorLightGray : GColorDarkGray;
  GColor eyes  = s_connected ? GColorCyan : GColorBlack;

  fill_path(ctx, s_fin_l, metal);
  fill_path(ctx, s_fin_r, metal);
  fill_path(ctx, s_helmet, main);
  fill_path(ctx, s_crest, metal);
  fill_path(ctx, s_visor, eyes);
  fill_path(ctx, s_visor2, eyes);
  fill_path(ctx, s_face, metal);

  // Mouth grill
  graphics_context_set_stroke_color(ctx, GColorBlack);
  graphics_context_set_stroke_width(ctx, 3);
  for (int x = -8; x <= 8; x += 8) {
    graphics_draw_line(ctx, GPoint(origin.x + x, origin.y + 66), GPoint(origin.x + x, origin.y + 82));
  }
}

static void canvas_update(Layer *layer, GContext *ctx) {
  GRect b = layer_get_bounds(layer);
  graphics_context_set_fill_color(ctx, GColorBlack);
  graphics_fill_rect(ctx, b, 0, GCornerNone);

  draw_emblem(ctx, b);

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

static void tick_handler(struct tm *t, TimeUnits changed) { update_time(); }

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
  s_helmet = gpath_create(&HELMET);
  s_fin_l  = gpath_create(&FIN_L);
  s_fin_r  = gpath_create(&FIN_R);
  s_crest  = gpath_create(&CREST);
  s_visor  = gpath_create(&VISOR);
  s_visor2 = gpath_create(&VISOR2);
  s_face   = gpath_create(&FACE);

  s_window = window_create();
  window_set_background_color(s_window, GColorBlack);
  window_set_window_handlers(s_window, (WindowHandlers){.load = window_load, .unload = window_unload});
  window_stack_push(s_window, true);

  s_battery = battery_state_service_peek().charge_percent;
  s_connected = connection_service_peek_pebble_app_connection();
  update_time();

  tick_timer_service_subscribe(MINUTE_UNIT, tick_handler);
  battery_state_service_subscribe(battery_handler);
  connection_service_subscribe((ConnectionHandlers){.pebble_app_connection_handler = bt_handler});
}

static void deinit(void) {
  tick_timer_service_unsubscribe();
  battery_state_service_unsubscribe();
  connection_service_unsubscribe();
  window_destroy(s_window);
  gpath_destroy(s_helmet); gpath_destroy(s_fin_l); gpath_destroy(s_fin_r);
  gpath_destroy(s_crest); gpath_destroy(s_visor); gpath_destroy(s_visor2); gpath_destroy(s_face);
}

int main(void) {
  init();
  app_event_loop();
  deinit();
}
