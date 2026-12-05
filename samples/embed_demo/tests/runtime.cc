// Copyright 2026 The Radium Authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include <windows.h>

#include <chrono>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <string>
#include <thread>

#include "radium_embed.h"

namespace {
const radium_embed_api_v1* api = nullptr;
bool loaded = false;
bool complete = false;
bool correct = false;
int cancelled = 0;

radium_string Span(const std::string& text) {
  return {text.data(), static_cast<uint32_t>(text.size())};
}

void RADIUM_CALL Navigation(void*,
                            radium_handle,
                            const radium_navigation_v1* event) {
  if (event->type == RADIUM_LOAD_STOPPED) {
    loaded = true;
  }
}

void RADIUM_CALL Result(void*, radium_status status, radium_string json) {
  complete = true;
  correct = status == RADIUM_OK && std::string(json.data, json.size) == "42" &&
            api->shutdown() == RADIUM_UNAVAILABLE &&
            api->do_work() == RADIUM_UNAVAILABLE;
  if (!correct) {
    std::fprintf(stderr, "JS assertion failed: status=%d result=%.*s\n", status,
                 static_cast<int>(json.size), json.data ? json.data : "");
  }
}

void RADIUM_CALL Cancelled(void*, radium_status status, radium_string) {
  if (status == RADIUM_CANCELLED && api->shutdown() == RADIUM_UNAVAILABLE &&
      api->do_work() == RADIUM_UNAVAILABLE) {
    ++cancelled;
  }
}

bool Pump() {
  MSG message = {};
  while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE)) {
    TranslateMessage(&message);
    DispatchMessageW(&message);
  }
  if (api->do_work() != RADIUM_OK) {
    return false;
  }
  Sleep(10);
  return true;
}

bool Wait(const bool& done) {
  const auto deadline =
      std::chrono::steady_clock::now() + std::chrono::seconds(30);
  while (!done && std::chrono::steady_clock::now() < deadline) {
    if (!Pump()) {
      return false;
    }
  }
  return done;
}
}  // namespace

int wmain(int argc, wchar_t** argv) {
  int32_t child_exit_code = -1;
  uint32_t child_error = 0;
  if (radium_embed_dispatch_v1(&child_exit_code, &child_error) != RADIUM_OK) {
    return 11;
  }
  if (child_exit_code >= 0) {
    return child_exit_code;
  }
  if (argc < 3) {
    return 2;
  }
  SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
  const auto runtime = std::filesystem::path(argv[1]).u8string();
  const auto profile = std::filesystem::path(argv[2]).u8string();
  uint32_t error = 0;
  const auto status =
      radium_embed_open_v1(Span(runtime), Span(profile), &api, &error);
  if (status != RADIUM_OK) {
    std::fprintf(stderr, "initialize status=%d win32=%lu\n", status,
                 static_cast<unsigned long>(error));
    return 3;
  }
  HWND parent =
      CreateWindowExW(0, L"STATIC", L"Radium binary runtime test",
                      WS_OVERLAPPEDWINDOW | WS_VISIBLE, 80, 80, 800, 600,
                      nullptr, nullptr, GetModuleHandleW(nullptr), nullptr);
  radium_handle view = 0;
  if (!parent || api->view_create(reinterpret_cast<uintptr_t>(parent),
                                  {0, 0, 760, 520}, &view) != RADIUM_OK) {
    return 4;
  }
  const auto child = GetWindow(parent, GW_CHILD);
  DWORD child_process = 0;
  GetWindowThreadProcessId(child, &child_process);
  if (!child || GetParent(child) != parent ||
      child_process != GetCurrentProcessId()) {
    return 12;
  }
  radium_status thread_status = RADIUM_OK;
  std::thread other([&] { thread_status = api->do_work(); });
  other.join();
  if (thread_status != RADIUM_WRONG_THREAD ||
      api->view_resize(view, {0, 0, -1, 10}) != RADIUM_INVALID_ARGUMENT ||
      api->view_reload(0) != RADIUM_INVALID_HANDLE ||
      api->view_load_url(view, Span("file:///C:/Windows/win.ini")) !=
          RADIUM_INVALID_ARGUMENT) {
    return 5;
  }
  api->view_on_navigation(view, &Navigation, nullptr);
  if (api->view_load_url(
          view, Span("data:text/html,<title>Smoke</title><input id=keyboard "
                     "style='position:fixed;left:0;top:0;width:300px;height:"
                     "100px'>")) != RADIUM_OK ||
      !Wait(loaded)) {
    return 6;
  }
  if (api->view_execute_js(
          view, Span("document.getElementById('keyboard').focus(); 6*7"),
          &Result, nullptr) != RADIUM_OK ||
      !Wait(complete) || !correct) {
    return 7;
  }
  SetFocus(child);
  SendMessageW(child, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(20, 20));
  SendMessageW(child, WM_LBUTTONUP, 0, MAKELPARAM(20, 20));
  complete = correct = false;
  if (api->view_execute_js(
          view, Span("document.getElementById('keyboard').focus(); 42"),
          &Result, nullptr) != RADIUM_OK ||
      !Wait(complete) || !correct) {
    return 14;
  }
  for (int tick = 0; tick < 10; ++tick) {
    Pump();
  }
  const LPARAM scan = static_cast<LPARAM>(MapVirtualKeyW('K', MAPVK_VK_TO_VSC))
                      << 16;
  SendMessageW(child, WM_KEYDOWN, 'K', scan | 1);
  SendMessageW(child, WM_CHAR, 'K', scan | 1);
  SendMessageW(child, WM_KEYUP, 'K', scan | 0xc0000001);
  for (int tick = 0; tick < 10; ++tick) {
    Pump();
  }
  complete = correct = false;
  if (api->view_execute_js(
          view,
          Span("document.getElementById('keyboard').value === 'K' ? 42 : 0"),
          &Result, nullptr) != RADIUM_OK ||
      !Wait(complete) || !correct) {
    std::fprintf(stderr,
                 "keyboard focus: child=%p focus=%p active=%p foreground=%p\n",
                 child, GetFocus(), GetActiveWindow(), GetForegroundWindow());
    return 14;
  }
  if (api->view_resize(view, {12, 16, 600, 400}) != RADIUM_OK) {
    return 8;
  }
  RECT child_bounds = {};
  GetClientRect(child, &child_bounds);
  if (child_bounds.right != 600 || child_bounds.bottom != 400) {
    return 13;
  }
  const auto stable_until =
      std::chrono::steady_clock::now() + std::chrono::seconds(2);
  while (std::chrono::steady_clock::now() < stable_until) {
    if (!Pump()) {
      return 15;
    }
  }
  // Destroy before pumping: an accepted JS request must be cancelled once.
  if (api->view_execute_js(view, Span("42"), &Cancelled, nullptr) !=
          RADIUM_OK ||
      api->view_destroy(view) != RADIUM_OK || cancelled != 1 ||
      api->view_reload(view) != RADIUM_INVALID_HANDLE) {
    return 9;
  }
  api->do_work();
  DestroyWindow(parent);
  if (api->shutdown() != RADIUM_OK) {
    return 10;
  }
  std::puts(
      "PASS: initialize, HWND, navigation, JS=42, keyboard, resize, "
      "wrong-thread, "
      "invalid URL/handle, callback reentry, cancel once, shutdown");
  return 0;
}
