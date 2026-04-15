/*
 * Copyright (C) 2026 cocoruby@ArtCoded.fr
 * * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 */

#include <pebble.h>
#include <ctype.h>

static Window *s_main_window;
static Layer *s_canvas_layer;

// Bitmap resources
static GBitmap *s_bg_bitmap;
static GBitmap *s_charging_bitmap;
static GBitmap *s_btc_bitmap;
static GBitmap *s_btd_bitmap;
static GBitmap *s_steps_bitmap;
static GBitmap *s_heart_bitmap;
static GBitmap *s_hour_bitmap;
static GBitmap *s_minute_bitmap;
static GBitmap *s_six_bitmap;
static GBitmap *s_nine_bitmap;

// Fonts
static GFont s_font_counters;
static GFont s_font_date;

static char s_month_buffer[12];
static char s_day_buffer[8];

// Status
static uint8_t s_battery_level = 100;
static bool s_is_charging = false;
static bool s_is_connected = false;
static int s_step_count = 0;
static int s_heart_rate = 0;

// Clay Configuration
#define SETTINGS_KEY 1

typedef struct ClaySettings {
  bool steps_activate;
  int steps_target;
  bool hrate_activate;
  int hrate_max;
  bool transparent_hands_activate;
} ClaySettings;

static ClaySettings settings;

static void prv_default_settings() {
  settings.steps_activate = true;
  settings.steps_target = 5000;
  settings.hrate_activate = true;
  settings.hrate_max = 176;
  settings.transparent_hands_activate = false;
}

static void prv_save_settings() {
  persist_write_data(SETTINGS_KEY, &settings, sizeof(settings));
}

static void prv_load_settings() {
  prv_default_settings();
  persist_read_data(SETTINGS_KEY, &settings, sizeof(settings));
}


// Format step counter on 3 digits, as "596" or "1.5k"
static void smart_format_k(int num, char* buffer, size_t buf_size) {
  if (num < 1000) {
    snprintf(buffer, buf_size, "%d", num);
  } else if (num < 10000) {
    int decimal = (num % 1000) / 100;
    snprintf(buffer, buf_size, "%d.%dk", num / 1000, decimal);
  } else {
    snprintf(buffer, buf_size, "%dk", num / 1000);
  }
}

// Battery drawing
static void draw_battery(GContext *ctx, GRect bounds) {
  int batt_y = 18;
  int bat_w = 53;
  int bat_h = 16;
  int border = 1;
  int bat_step = 4;
  int center_x = bounds.size.w / 2;
  int bat_x = center_x - (bat_w / 2);
  
  //DEBUG
  //APP_LOG(APP_LOG_LEVEL_DEBUG, "Niveau de batterie actuel : %d%%", (int)s_battery_level);
  
  // Green outside border & (+)button
  graphics_context_set_fill_color(ctx, GColorKellyGreen);
  graphics_fill_rect(ctx, GRect(bat_x, batt_y, bat_w, bat_h), 0, GCornerNone);
  graphics_fill_rect(ctx, GRect(bat_x + bat_w, batt_y + bat_h/2-3, 3, 6), 0, GCornerNone);
  
  // Black inside
  graphics_context_set_fill_color(ctx, GColorBlack);
  graphics_fill_rect(ctx, GRect(bat_x + border, batt_y + border, bat_w - 2*border, bat_h - 2*border), 0, GCornerNone);
  
  // Draw bars and colors depending on battery level
  if (s_battery_level <= 5) {
    graphics_context_set_fill_color(ctx, GColorRed);
    graphics_fill_rect(ctx, GRect(bat_x + border, batt_y + border, bat_w - 2*border, bat_h - 2*border), 0, GCornerNone);
  } else if (s_battery_level >= 100) {
    graphics_context_set_fill_color(ctx, GColorKellyGreen);
    graphics_fill_rect(ctx, GRect(bat_x + border, batt_y + border, bat_w - 2*border, bat_h - 2*border), 0, GCornerNone);
  } else {
    int battlevel = s_battery_level / 10;
    graphics_context_set_fill_color(ctx, GColorKellyGreen);
    for (int i = -1; i < battlevel; i++) {
      int step_x = 1+bat_x + border + (i+1) * (bat_step + border);
      graphics_fill_rect(ctx, GRect(step_x, batt_y + 2*border, bat_step, bat_h - 4*border), 0, GCornerNone);
    }
  }
  
  // Add charging bitmap if necessary
  if (s_is_charging && s_charging_bitmap) {
    GRect chg_bounds = gbitmap_get_bounds(s_charging_bitmap);
    graphics_context_set_compositing_mode(ctx, GCompOpSet);
    graphics_draw_bitmap_in_rect(ctx, s_charging_bitmap, GRect((bounds.size.w - chg_bounds.size.w) / 2, 16, chg_bounds.size.w, chg_bounds.size.h));
    graphics_context_set_compositing_mode(ctx, GCompOpAssign);
  }
}

