// Red Vanguard watchface for Pebble Time 2 (emery, 200x228 color)
// Original angular robot emblem + time, date, battery, Bluetooth status.
#include <pebble.h>

#define EMBLEM_TOP 12

static Window *s_window;
static Layer *s_canvas;
static char s_time[8];
static char s_date[16];
static int s_battery = 100;
static bool s_connected = true;

// ---- Emblem: angular robot face (x centred on 0, y from 0 to 100) ----
typedef enum { C_MAIN, C_METAL, C_DARK, C_EYES, C_BLACK } ShapeColor;

static GPoint s_ear_l[]  = {{-54, 4}, {-34, 28}, {-34, 58}, {-42, 40}};
static GPoint s_ear_r[]  = {{54, 4}, {34, 28}, {34, 58}, {42, 40}};
static GPoint s_head[]   = {{-22, 4}, {22, 4}, {36, 22}, {36, 58}, {24, 78}, {-24, 78}, {-36, 58}, {-36, 22}};
static GPoint s_gem[]    = {{0, 10}, {6, 17}, {0, 24}, {-6, 17}};
static GPoint s_brow[]   = {{-32, 26}, {0, 34}, {32, 26}, {32, 32}, {0, 40}, {-32, 32}};
static GPoint s_visor[]  = {{-30, 38}, {0, 46}, {30, 38}, {28, 46}, {0, 56}, {-28, 46}};
static GPoint s_jaw[]    = {{-26, 64}, {26, 64}, {16, 90}, {0, 100}, {-16, 90}};
static GPoint s_vent_l[] = {{-17, 70}, {-5, 70}, {-7, 86}};
static GPoint s_vent_r[] = {{17, 70}, {5, 70}, {7, 86}};

#define SHAPE(pts, col) {{.num_points = ARRAY_LENGTH(pts), .points = pts}, col}
static struct { GPathInfo info; ShapeColor color; } SHAPES[] = {
  SHAPE(s_ear_l, C_METAL), SHAPE(s_ear_r, C_METAL), SHAPE(s_head, C_MAIN),
  SHAPE(s_gem, C_METAL),   SHAPE(s_brow, C_DARK),   SHAPE(s_visor, C_EYES),
  SHAPE(s_jaw, C_METAL),   SHAPE(s_vent_l, C_BLACK), SHAPE(s_vent_r, C_BLACK),
};
#define NUM_SHAPES ARRAY_LENGTH(SHAPES)
static GPath *s_paths[NUM_SHAPES];

static GColor shape_color(ShapeColor c) {
  // Emblem goes grey (eyes off) when the phone disconnects
  switch (c) {
    case C_MAIN:  return s_connected ? GColorRed : GColorDarkGray;
    case C_METAL: return s_connected ? GColorLightGray : GColorDarkGray;
    case C_DARK:  return s_connected ? GColorDarkCandyAppleRed : GColorBlack;
    case C_EYES:  return s_connected ? GColorCyan : GColorBlack;
    default:      return GColorBlack;
  }
}

static void draw_emblem(GContext *ctx, GRect bounds) {
  GPoint origin = GPoint(bounds.size.w / 2, EMBLEM_TOP);
  for (unsigned i = 0; i < NUM_SHAPES; i++) {
    gpath_move_to(s_paths[i], origin);
    graphics_context_set_fill_color(ctx, shape_color(SHAPES[i].color));
    gpath_draw_filled(ctx, s_paths[i]);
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
  for (unsigned i = 0; i < NUM_SHAPES; i++) s_paths[i] = gpath_create(&SHAPES[i].info);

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
  for (unsigned i = 0; i < NUM_SHAPES; i++) gpath_destroy(s_paths[i]);
}

int main(void) {
  init();
  app_event_loop();
  deinit();
}
