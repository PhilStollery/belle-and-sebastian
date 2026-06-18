#include <pebble.h>

#define THEME_KEY 1

static Window *s_window;
static TextLayer *s_time_layer;
static TextLayer *s_city_layer;
static BitmapLayer *s_background_layer;
static GBitmap *s_background_bitmap;
static bool s_is_dark_theme = true;

static void update_time() {
  // Get a tm structure
  time_t temp = time(NULL);
  struct tm *tick_time = localtime(&temp);

  // Write the current hours and minutes into a buffer
  static char s_buffer[8];
  strftime(s_buffer, sizeof(s_buffer), clock_is_24h_style() ?
                                          "%H:%M" : "%I:%M", tick_time);

  // Display this time on the TextLayer
  text_layer_set_text(s_time_layer, s_buffer);
}

static void update_date() {
  // Get a tm structure
  time_t temp = time(NULL);
  struct tm *tick_time = localtime(&temp);

  // Write the city and date into a buffer (e.g., "BRISTOL 19/10")
  // Using %e for day (space-padded instead of zero-padded) and manually formatting
  static char s_date_buffer[20];
  snprintf(s_date_buffer, sizeof(s_date_buffer), "BRISTOL %d/%d", 
           tick_time->tm_mday, tick_time->tm_mon + 1);

  // Display on the city TextLayer
  text_layer_set_text(s_city_layer, s_date_buffer);
}

static void tick_handler(struct tm *tick_time, TimeUnits units_changed) {
  update_time();
  
  // Update date if day changed
  if (units_changed & DAY_UNIT) {
    update_date();
  }
}

static void apply_theme() {
  // Destroy old bitmap if it exists
  if (s_background_bitmap) {
    gbitmap_destroy(s_background_bitmap);
  }
  
  // Load the appropriate background image
  if (s_is_dark_theme) {
    s_background_bitmap = gbitmap_create_with_resource(RESOURCE_ID_IMAGE_BACKGROUND);
    text_layer_set_text_color(s_time_layer, GColorWhite);
    text_layer_set_text_color(s_city_layer, GColorWhite);
    window_set_background_color(s_window, GColorBlack);
  } else {
    s_background_bitmap = gbitmap_create_with_resource(RESOURCE_ID_IMAGE_BACKGROUND_LIGHT);
    text_layer_set_text_color(s_time_layer, GColorBlack);
    text_layer_set_text_color(s_city_layer, GColorBlack);
    window_set_background_color(s_window, GColorWhite);
  }
  
  // Update the bitmap on the layer
  if (s_background_layer) {
    bitmap_layer_set_bitmap(s_background_layer, s_background_bitmap);
  }
}

static void inbox_received_handler(DictionaryIterator *iter, void *context) {
  // Read the DarkTheme preference
  Tuple *dark_theme_t = dict_find(iter, MESSAGE_KEY_DarkTheme);
  if (dark_theme_t) {
    s_is_dark_theme = dark_theme_t->value->int32 == 1;
    
    // Save the preference
    persist_write_bool(THEME_KEY, s_is_dark_theme);
    
    // Apply the theme
    apply_theme();
  }
}

static void prv_window_load(Window *window) {
  Layer *window_layer = window_get_root_layer(window);
  GRect bounds = layer_get_bounds(window_layer);

  // Create BitmapLayer to display the GBitmap
  s_background_layer = bitmap_layer_create(bounds);
  layer_add_child(window_layer, bitmap_layer_get_layer(s_background_layer));

  // Create the TextLayer with specific bounds (2px padding on left and right)
  s_time_layer = text_layer_create(
      GRect(2, bounds.size.h - 54, bounds.size.w - 4, 50));

  // Improve the layout to be more like a watchface
  text_layer_set_background_color(s_time_layer, GColorClear);
  text_layer_set_font(s_time_layer, fonts_get_system_font(FONT_KEY_ROBOTO_BOLD_SUBSET_49));
  text_layer_set_text_alignment(s_time_layer, GTextAlignmentCenter);

  // Add it as a child layer to the Window's root layer
  layer_add_child(window_layer, text_layer_get_layer(s_time_layer));

  // Create the city TextLayer above the time
  s_city_layer = text_layer_create(
      GRect(2, bounds.size.h - 77, bounds.size.w - 4, 30));
  
  text_layer_set_background_color(s_city_layer, GColorClear);
  text_layer_set_font(s_city_layer, fonts_get_system_font(FONT_KEY_GOTHIC_28_BOLD));
  text_layer_set_text_alignment(s_city_layer, GTextAlignmentCenter);

  // Add it as a child layer to the Window's root layer
  layer_add_child(window_layer, text_layer_get_layer(s_city_layer));
  
  // Apply the theme (this will load the background and set colors)
  apply_theme();
}

static void prv_window_unload(Window *window) {
  // Destroy GBitmap
  gbitmap_destroy(s_background_bitmap);

  // Destroy BitmapLayer
  bitmap_layer_destroy(s_background_layer);

  // Destroy TextLayers
  text_layer_destroy(s_time_layer);
  text_layer_destroy(s_city_layer);
}

static void prv_init(void) {
  // Load saved theme preference (default to dark theme)
  s_is_dark_theme = persist_read_bool(THEME_KEY);
  if (!persist_exists(THEME_KEY)) {
    s_is_dark_theme = true;  // Default to dark theme
  }
  
  s_window = window_create();
  window_set_window_handlers(s_window, (WindowHandlers) {
    .load = prv_window_load,
    .unload = prv_window_unload,
  });
  
  // Open AppMessage to receive settings from phone
  app_message_register_inbox_received(inbox_received_handler);
  app_message_open(128, 128);
  
  // Register with TickTimerService (subscribe to both minute and day updates)
  tick_timer_service_subscribe(MINUTE_UNIT | DAY_UNIT, tick_handler);
  const bool animated = true;
  window_stack_push(s_window, animated);

  // Make sure the time and date are displayed from the start
  update_time();
  update_date();
}

static void prv_deinit(void) {
  window_destroy(s_window);
}

int main(void) {
  prv_init();

  APP_LOG(APP_LOG_LEVEL_DEBUG, "Done initializing, pushed window: %p", s_window);

  app_event_loop();
  prv_deinit();
}
