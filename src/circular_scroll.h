/*
 * Copyright (c) 2025 The ZMK Contributors
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include "input_processor_gestures.h"

struct circular_scroll_data {
    bool is_tracking;
    uint16_t previous_angle;
    gesture_data *all;

    uint16_t half_width, half_height;
    uint32_t inner_radius_squared, outer_radius_squared;
};

struct circular_scroll_config {
    const bool enabled;
    const uint16_t width, height;
    const uint8_t circular_scroll_rim_percent;
};

extern volatile bool scroll_mode_active;

handle_init_t circular_scroll_init;
handle_touch_t circular_scroll_handle_start;
handle_touch_t  circular_scroll_handle_touch;
handle_touch_end_t circular_scroll_handle_end;

struct edge_scroll_data {
    bool is_tracking;
    uint16_t previous_y;
    uint16_t zone_x_min;
};

struct edge_scroll_config {
    const bool enabled;
    const uint16_t width;
    const uint8_t right_side_vertical_scroll_percent;
};

handle_init_t edge_scroll_init;
handle_touch_t edge_scroll_handle_start;
handle_touch_t edge_scroll_handle_touch;
handle_touch_end_t edge_scroll_handle_end;