// Steps counter drawing
static void draw_steps(GContext *ctx, GRect bounds) {
  if (settings.steps_activate){
    int outer_radius = 30;
    int inner_radius = outer_radius - 4;
    int ydec = 20;
    int cx = bounds.size.w / 2;
    int cy = bounds.size.h - ydec - outer_radius;
    int levels = 20;
    int obj = settings.steps_target;
    //APP_LOG(APP_LOG_LEVEL_DEBUG, "steps target : %d%", obj);
    
    int steps_by_level = obj / levels;

    // TEST
    //s_step_count=635;

    int nb_levels_cleared = s_step_count / steps_by_level;
    if (nb_levels_cleared > levels) nb_levels_cleared = levels;
    
    // Background circles
    graphics_context_set_fill_color(ctx, GColorDarkGreen);
    graphics_fill_circle(ctx, GPoint(cx, cy), outer_radius);
    
    // Target evolution (arc drawn with a radial circle with a black circle inside)
    if (nb_levels_cleared > 0) {
      // Outer Radial part
      int32_t angle = (TRIG_MAX_ANGLE * nb_levels_cleared) / levels;
      graphics_context_set_fill_color(ctx, GColorKellyGreen);
      graphics_fill_radial(ctx, GRect(cx - outer_radius, cy - outer_radius, 2*outer_radius, 2*outer_radius), GOvalScaleModeFitCircle, outer_radius, 0, angle);
    }
    // Black circle part
    graphics_context_set_fill_color(ctx, GColorBlack);
    graphics_fill_circle(ctx, GPoint(cx, cy), inner_radius);
    
    // Steps bitmap
    if (s_steps_bitmap) {
      GRect bitmap_bounds = gbitmap_get_bounds(s_steps_bitmap);
      int xbitmap = (bounds.size.w - bitmap_bounds.size.w) / 2;
      int ybitmap = cy - inner_radius + 5;
      graphics_draw_bitmap_in_rect(ctx, s_steps_bitmap, GRect(xbitmap, ybitmap, bitmap_bounds.size.w, bitmap_bounds.size.h));
    }
    
    // Steps text
    char steps_buffer[16];
    smart_format_k(s_step_count, steps_buffer, sizeof(steps_buffer));
    graphics_context_set_text_color(ctx, GColorWhite);
    GRect text_bounds = GRect(0, cy, bounds.size.w, 30);
    graphics_draw_text(ctx, steps_buffer, s_font_counters, text_bounds, GTextOverflowModeWordWrap, GTextAlignmentCenter, NULL);
    
    // Stripes for next levels to achieve
    if (s_step_count < obj) {
      graphics_context_set_stroke_color(ctx, GColorBlack);
      graphics_context_set_stroke_width(ctx, 2);
      int start_idx = nb_levels_cleared > 0 ? nb_levels_cleared - 1 : 0;
      
      for (int i = start_idx + 1; i <= levels; i++) {
        int32_t angle = (i * TRIG_MAX_ANGLE) / levels;
        int inner_x = cx + (sin_lookup(angle) * (inner_radius - 2) / TRIG_MAX_RATIO);
        int inner_y = cy - (cos_lookup(angle) * (inner_radius - 2) / TRIG_MAX_RATIO);
        int outer_x = cx + (sin_lookup(angle) * (outer_radius + 2) / TRIG_MAX_RATIO);
        int outer_y = cy - (cos_lookup(angle) * (outer_radius + 2) / TRIG_MAX_RATIO);
        
        graphics_draw_line(ctx, GPoint(inner_x, inner_y), GPoint(outer_x, outer_y));
      }
    }
  } else {
    // If steps counter is deactivated
    if (s_six_bitmap) {
      //APP_LOG(APP_LOG_LEVEL_DEBUG, "[x] Deactivate steps");
      GRect bitmap_bounds = gbitmap_get_bounds(s_six_bitmap);
      int xbitmap = (bounds.size.w - bitmap_bounds.size.w) / 2;
      int ybitmap = bounds.size.h - bitmap_bounds.size.h - 20;
      graphics_draw_bitmap_in_rect(ctx, s_six_bitmap, GRect(xbitmap, ybitmap, bitmap_bounds.size.w, bitmap_bounds.size.h));
    }
  }
}

