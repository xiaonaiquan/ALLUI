// Copyright 2026 The Radium Authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include <windows.h>

#include <cmath>
#include <filesystem>
#include <limits>
#include <thread>

#include "../gallery.h"

namespace {
const radium_embed_api_v1* runtime = nullptr;
const radium_views_api_v1* api = nullptr;
int events[7] = {};
bool reentry_safe = true;
bool destroy_in_callback = false;
bool destroy_root_in_callback = false;
radium_handle root = 0;
std::string last_text;

void Require(bool condition, const char* message) {
  if (!condition) {
    throw std::runtime_error(message);
  }
}
void Pump(int count = 12) {
  for (int i = 0; i < count; ++i) {
    MSG message = {};
    while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE)) {
      TranslateMessage(&message);
      DispatchMessageW(&message);
    }
    demo::Check(runtime->do_work());
    Sleep(10);
  }
}
void RADIUM_CALL Event(void*, const radium_control_event_v1* event) {
  if (event->type < 7) {
    ++events[event->type];
  }
  last_text.assign(event->text.data, event->text.size);
  reentry_safe = reentry_safe && runtime->shutdown() == RADIUM_UNAVAILABLE &&
                 runtime->do_work() == RADIUM_UNAVAILABLE;
  if (destroy_in_callback) {
    reentry_safe = reentry_safe && api->destroy(event->control) == RADIUM_OK;
  }
  if (destroy_root_in_callback) {
    reentry_safe = reentry_safe && api->root_destroy(root) == RADIUM_OK;
  }
}
void Key(HWND child, UINT code, bool character = false) {
  const LPARAM scan = static_cast<LPARAM>(MapVirtualKeyW(code, MAPVK_VK_TO_VSC))
                      << 16;
  SendMessageW(child, WM_KEYDOWN, code, scan | 1);
  if (character) {
    SendMessageW(child, WM_CHAR, code, scan | 1);
  }
  SendMessageW(child, WM_KEYUP, code, scan | 0xc0000001);
  Pump();
}
radium_embed_rect_v1 Bounds(radium_handle control) {
  radium_embed_rect_v1 result = {};
  demo::Check(api->get_bounds(control, &result));
  return result;
}
void Click(HWND child, radium_handle control) {
  const auto rect = Bounds(control);
  const int dpi = static_cast<int>(GetDpiForWindow(child));
  const int x = MulDiv(rect.x + rect.width / 2, dpi, 96);
  const int y = MulDiv(rect.y + rect.height / 2, dpi, 96);
  Require(rect.width > 0 && rect.height > 0, "control has zero bounds");
  SetFocus(child);
  SendMessageW(child, WM_MOUSEMOVE, 0, MAKELPARAM(x, y));
  SendMessageW(child, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(x, y));
  SendMessageW(child, WM_LBUTTONUP, 0, MAKELPARAM(x, y));
  Pump();
}
radium_handle Add(radium_handle parent, uint32_t type) {
  radium_control_options_v1 options = {};
  options.struct_size = sizeof(options);
  options.type = type;
  options.text = demo::Text("temporary");
  radium_handle id = 0;
  demo::Check(api->create(parent, &options, &id));
  return id;
}
}  // namespace

