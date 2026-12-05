// Copyright 2026 The Radium Authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include <windows.h>

#include <shellapi.h>

#include <cstdio>
#include <cstring>
#include <cwchar>
#include <string>

#include "radium_embed.h"

namespace {
const radium_embed_api_v1* api = nullptr;
radium_handle view = 0;
HWND main_window = nullptr;
std::string initial_url;
constexpr UINT_PTR kPumpTimer = 42;

radium_string Text(const char* text) {
  return {text, static_cast<uint32_t>(std::strlen(text))};
}

std::string Utf8(const wchar_t* value) {
  const auto length = static_cast<int>(std::wcslen(value));
  const auto size = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, value,
                                        length, nullptr, 0, nullptr, nullptr);
  if (!size) {
    return {};
  }
  std::string result(size, '\0');
  WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, value, length,
                      result.data(), size, nullptr, nullptr);
  return result;
}

void RADIUM_CALL Result(void*, radium_status status, radium_string json) {
  if (!IsWindow(main_window)) {
    return;
  }
  try {
    std::string value = "Radium Embedded Win32 | JS: ";
    value +=
        status == RADIUM_OK ? std::string(json.data, json.size) : "cancelled";
    const auto count = MultiByteToWideChar(
        CP_UTF8, 0, value.data(), static_cast<int>(value.size()), nullptr, 0);
    std::wstring title(count, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, value.data(),
                        static_cast<int>(value.size()), title.data(), count);
    SetWindowTextW(main_window, title.c_str());
  } catch (...) {
  }
}

void RADIUM_CALL Navigation(void*,
                            radium_handle,
                            const radium_navigation_v1* event) {
  if (IsWindow(main_window) && event->type == RADIUM_LOAD_STOPPED) {
    SetWindowTextW(main_window, L"Radium Embedded Win32 | loaded");
  }
}

void Resize(HWND window) {
  if (!view) {
    return;
  }
  RECT bounds = {};
  GetClientRect(window, &bounds);
  api->view_resize(
      view, {0, 44, bounds.right, bounds.bottom > 44 ? bounds.bottom - 44 : 0});
}

LRESULT CALLBACK WindowProc(HWND window,
                            UINT message,
                            WPARAM wparam,
                            LPARAM lparam) {
  switch (message) {
    case WM_CREATE: {
      main_window = window;
      CreateWindowW(L"BUTTON", L"Reload", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                    8, 8, 90, 28, window, reinterpret_cast<HMENU>(1), nullptr,
                    nullptr);
      CreateWindowW(L"BUTTON", L"Run JS", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                    106, 8, 90, 28, window, reinterpret_cast<HMENU>(2), nullptr,
                    nullptr);
      RECT bounds = {};
      GetClientRect(window, &bounds);
      if (api->view_create(reinterpret_cast<uintptr_t>(window),
                           {0, 44, bounds.right, bounds.bottom - 44},
                           &view) != RADIUM_OK) {
        return -1;
      }
      api->view_on_navigation(view, &Navigation, nullptr);
      const auto url =
          initial_url.empty()
              ? Text(
                    "data:text/html;charset=utf-8,<!doctype html><meta "
                    "charset=utf-8>"
                    "<title>Embedded "
                    "SDK</title><style>body{margin:32px;font:18px system-ui}"
                    "h1{font-size:28px}output{display:block;margin:24px "
                    "0;color:green}"
                    "</style><h1>In-process WebView</h1><p>Hosted inside this "
                    "Win32 EXE.</p>"
                    "<input aria-label=Text placeholder='Type here'>")
              : Text(initial_url.c_str());
      if (api->view_load_url(view, url) != RADIUM_OK) {
        return -1;
      }
      SetTimer(window, kPumpTimer, 10, nullptr);
      return 0;
    }
    case WM_SIZE:
      Resize(window);
      return 0;
    case WM_DPICHANGED: {
      const auto* bounds = reinterpret_cast<const RECT*>(lparam);
      SetWindowPos(window, nullptr, bounds->left, bounds->top,
                   bounds->right - bounds->left, bounds->bottom - bounds->top,
                   SWP_NOZORDER | SWP_NOACTIVATE);
      return 0;
    }
    case WM_TIMER:
      if (wparam == kPumpTimer) {
        api->do_work();
      }
      return 0;
    case WM_COMMAND:
      if (LOWORD(wparam) == 1) {
        api->view_reload(view);
      }
      if (LOWORD(wparam) == 2) {
        api->view_execute_js(
            view,
            Text("(() => { const n = Number(document.body.dataset.count || 0) "
                 "+ 1; "
                 "document.body.dataset.count = n; "
                 "let out=document.getElementById('embed-count'); "
                 "if(!out){out=document.createElement('output');out.id='embed-"
                 "count';"
                 "document.body.append(out);}out.textContent='Native JS count: "
                 "'+n;return n;})()"),
            &Result, nullptr);
      }
      return 0;
    case WM_CLOSE:
      KillTimer(window, kPumpTimer);
      if (view) {
        api->view_destroy(view);
        view = 0;
      }
      DestroyWindow(window);
      return 0;
    case WM_DESTROY:
      PostQuitMessage(0);
      return 0;
    default:
      return DefWindowProcW(window, message, wparam, lparam);
  }
}
}  // namespace

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, wchar_t*, int show) {
  int32_t child_exit_code = -1;
  uint32_t child_error = 0;
  if (radium_embed_dispatch_v1(&child_exit_code, &child_error) != RADIUM_OK) {
    return 6;
  }
  if (child_exit_code >= 0) {
    return child_exit_code;
  }
  SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
  int argc = 0;
  auto** argv = CommandLineToArgvW(GetCommandLineW(), &argc);
  std::string runtime, profile;
  if (!argv) {
    return 2;
  }
  for (int i = 1; i < argc; ++i) {
    const std::wstring arg = argv[i];
    if (arg == L"--runtime" && i + 1 < argc) {
      runtime = Utf8(argv[++i]);
    } else if (arg == L"--profile" && i + 1 < argc) {
      profile = Utf8(argv[++i]);
    } else if (arg == L"--url" && i + 1 < argc) {
      initial_url = Utf8(argv[++i]);
    } else {
      LocalFree(argv);
      return 2;
    }
  }
  LocalFree(argv);
  uint32_t error = 0;
  const auto status = radium_embed_open_v1(Text(runtime.c_str()),
                                           Text(profile.c_str()), &api, &error);
  if (status != RADIUM_OK) {
    std::fprintf(stderr, "Embed initialize: status=%d win32=%lu\n", status,
                 static_cast<unsigned long>(error));
    return 3;
  }
  WNDCLASSW type = {};
  type.lpfnWndProc = &WindowProc;
  type.hInstance = instance;
  type.lpszClassName = L"RadiumEmbeddedHost";
  type.hCursor = LoadCursorW(nullptr, IDC_ARROW);
  type.hbrBackground = GetSysColorBrush(COLOR_WINDOW);
  RegisterClassW(&type);
  HWND window = CreateWindowExW(0, type.lpszClassName, L"Radium Embedded Win32",
                                WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
                                CW_USEDEFAULT, CW_USEDEFAULT, 1000, 720,
                                nullptr, nullptr, instance, nullptr);
  if (!window) {
    api->shutdown();
    return 4;
  }
  ShowWindow(window, show);
  MSG message = {};
  while (GetMessageW(&message, nullptr, 0, 0) > 0) {
    TranslateMessage(&message);
    DispatchMessageW(&message);
  }
  const auto shutdown = api->shutdown();
  return shutdown == RADIUM_OK ? 0 : 5;
}