// Heart Rate Monitor
static void draw_heart(GContext *ctx, GRect bounds) {
  if (settings.hrate_activate){
    int outer_radius = 26;
    int inner_radius = outer_radius - 4;
    int xdec = 20;
    int cx = xdec + outer_radius;
    int cy = bounds.size.h / 2;
    int circle_steps = 10;
    int fcmax = settings.hrate_max;

    //TEST
    //s_heart_rate = 70;
    
    // Calculate percentage to the maximum heart rate
    int32_t max_percent = ((int32_t)s_heart_rate *100) / fcmax;
    //APP_LOG(APP_LOG_LEVEL_DEBUG, "Percent Max freq : %d%%", max_percent);
    
    // Background circles
    graphics_context_set_fill_color(ctx, GColorDarkGreen);
    graphics_fill_circle(ctx, GPoint(cx, cy), outer_radius);
    
    // Drawing of percentage to the maximum heart rate
    // First, set the color
    if (max_percent <=70){
      graphics_context_set_fill_color(ctx, GColorKellyGreen);
    } else if (max_percent <= 85){
      graphics_context_set_fill_color(ctx, GColorOrange);
    } else {
      graphics_context_set_fill_color(ctx, GColorRed);
    }
    int32_t angle = 180 - ( 180 * max_percent / 100 );
    
    // Drawing (arc drawn with a radial circle with a black circle inside)
    // Outer Radial part
    graphics_fill_radial(ctx, GRect(cx - outer_radius, cy - outer_radius, 2*outer_radius+1, 2*outer_radius+1), GOvalScaleModeFitCircle, outer_radius+1, DEG_TO_TRIGANGLE(angle), DEG_TO_TRIGANGLE(360-angle));
    
    // Black circle part
    graphics_context_set_fill_color(ctx, GColorBlack);
    graphics_fill_circle(ctx, GPoint(cx, cy), inner_radius);
    
    // Stripes
    graphics_context_set_stroke_color(ctx, GColorBlack);
    graphics_context_set_stroke_width(ctx, 2);
    
    for (int i = 0; i <= circle_steps; i++) {
      int32_t angle = (i * TRIG_MAX_ANGLE) / circle_steps;
      int inner_x = cx + (sin_lookup(angle) * (inner_radius - 2) / TRIG_MAX_RATIO);
      int inner_y = cy - (cos_lookup(angle) * (inner_radius - 2) / TRIG_MAX_RATIO);
      int outer_x = cx + (sin_lookup(angle) * (outer_radius + 2) / TRIG_MAX_RATIO);
      int outer_y = cy - (cos_lookup(angle) * (outer_radius + 2) / TRIG_MAX_RATIO);
      
      graphics_draw_line(ctx, GPoint(inner_x, inner_y), GPoint(outer_x, outer_y));
    }
    
    // Heart bitmap
    if (s_heart_bitmap) {
      GRect bitmap_bounds = gbitmap_get_bounds(s_heart_bitmap);
      int xbitmap = cx - (bitmap_bounds.size.w / 2);
      int ybitmap = cy - inner_radius + 5;
      graphics_draw_bitmap_in_rect(ctx, s_heart_bitmap, GRect(xbitmap, ybitmap, bitmap_bounds.size.w, bitmap_bounds.size.h));
    }
    
    // Heart Rate text
    char heart_buffer[16];
    smart_format_k(s_heart_rate, heart_buffer, sizeof(heart_buffer));
    graphics_context_set_text_color(ctx, GColorWhite);
    GRect text_bounds = GRect(xdec, cy-5, 2*outer_radius, 30);
    graphics_draw_text(ctx, heart_buffer, s_font_counters, text_bounds, GTextOverflowModeWordWrap, GTextAlignmentCenter, NULL);
  }else{
    // If HR monitor is deactivated
    if (s_nine_bitmap) {
      //APP_LOG(APP_LOG_LEVEL_DEBUG, "[x] Deactivate HR");
      GRect bitmap_bounds = gbitmap_get_bounds(s_nine_bitmap);
      int xbitmap = 20;
      int ybitmap = bounds.size.h/2 - bitmap_bounds.size.h/2;
      graphics_draw_bitmap_in_rect(ctx, s_nine_bitmap, GRect(xbitmap, ybitmap, bitmap_bounds.size.w, bitmap_bounds.size.h));
    }
  }
  
}

