// Copyright 2026 The Radium Authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef RADIUM_VIEWS_H_
#define RADIUM_VIEWS_H_

#include "radium_embed.h"

#define RADIUM_VIEWS_ENTRY_V1 "radium_views_get_v1"
#define RADIUM_CONTROL_CONTAINER 1u
#define RADIUM_CONTROL_LABEL 2u
#define RADIUM_CONTROL_BUTTON 3u
#define RADIUM_CONTROL_TEXTFIELD 4u
#define RADIUM_CONTROL_CHECKBOX 5u
#define RADIUM_CONTROL_COMBOBOX 6u
#define RADIUM_CONTROL_SLIDER 7u
#define RADIUM_CONTROL_PROGRESS 8u
#define RADIUM_CONTROL_TABS 9u
#define RADIUM_CONTROL_SCROLL 10u
#define RADIUM_CONTROL_TAB_PAGE 11u
#define RADIUM_CONTROL_HEADING 1u
#define RADIUM_LAYOUT_VERTICAL 0u
#define RADIUM_LAYOUT_HORIZONTAL 1u
#define RADIUM_EVENT_CLICKED 1u
#define RADIUM_EVENT_TEXT_CHANGED 2u
#define RADIUM_EVENT_TEXT_ACCEPTED 3u
#define RADIUM_EVENT_VALUE_CHANGED 4u
#define RADIUM_EVENT_SELECTION_CHANGED 5u
#define RADIUM_EVENT_TAB_CHANGED 6u

#ifdef __cplusplus
extern "C" {
#endif

#pragma pack(push, 8)
typedef struct radium_control_options_v1 {
  uint32_t struct_size;
  uint32_t type;
  radium_string text;
  double value;
  const radium_string* items;
  uint32_t item_count;
  uint32_t flags;
  radium_string accessible_name;
} radium_control_options_v1;

typedef struct radium_layout_v1 {
  uint32_t struct_size;
  uint32_t orientation;
  int32_t inset;
  int32_t spacing;
} radium_layout_v1;

typedef struct radium_control_state_v1 {
  uint32_t struct_size;
  uint32_t type;
  uint32_t enabled;
  uint32_t visible;
  double value;  // checked: 0/1; slider/progress: 0..1; combo/tabs: index.
} radium_control_state_v1;

typedef struct radium_control_event_v1 {
  uint32_t struct_size;
  uint32_t type;
  radium_handle control;
  double value;
  radium_string text;  // Borrowed UTF-8, valid only during the callback.
} radium_control_event_v1;
typedef void(RADIUM_CALL* radium_control_event_fn)(
    void* user_data,
    const radium_control_event_v1* event);

typedef struct radium_views_api_v1 {
  uint32_t struct_size;
  uint32_t abi_version;
  // The root is a Chromium Views container inside the host's HWND.
  radium_status(RADIUM_CALL* root_create)(uintptr_t parent_hwnd,
                                          radium_embed_rect_v1 pixels,
                                          radium_handle* root);
  radium_status(RADIUM_CALL* root_resize)(radium_handle root,
                                          radium_embed_rect_v1 pixels);
  // Invalidates all descendant handles immediately; releases on a UI task.
  radium_status(RADIUM_CALL* root_destroy)(radium_handle root);
  radium_status(RADIUM_CALL* on_event)(radium_handle root,
                                       radium_control_event_fn callback,
                                       void* user_data);
  // parent: root/container/tab page, or a scroll view's content container.
  // Scroll containers fill viewport width and scroll vertically.
  radium_status(RADIUM_CALL* create)(radium_handle parent,
                                     const radium_control_options_v1* options,
                                     radium_handle* control);
  radium_status(RADIUM_CALL* destroy)(radium_handle control);
  radium_status(RADIUM_CALL* tab_add)(radium_handle tabs,
                                      radium_string title,
                                      radium_handle* page);
  radium_status(RADIUM_CALL* set_layout)(radium_handle container,
                                         const radium_layout_v1* layout);
  // Positive weight distributes space; zero clears the flex specification.
  radium_status(RADIUM_CALL* set_flex)(radium_handle control, int32_t weight);
  // Layout/preferred sizes are DIPs, not the root's physical HWND pixels.
  radium_status(RADIUM_CALL* set_size)(radium_handle control,
                                       int32_t width,
                                       int32_t height);
  radium_status(RADIUM_CALL* set_text)(radium_handle control,
                                       radium_string text);
  // required includes the NUL byte. NULL/0 queries size without copying.
  radium_status(RADIUM_CALL* copy_text)(radium_handle control,
                                        char* buffer,
                                        uint32_t capacity,
                                        uint32_t* required);
  // Programmatic changes do not emit user-input callbacks.
  radium_status(RADIUM_CALL* set_value)(radium_handle control, double value);
  radium_status(RADIUM_CALL* get_state)(radium_handle control,
                                        radium_control_state_v1* state);
  radium_status(RADIUM_CALL* set_enabled)(radium_handle control,
                                          uint32_t enabled);
  radium_status(RADIUM_CALL* set_visible)(radium_handle control,
                                          uint32_t visible);
  radium_status(RADIUM_CALL* set_tooltip)(radium_handle control,
                                          radium_string text);
  radium_status(RADIUM_CALL* request_focus)(radium_handle control);
  // Root-relative DIPs, after the host has pumped layout tasks.
  radium_status(RADIUM_CALL* get_bounds)(radium_handle control,
                                         radium_embed_rect_v1* dips);
} radium_views_api_v1;
typedef const radium_views_api_v1*(RADIUM_CALL* radium_views_get_v1_fn)(void);
#pragma pack(pop)

// Call after radium_embed_open_v1. Uses the same UI thread/runtime/shutdown.
radium_status RADIUM_CALL radium_views_open_v1(const radium_views_api_v1** api);

#ifdef __cplusplus
}
#endif
#endif  // RADIUM_VIEWS_H_
