/*
 * Copyright (c) 2025 The ZMK Contributors
 *
 * SPDX-License-Identifier: MIT
 */

 #include <drivers/input_processor.h>
 #include <zephyr/logging/log.h>
 #include <zmk/endpoints.h>
 #include <zmk/hid.h>
 #include "input_processor_gestures.h"
 
 LOG_MODULE_DECLARE(gestures, CONFIG_ZMK_LOG_LEVEL);
 
 int tap_detection_handle_start(const struct device *dev, struct gesture_event_t *event) {
     struct gesture_config *config = (struct gesture_config *)dev->config;
     struct gesture_data *data = (struct gesture_data *)dev->data;
 
     if (! config->tap_detection.enabled) {
         return -1;
     }
 
     k_work_reschedule(&data->tap_detection.tap_timeout_work, K_MSEC(config->tap_detection.tap_timout_ms));
     data->tap_detection.is_waiting_for_tap = true;
 
     if (config->tap_detection.prevent_movement_during_tap) {
         event->raw_event_1->code = 0;
         event->raw_event_1->type = 0;
         event->raw_event_1->value = 0;
 
         event->raw_event_2->code = 0;
         event->raw_event_2->type = 0;
         event->raw_event_2->value = 0;
     }
 
     return 0;
 }
 
 int tap_detection_handle_touch(const struct device *dev, struct gesture_event_t *event) {
     struct gesture_config *config = (struct gesture_config *)dev->config;
     struct gesture_data *data = (struct gesture_data *)dev->data;
 
     if (! config->tap_detection.enabled) {
         return -1;
     }
 
     if (data->tap_detection.is_waiting_for_tap && config->tap_detection.prevent_movement_during_tap) {
         event->raw_event_1->code = 0;
         event->raw_event_1->type = 0;
         event->raw_event_1->value = 0;
 
         event->raw_event_2->code = 0;
         event->raw_event_2->type = 0;
         event->raw_event_2->value = 0;
     }
 
     return 0;
 }
 
 
 /* Work Queue Callback */
 static void tap_timeout_callback(struct k_work *work) {
     struct k_work_delayable *d_work = k_work_delayable_from_work(work);
     struct tap_detection_data *data = CONTAINER_OF(d_work, struct tap_detection_data, tap_timeout_work);
     const struct device *dev = data->all->dev;
     struct gesture_config *config = (struct gesture_config *)dev->config;

     data->is_waiting_for_tap = false;
     if (data->all->touch_detection.touching) {
         LOG_DBG("time expired but touch is ongoing - it's not a tap");
         return;
     }

     uint32_t now = k_uptime_get();
     uint8_t button = 0; // left click

     if (config->tap_detection.upper_zone_right_click) {
         uint16_t x = data->all->touch_detection.x;
         uint16_t y = data->all->touch_detection.y;
         uint16_t upper_bound = config->circular_scroll.height * config->tap_detection.upper_zone_percent / 100;
         bool in_upper_zone = y <= upper_bound;
         bool in_right_half = x >= config->circular_scroll.width / 2;
         bool is_double_tap = (now - data->last_tap_timestamp) <= config->tap_detection.double_tap_window_ms;

         if (in_upper_zone && in_right_half && is_double_tap) {
             button = 1; // right click
         }
     }
     data->last_tap_timestamp = now;

     LOG_DBG("tap detected - sending button %d press", button);
     zmk_hid_mouse_button_press(button);
     zmk_endpoints_send_mouse_report();
     zmk_hid_mouse_button_release(button);
     zmk_endpoints_send_mouse_report();
 }
 
 int tap_detection_init(const struct device *dev) {
     struct gesture_config *config = (struct gesture_config *)dev->config;
     struct gesture_data *data = (struct gesture_data *)dev->data;
 
     LOG_DBG("tap_detection: %s, timeout in ms: %d, prevent_movement_during_tap: %s", 
         config->tap_detection.enabled ? "yes" : "no", 
         config->tap_detection.tap_timout_ms,
         config->tap_detection.prevent_movement_during_tap ? "yes" : "no");
 
     if (!config->tap_detection.enabled) {
         return -1;
     }
     k_work_init_delayable(&data->tap_detection.tap_timeout_work, tap_timeout_callback);
 
     return 0;
 }
 