// Drawing Date
static void draw_date(GContext *ctx, GRect bounds) {
  int box_date_x = bounds.size.w - 85;
  int box_date_y = (bounds.size.h/2)-15;
  int box_date_w = 65;
  int box_date_h = 30;
  int border = 1;
  
  //DEBUG
  //APP_LOG(APP_LOG_LEVEL_DEBUG, "Niveau de batterie actuel : %d%%", (int)s_battery_level);
  
  // Outside green border
  graphics_context_set_fill_color(ctx, GColorKellyGreen);
  graphics_fill_rect(ctx, GRect(box_date_x, box_date_y, box_date_w, box_date_h), 4, GCornersAll);
  
  // Inside black for month
  graphics_context_set_fill_color(ctx, GColorBlack);
  graphics_fill_rect(ctx, GRect(box_date_x + border, box_date_y + border, box_date_w - 2*border, box_date_h - 2*border), 4, GCornersAll);
  
  // Inside white for date number
  graphics_context_set_fill_color(ctx, GColorWhite);
  graphics_fill_rect(ctx, GRect(box_date_x + 3 * (box_date_w/5) , box_date_y + 4*border, 2 * (box_date_w/5) - 2*border, box_date_h - 8*border), 2, GCornersAll);
  
  // Month text
  graphics_context_set_text_color(ctx, GColorWhite);
  GRect text_bounds = GRect(box_date_x, box_date_y+5, 3 * (box_date_w/5), 30);
  graphics_draw_text(ctx, s_month_buffer, s_font_date, text_bounds, GTextOverflowModeWordWrap, GTextAlignmentCenter, NULL);
  
  // Date number text
  graphics_context_set_text_color(ctx, GColorBlack);
  text_bounds = GRect(box_date_x + 3 * (box_date_w/5), box_date_y+5, 2 * (box_date_w/5), 30);
  graphics_draw_text(ctx, s_day_buffer, s_font_date, text_bounds, GTextOverflowModeWordWrap, GTextAlignmentCenter, NULL);
}

