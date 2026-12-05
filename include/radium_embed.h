// Copyright 2026 The Radium Authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef RADIUM_EMBED_H_
#define RADIUM_EMBED_H_

#include "radium_binary.h"

#define RADIUM_EMBED_ENTRY_V1 "radium_embed_get_v1"

#ifdef __cplusplus
extern "C" {
#endif

#pragma pack(push, 8)
typedef struct radium_embed_options_v1 {
  uint32_t struct_size;
  uint32_t abi_version;
  radium_string runtime_directory;
  radium_string user_data_directory;
  // Produced by the matching precompiled sandbox library linked into the EXE.
  // Opaque to the application; never allocate or construct this yourself.
  void* sandbox_info;
  uint64_t sandbox_layout_signature;
} radium_embed_options_v1;

typedef struct radium_embed_rect_v1 {
  int32_t x;
  int32_t y;
  int32_t width;
  int32_t height;
} radium_embed_rect_v1;

typedef struct radium_embed_api_v1 {
  uint32_t struct_size;
  uint32_t abi_version;
  uint64_t sandbox_layout_signature;
  radium_status(RADIUM_CALL* initialize)(
      const radium_embed_options_v1* options);
  // Call on the initialization thread from a host timer, typically every 10ms.
  // Never call recursively or from inside an SDK callback.
  radium_status(RADIUM_CALL* do_work)(void);
  // Destroy views first. Call after the host loop returns, not in callbacks.
  // Once per process; engine unload/reinitialization is not supported.
  radium_status(RADIUM_CALL* shutdown)(void);
  // parent_hwnd is a real HWND in THIS process and on THIS UI thread.
  // Bounds are physical client-area pixels. The host owns the parent window.
  radium_status(RADIUM_CALL* view_create)(uintptr_t parent_hwnd,
                                          radium_embed_rect_v1 bounds,
                                          radium_handle* view);
  radium_status(RADIUM_CALL* view_resize)(radium_handle view,
                                          radium_embed_rect_v1 bounds);
  radium_status(RADIUM_CALL* view_destroy)(radium_handle view);
  radium_status(RADIUM_CALL* view_load_url)(radium_handle view,
                                            radium_string url);
  radium_status(RADIUM_CALL* view_reload)(radium_handle view);
  radium_status(RADIUM_CALL* view_on_navigation)(radium_handle view,
                                                 radium_navigation_fn callback,
                                                 void* user_data);
  radium_status(RADIUM_CALL* view_execute_js)(radium_handle view,
                                              radium_string script,
                                              radium_js_result_fn callback,
                                              void* user_data);
  // Client startup dispatcher only; never call in an initialized browser.
  radium_status(RADIUM_CALL* execute_child)(
      const radium_embed_options_v1* options,
      int32_t* exit_code);
} radium_embed_api_v1;

typedef const radium_embed_api_v1*(RADIUM_CALL* radium_embed_get_v1_fn)(void);
#pragma pack(pop)

// Small client implementation loads the engine by absolute path and supplies
// EXE-resident sandbox services. It never starts a separate browser host.
radium_status RADIUM_CALL
radium_embed_open_v1(radium_string runtime_directory,
                     radium_string user_data_directory,
                     const radium_embed_api_v1** api,
                     uint32_t* win32_error);

// Call FIRST in every host EXE entry, before windows/framework initialization.
// Main process: OK, *child_exit_code=-1. Continue normal application startup.
// Chromium child: blocks until finished, then OK and a nonnegative exit code.
// Return that exit code immediately; never initialize the application's UI.
radium_status RADIUM_CALL radium_embed_dispatch_v1(int32_t* child_exit_code,
                                                   uint32_t* win32_error);

#ifdef __cplusplus
}
#endif

#endif  // RADIUM_EMBED_H_