int wmain(int argc, wchar_t** argv) {
  int32_t child_exit = -1;
  uint32_t error = 0;
  if (radium_embed_dispatch_v1(&child_exit, &error) != RADIUM_OK) {
    return 11;
  }
  if (child_exit >= 0) {
    return child_exit;
  }
  if (argc < 3) {
    return 2;
  }
  HWND parent = nullptr;
  try {
    Require(radium_views_open_v1(nullptr) == RADIUM_INVALID_ARGUMENT,
            "null Views output");
    Require(radium_views_open_v1(&api) == RADIUM_NOT_RUNNING && !api,
            "Views opened before engine");
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    const auto path = std::filesystem::path(argv[1]).u8string();
    const auto profile = std::filesystem::path(argv[2]).u8string();
    demo::Check(radium_embed_open_v1(demo::Text(path), demo::Text(profile),
                                     &runtime, &error));
    demo::Check(radium_views_open_v1(&api));
    parent = CreateWindowExW(0, L"STATIC", L"Native Views runtime test",
                             WS_OVERLAPPEDWINDOW | WS_VISIBLE | WS_CLIPCHILDREN,
                             80, 80, 820, 720, nullptr, nullptr,
                             GetModuleHandleW(nullptr), nullptr);
    Require(parent != nullptr, "host window");
    {
      demo::Gallery gallery(api);
      gallery.Build(reinterpret_cast<uintptr_t>(parent), {0, 0, 800, 660});
      root = gallery.root;
      Pump(25);
      const auto child = GetWindow(parent, GW_CHILD);
      Require(child && GetParent(child) == parent, "embedded child HWND");
      const auto wide = Bounds(gallery.name);
      std::printf("textfield bounds: %d,%d %dx%d\n", wide.x, wide.y, wide.width,
                  wide.height);
      Require(wide.width > 300 && wide.height >= 30, "textfield layout");
      gallery.Resize({0, 0, 500, 460});
      Pump();
      Require(Bounds(gallery.name).width < wide.width, "responsive width");
      gallery.Resize({0, 0, 800, 660});
      Pump();
      demo::Check(api->set_value(gallery.tabs, 1));
      Pump();
      Click(child, gallery.add);
      Require(gallery.rows.size() == 17, "gallery Add callback");
      const auto added_row = gallery.rows.back();
      Click(child, gallery.remove);
      Require(gallery.rows.size() == 16 &&
                  api->set_enabled(added_row, 1) == RADIUM_INVALID_HANDLE,
              "gallery Remove callback / invalidation");
      demo::Check(api->set_value(gallery.tabs, 0));
      Pump();
      Click(child, gallery.enabled);
      Require(!gallery.State(gallery.name).enabled, "gallery checkbox binding");
      Click(child, gallery.reset);
      Require(gallery.State(gallery.name).enabled &&
                  gallery.Read(gallery.name) == "Radium",
              "gallery Reset callback");
      Click(child, gallery.slider);
      Require(std::abs(gallery.State(gallery.slider).value -
                       gallery.State(gallery.progress).value) < .001,
              "gallery slider/progress binding");
      Click(child, gallery.apply);
      Require(gallery.Read(gallery.status) == "Applied: Radium / Development",
              "gallery Apply callback");
      demo::Check(api->on_event(root, &Event, nullptr));
      radium_status thread_status = RADIUM_OK;
      std::thread worker(
          [&] { thread_status = api->set_value(gallery.slider, .5); });
      worker.join();
      Require(thread_status == RADIUM_WRONG_THREAD, "wrong-thread check");
      Require(api->set_value(gallery.slider,
                             std::numeric_limits<double>::quiet_NaN()) ==
                  RADIUM_INVALID_ARGUMENT,
              "NaN value");
      Require(
          api->set_value(gallery.environment, 3) == RADIUM_INVALID_ARGUMENT &&
              api->set_value(gallery.environment, .5) ==
                  RADIUM_INVALID_ARGUMENT,
          "combobox range");
      Require(api->set_text(gallery.slider, demo::Text("bad")) ==
                  RADIUM_INVALID_ARGUMENT,
              "wrong control type");
      Require(api->root_resize(root, {0, 0, -1, 10}) == RADIUM_INVALID_ARGUMENT,
              "invalid root bounds");
      uint32_t required = 0;
      demo::Check(api->copy_text(gallery.name, nullptr, 0, &required));
      char tiny[] = {'x', 'y'};
      Require(required == 7 &&
                  api->copy_text(gallery.name, tiny, 2, &required) ==
                      RADIUM_BUFFER_TOO_SMALL &&
                  tiny[0] == 'x',
              "caller-owned text buffer");
      demo::Check(
          api->set_text(gallery.name, demo::Text("\xe4\xb8\xad\xe6\x96\x87")));
      Require(gallery.Read(gallery.name) == "\xe4\xb8\xad\xe6\x96\x87",
              "UTF8 round trip");
      demo::Check(api->set_value(gallery.slider, .6));
      demo::Check(api->set_value(gallery.progress, -1));
      demo::Check(api->set_value(gallery.environment, 1));
      demo::Check(api->set_value(gallery.tabs, 1));
      demo::Check(api->set_value(gallery.tabs, 0));
      demo::Check(api->set_visible(gallery.percent, 0));
      Require(!gallery.State(gallery.percent).visible, "hide");
      demo::Check(api->set_visible(gallery.percent, 1));
      demo::Check(api->set_flex(gallery.tabs, 0));
      demo::Check(api->set_flex(gallery.tabs, 1));
      demo::Check(api->set_enabled(gallery.apply, 0));
      Require(!gallery.State(gallery.apply).enabled, "disable");
      demo::Check(api->set_enabled(gallery.apply, 1));
      Pump();
      for (int count : events) {
        Require(count == 0, "programmatic change emitted input event");
      }

      Click(child, gallery.name);
      demo::Check(api->request_focus(gallery.name));
      Key(child, VK_END);
      Key(child, 'K', true);
      Require(gallery.Read(gallery.name) == "\xe4\xb8\xad\xe6\x96\x87K" &&
                  events[RADIUM_EVENT_TEXT_CHANGED] > 0,
              "native keyboard / text callback");
      Key(child, VK_RETURN);
      Require(events[RADIUM_EVENT_TEXT_ACCEPTED] == 1, "Enter callback");
      Click(child, gallery.enabled);
      Require(gallery.State(gallery.enabled).value == 0 &&
                  events[RADIUM_EVENT_VALUE_CHANGED] > 0,
              "checkbox mouse callback");
      demo::Check(api->request_focus(gallery.slider));
      const auto slider_before = gallery.State(gallery.slider).value;
      const auto values_before = events[RADIUM_EVENT_VALUE_CHANGED];
      Key(child, VK_RIGHT);
      Require(gallery.State(gallery.slider).value > slider_before &&
                  events[RADIUM_EVENT_VALUE_CHANGED] > values_before,
              "slider key callback");
      demo::Check(api->request_focus(gallery.environment));
      Key(child, VK_DOWN);
      Require(gallery.State(gallery.environment).value == 2 &&
                  events[RADIUM_EVENT_SELECTION_CHANGED] > 0,
              "combobox key callback");
      Require(last_text == "Production", "borrowed text snapshot");

      auto subtree = Add(root, RADIUM_CONTROL_CONTAINER);
      auto leaf = Add(subtree, RADIUM_CONTROL_LABEL);
      demo::Check(api->destroy(subtree));
      Require(
          api->set_text(leaf, demo::Text("stale")) == RADIUM_INVALID_HANDLE &&
              api->destroy(subtree) == RADIUM_INVALID_HANDLE,
          "subtree invalidation");
      Pump();
      destroy_in_callback = true;
      Click(child, gallery.apply);
      Require(events[RADIUM_EVENT_CLICKED] == 1 &&
                  api->set_enabled(gallery.apply, 1) == RADIUM_INVALID_HANDLE,
              "self delete from pressed callback");
      destroy_in_callback = false;
      destroy_root_in_callback = true;
      Click(child, gallery.reset);
      Require(reentry_safe &&
                  api->set_enabled(gallery.name, 1) == RADIUM_INVALID_HANDLE,
              "root delete / callback reentry");
      gallery.root = 0;
      Pump();
    }
    // The host may also die before root_destroy; ViewTracker must prevent UAF.
    radium_handle orphan = 0;
    demo::Check(api->root_create(reinterpret_cast<uintptr_t>(parent),
                                 {0, 0, 100, 100}, &orphan));
    auto label = Add(orphan, RADIUM_CONTROL_LABEL);
    DestroyWindow(parent);
    parent = nullptr;
    Pump();
    Require(api->set_text(label, demo::Text("gone")) == RADIUM_INVALID_HANDLE,
            "external HWND destruction");
    demo::Check(api->root_destroy(orphan));
    demo::Check(runtime->shutdown());
    Require(api->destroy(label) == RADIUM_NOT_RUNNING, "post-shutdown check");
    std::puts(
        "PASS: C Views gallery, DPI/layout, text/UTF8, state, native "
        "keyboard/mouse callbacks, "
        "silent setters, validation, subtree/self/root destroy, reentry, "
        "external HWND, shutdown");
    return 0;
  } catch (const std::exception& failure) {
    std::fprintf(stderr, "FAIL: %s (win32=%lu)\n", failure.what(),
                 static_cast<unsigned long>(error));
    if (parent) {
      DestroyWindow(parent);
    }
    if (runtime) {
      runtime->shutdown();
    }
    return 1;
  }
}