// Rendering
static void canvas_update_proc(Layer *layer, GContext *ctx) {
  GRect bounds = layer_get_bounds(layer);
  
  // Background
  if (s_bg_bitmap) {
    GRect bg_bounds = gbitmap_get_bounds(s_bg_bitmap);
    graphics_draw_bitmap_in_rect(ctx, s_bg_bitmap, GRect((bounds.size.w - bg_bounds.size.w) / 2, (bounds.size.h - bg_bounds.size.h) / 2, bg_bounds.size.w, bg_bounds.size.h));
  }
  
  // Bluetooth
  GBitmap *bt_icon = s_is_connected ? s_btc_bitmap : s_btd_bitmap;
  if (bt_icon) {
    GRect bt_bounds = gbitmap_get_bounds(bt_icon);
    graphics_draw_bitmap_in_rect(ctx, bt_icon, GRect((bounds.size.w - bt_bounds.size.w) / 2, 50, bt_bounds.size.w, bt_bounds.size.h));
  }
  
  // Battery
  draw_battery(ctx, bounds);
  
  // Steps
  draw_steps(ctx, bounds);
  
  // Heart
  draw_heart(ctx, bounds);
  
  // Date
  draw_date(ctx, bounds);
  
  // Hour
  s_hour_bitmap = gbitmap_create_with_resource(RESOURCE_ID_HOUR);
  s_minute_bitmap = gbitmap_create_with_resource(RESOURCE_ID_MINUTE);
  if (settings.transparent_hands_activate){
    s_hour_bitmap = gbitmap_create_with_resource(RESOURCE_ID_THOUR);
    s_minute_bitmap = gbitmap_create_with_resource(RESOURCE_ID_TMINUTE);
  }

  time_t temp = time(NULL);
  struct tm *tick_time = localtime(&temp);
  
  GPoint screen_center = GPoint(bounds.size.w / 2, bounds.size.h / 2);
  if (s_hour_bitmap) {
    GRect hr_bounds = gbitmap_get_bounds(s_hour_bitmap);
    GPoint hr_pivot = GPoint(hr_bounds.size.w / 2, hr_bounds.size.h);
    
    // Angle on 12 hours basis
    // + minutes to have the hour hand move slowly
    int32_t hr_angle = (TRIG_MAX_ANGLE * (tick_time->tm_hour % 12)) / 12;
    hr_angle += (TRIG_MAX_ANGLE * tick_time->tm_min) / (12 * 60);
    
    // Drawing Hour hand
    graphics_context_set_compositing_mode(ctx, GCompOpSet);
    graphics_draw_rotated_bitmap(ctx, s_hour_bitmap, hr_pivot, hr_angle, screen_center);
    graphics_context_set_compositing_mode(ctx, GCompOpAssign);
  }
  if (s_minute_bitmap) {
    GRect min_bounds = gbitmap_get_bounds(s_minute_bitmap);
    GPoint min_pivot = GPoint(min_bounds.size.w / 2, min_bounds.size.h); 
    
    // Angle on 60 minutes basis
    int32_t min_angle = (TRIG_MAX_ANGLE * tick_time->tm_min) / 60;
    
    // Drawing minute hand
    graphics_context_set_compositing_mode(ctx, GCompOpSet);
    graphics_draw_rotated_bitmap(ctx, s_minute_bitmap, min_pivot, min_angle, screen_center);
    graphics_context_set_compositing_mode(ctx, GCompOpAssign);
    
  }
  
  // Center
  int outer_radius = 6;
  int inner_radius = 2;
  int cx = bounds.size.w / 2;
  int cy = bounds.size.h / 2;
  
  // Center circle (hands mount point)
  graphics_context_set_fill_color(ctx, GColorDarkGray);
  graphics_fill_circle(ctx, GPoint(cx, cy), outer_radius);
  
  // Black centered circle
  graphics_context_set_fill_color(ctx, GColorBlack);
  graphics_fill_circle(ctx, GPoint(cx, cy), inner_radius);
  
}

// ---- System callbacks ---

