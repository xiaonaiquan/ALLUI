// Copyright 2026 The Radium Authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include <stddef.h>

#pragma pack(push, 1)
#include "radium_embed.h"
#pragma pack(pop)

_Static_assert(sizeof(radium_string) == 16, "UTF-8 span ABI");
_Static_assert(sizeof(radium_navigation_v1) == 48, "Navigation ABI");
_Static_assert(sizeof(radium_embed_options_v1) == 56, "Initialize ABI");
_Static_assert(sizeof(radium_embed_rect_v1) == 16, "Physical rectangle ABI");
_Static_assert(sizeof(radium_embed_api_v1) == 104, "Function table ABI");
_Static_assert(offsetof(radium_embed_api_v1, initialize) == 16,
               "Pointer alignment");

int main(void) {
  return 0;
}
