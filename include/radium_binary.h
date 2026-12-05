// Copyright 2026 The Radium Authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef RADIUM_BINARY_H_
#define RADIUM_BINARY_H_

#include <stdint.h>

#if defined(_WIN32)
#define RADIUM_CALL __cdecl
#else
#define RADIUM_CALL
#endif

#ifdef __cplusplus
extern "C" {
#endif

#define RADIUM_BINARY_ABI_V1 1u

typedef int32_t radium_status;
typedef uint64_t radium_handle;

#define RADIUM_OK 0
#define RADIUM_INVALID_ARGUMENT 1
#define RADIUM_WRONG_THREAD 2
#define RADIUM_NOT_RUNNING 3
#define RADIUM_INVALID_HANDLE 4
#define RADIUM_CANCELLED 5
#define RADIUM_UNAVAILABLE 6
#define RADIUM_ABI_MISMATCH 7
#define RADIUM_INTERNAL_ERROR 8
#define RADIUM_BUFFER_TOO_SMALL 9

#define RADIUM_NAV_STARTED 1u
#define RADIUM_NAV_FINISHED 2u
#define RADIUM_LOAD_STARTED 3u
#define RADIUM_LOAD_STOPPED 4u
#define RADIUM_LOAD_PROGRESS 5u
#define RADIUM_TITLE_CHANGED 6u
#define RADIUM_URL_CHANGED 7u
#define RADIUM_LOAD_FAILED 8u

// Windows x64, default 8-byte alignment, including inside a packed client TU.
#pragma pack(push, 8)

// UTF-8 byte span, not necessarily NUL-terminated. Borrowed for the call only.
typedef struct radium_string {
  const char* data;
  uint32_t size;
} radium_string;

typedef struct radium_navigation_v1 {
  uint32_t struct_size;
  uint32_t type;
  radium_string url;
  radium_string title;
  int32_t net_error;
  uint32_t is_error_page;
} radium_navigation_v1;

typedef void(RADIUM_CALL* radium_navigation_fn)(
    void* user_data,
    radium_handle webview,
    const radium_navigation_v1* event);
typedef void(RADIUM_CALL* radium_js_result_fn)(void* user_data,
                                               radium_status status,
                                               radium_string json);

#pragma pack(pop)

#ifdef __cplusplus
}
#endif

#endif  // RADIUM_BINARY_H_