// Tick handler
static void tick_handler(struct tm *tick_time, TimeUnits units_changed) {
  // Get step count
  s_step_count = (int)health_service_sum_today(HealthMetricStepCount);
  //DEBUG
  //APP_LOG(APP_LOG_LEVEL_DEBUG, "Step count : %d%", s_step_count);
  
  // Get month and day
  strftime(s_month_buffer, sizeof(s_month_buffer), "%b", tick_time);
  for (int i = 0; s_month_buffer[i]; i++) {
    s_month_buffer[i] = toupper((unsigned char)s_month_buffer[i]);
  }
  strftime(s_day_buffer, sizeof(s_day_buffer), "%d", tick_time);
  
  //Get Heart rate
  HealthServiceAccessibilityMask hr = health_service_metric_accessible(HealthMetricHeartRateBPM, time(NULL), time(NULL));
  if (hr & HealthServiceAccessibilityMaskAvailable) {
    HealthValue val = health_service_peek_current_value(HealthMetricHeartRateBPM);
    //DEBUG
    //APP_LOG(APP_LOG_LEVEL_DEBUG, "Current Heart Rate : %d%", (int)health_service_peek_current_value(HealthMetricHeartRateBPM));
    if(val > 0) {
      s_heart_rate = (int)health_service_peek_current_value(HealthMetricHeartRateBPM);
    }
  }
  layer_mark_dirty(s_canvas_layer);
}

// Battery handler
static void battery_handler(BatteryChargeState charge_state) {
  s_battery_level = charge_state.charge_percent;
  s_is_charging = charge_state.is_charging;
  layer_mark_dirty(s_canvas_layer);
}

// Bluetooth handler
static void bt_handler(bool connected) {
  s_is_connected = connected;
  layer_mark_dirty(s_canvas_layer);
}


// ---- Cycle de vie de l'application ----

static void main_window_load(Window *window) {
  Layer *window_layer = window_get_root_layer(window);
  GRect bounds = layer_get_bounds(window_layer);
    
  // Fonts loading
  s_font_counters = fonts_load_custom_font(resource_get_handle(RESOURCE_ID_FONT_CHAKRAPETCH_BOLD_18));
  s_font_date = fonts_load_custom_font(resource_get_handle(RESOURCE_ID_FONT_ROBOTOMONO_BOLD_16));
  
  // Bitmaps loading
  s_bg_bitmap = gbitmap_create_with_resource(RESOURCE_ID_BACK);
  s_charging_bitmap = gbitmap_create_with_resource(RESOURCE_ID_CHARG);
  s_btc_bitmap = gbitmap_create_with_resource(RESOURCE_ID_BTC);
  s_btd_bitmap = gbitmap_create_with_resource(RESOURCE_ID_BTD);
  s_steps_bitmap = gbitmap_create_with_resource(RESOURCE_ID_STEPS);
  s_heart_bitmap = gbitmap_create_with_resource(RESOURCE_ID_HEART);
  
  s_hour_bitmap = gbitmap_create_with_resource(RESOURCE_ID_HOUR);
  s_minute_bitmap = gbitmap_create_with_resource(RESOURCE_ID_MINUTE);
  if (settings.transparent_hands_activate){
    s_hour_bitmap = gbitmap_create_with_resource(RESOURCE_ID_THOUR);
    s_minute_bitmap = gbitmap_create_with_resource(RESOURCE_ID_TMINUTE);
  }
  
  s_six_bitmap = gbitmap_create_with_resource(RESOURCE_ID_SIX);
  s_nine_bitmap = gbitmap_create_with_resource(RESOURCE_ID_NINE);
  
  // Main canvas
  s_canvas_layer = layer_create(bounds);
  layer_set_update_proc(s_canvas_layer, canvas_update_proc);
  layer_add_child(window_layer, s_canvas_layer);
  
  // Status Init
  battery_handler(battery_state_service_peek());
  s_is_connected = connection_service_peek_pebble_app_connection();
  s_step_count = (int)health_service_sum_today(HealthMetricStepCount);
}

