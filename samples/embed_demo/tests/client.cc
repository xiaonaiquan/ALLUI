// Copyright 2026 The Radium Authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "radium_embed.h"

int main(int argc, char**) {
  int32_t child_exit_code = 99;
  uint32_t child_error = 9;
  const auto dispatched =
      radium_embed_dispatch_v1(&child_exit_code, &child_error);
  if (argc > 1) {
    return dispatched == RADIUM_INVALID_ARGUMENT && child_exit_code == -1 ? 0
                                                                          : 5;
  }
  if (dispatched != RADIUM_OK || child_exit_code != -1 || child_error) {
    return 6;
  }
  if (radium_embed_dispatch_v1(nullptr, &child_error) !=
      RADIUM_INVALID_ARGUMENT) {
    return 7;
  }
  const radium_embed_api_v1* api = nullptr;
  uint32_t error = 9;
  if (radium_embed_open_v1({nullptr, 0}, {nullptr, 0}, &api, &error) !=
          RADIUM_INVALID_ARGUMENT ||
      api || error) {
    return 1;
  }
  if (radium_embed_open_v1({"relative", 8}, {"relative", 8}, &api, &error) !=
      RADIUM_INVALID_ARGUMENT) {
    return 2;
  }
  if (radium_embed_open_v1({"a\0b", 3}, {"relative", 8}, &api, &error) !=
      RADIUM_INVALID_ARGUMENT) {
    return 3;
  }
  if (radium_embed_open_v1({"\xff", 1}, {"relative", 8}, &api, &error) !=
      RADIUM_INVALID_ARGUMENT) {
    return 4;
  }
  return 0;
}