static void main_window_unload(Window *window) {
  // Resources destruction
  gbitmap_destroy(s_bg_bitmap);
  gbitmap_destroy(s_charging_bitmap);
  gbitmap_destroy(s_btc_bitmap);
  gbitmap_destroy(s_btd_bitmap);
  gbitmap_destroy(s_steps_bitmap);
  gbitmap_destroy(s_heart_bitmap);
  gbitmap_destroy(s_hour_bitmap);
  gbitmap_destroy(s_minute_bitmap);
  gbitmap_destroy(s_six_bitmap);
  gbitmap_destroy(s_nine_bitmap);
  layer_destroy(s_canvas_layer);
}

// PKJS Communication (Clay configuration)
static void inbox_received_callback(DictionaryIterator *iterator, void *context) {
  Tuple *activate_steps_t = dict_find(iterator, MESSAGE_KEY_steps_activate);
  if (activate_steps_t) {
    settings.steps_activate = activate_steps_t->value->int32 == 1;
  }
  
  Tuple *target_steps_t = dict_find(iterator, MESSAGE_KEY_steps_target);
  if (target_steps_t) {
    settings.steps_target = atoi(target_steps_t->value->cstring);
  }
  
  Tuple *activate_hrate_t = dict_find(iterator, MESSAGE_KEY_hrate_activate);
  if (activate_hrate_t) {
    settings.hrate_activate = activate_hrate_t->value->int32 == 1;
  }
  
  Tuple *max_hrate_t = dict_find(iterator, MESSAGE_KEY_hrate_max);
  if (max_hrate_t) {
    settings.hrate_max = atoi(max_hrate_t->value->cstring);
  }

  Tuple *activate_transparent_hands_t = dict_find(iterator, MESSAGE_KEY_transparent_hands_activate);
  if (activate_transparent_hands_t) {
    settings.transparent_hands_activate = activate_transparent_hands_t->value->int32 == 1;
  }  
  
  // Save and apply if any settings were changed
  if (activate_steps_t || target_steps_t || activate_hrate_t || max_hrate_t || activate_transparent_hands_t) {
    prv_save_settings();
    layer_mark_dirty(s_canvas_layer);
  }
}

static void inbox_dropped_callback(AppMessageResult reason, void *context) {
  APP_LOG(APP_LOG_LEVEL_ERROR, "Message dropped!");
}

static void outbox_failed_callback(DictionaryIterator *iterator, AppMessageResult reason, void *context) {
  APP_LOG(APP_LOG_LEVEL_ERROR, "Outbox send failed!");
}

static void outbox_sent_callback(DictionaryIterator *iterator, void *context) {
  APP_LOG(APP_LOG_LEVEL_INFO, "Outbox send success!");
}

static void init() {
  prv_load_settings();
  s_main_window = window_create();

  // Set the background color
  window_set_background_color(s_main_window, GColorBlack);

  window_set_window_handlers(s_main_window, (WindowHandlers) {
    .load = main_window_load,
    .unload = main_window_unload
  });
  window_stack_push(s_main_window, true);
  
  // Register AppMessage callbacks
  app_message_register_inbox_received(inbox_received_callback);
  app_message_register_inbox_dropped(inbox_dropped_callback);
  app_message_register_outbox_failed(outbox_failed_callback);
  app_message_register_outbox_sent(outbox_sent_callback);
  
  // Open AppMessage
  const int inbox_size = 128;
  const int outbox_size = 128;
  app_message_open(inbox_size, outbox_size);
  
  // System events subscriptions
  tick_timer_service_subscribe(MINUTE_UNIT, tick_handler);
  battery_state_service_subscribe(battery_handler);
  connection_service_subscribe((ConnectionHandlers) {.pebble_app_connection_handler = bt_handler});
}

static void deinit() {
  tick_timer_service_unsubscribe();
  battery_state_service_unsubscribe();
  connection_service_unsubscribe();
  window_destroy(s_main_window);
}

int main(void) {
  init();
  app_event_loop();
  deinit();
}