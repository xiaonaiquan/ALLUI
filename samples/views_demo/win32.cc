// Copyright 2026 The Radium Authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include <windows.h>

#include <shellapi.h>

#include <filesystem>
#include <memory>

#include "gallery.h"

namespace {
const radium_embed_api_v1* runtime = nullptr;
const radium_views_api_v1* views = nullptr;
std::unique_ptr<demo::Gallery> gallery;
bool pumping = false;
bool closed = false;

radium_embed_rect_v1 Client(HWND window) {
  RECT rect = {};
  GetClientRect(window, &rect);
  return {0, 0, rect.right, rect.bottom};
}
LRESULT CALLBACK WindowProc(HWND window,
                            UINT message,
                            WPARAM wparam,
                            LPARAM lparam) {
  try {
    switch (message) {
      case WM_CREATE:
        gallery = std::make_unique<demo::Gallery>(views);
        gallery->Build(reinterpret_cast<uintptr_t>(window), Client(window));
        if (!SetTimer(window, 42, 10, nullptr)) {
          return -1;
        }
        return 0;
      case WM_SIZE:
        if (gallery) {
          gallery->Resize(Client(window));
        }
        return 0;
      case WM_GETMINMAXINFO: {
        auto* size = reinterpret_cast<MINMAXINFO*>(lparam);
        const UINT dpi = GetDpiForWindow(window);
        size->ptMinTrackSize = {MulDiv(480, dpi, 96), MulDiv(440, dpi, 96)};
        return 0;
      }
      case WM_DPICHANGED: {
        const auto* rect = reinterpret_cast<const RECT*>(lparam);
        SetWindowPos(window, nullptr, rect->left, rect->top,
                     rect->right - rect->left, rect->bottom - rect->top,
                     SWP_NOZORDER | SWP_NOACTIVATE);
        return 0;
      }
      case WM_TIMER:
        // Chromium can dispatch a timer from its nested native message pump.
        if (wparam == 42 && !pumping) {
          pumping = true;
          const auto worked = runtime->do_work();
          pumping = false;
          demo::Check(worked);
        }
        return 0;
      case WM_CLOSE:
        KillTimer(window, 42);
        gallery.reset();
        DestroyWindow(window);
        return 0;
      case WM_DESTROY:
        closed = true;
        gallery.reset();
        PostQuitMessage(0);
        return 0;
    }
  } catch (const std::exception& error) {
    std::fprintf(stderr, "Views demo: %s\n", error.what());
    if (message == WM_CREATE) {
      gallery.reset();
      return -1;
    }
    PostMessageW(window, WM_CLOSE, 0, 0);
    return 0;
  }
  return DefWindowProcW(window, message, wparam, lparam);
}
}  // namespace

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, wchar_t*, int show) {
  int32_t child_exit = -1;
  uint32_t error = 0;
  if (radium_embed_dispatch_v1(&child_exit, &error) != RADIUM_OK) {
    return 6;
  }
  if (child_exit >= 0) {
    return child_exit;
  }
  SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
  int argc = 0;
  auto** argv = CommandLineToArgvW(GetCommandLineW(), &argc);
  if (!argv) {
    return 2;
  }
  std::string runtime_path, profile_path;
  for (int i = 1; i < argc; ++i) {
    const std::wstring arg = argv[i];
    if (arg == L"--runtime" && i + 1 < argc) {
      runtime_path = std::filesystem::path(argv[++i]).u8string();
    } else if (arg == L"--profile" && i + 1 < argc) {
      profile_path = std::filesystem::path(argv[++i]).u8string();
    } else {
      LocalFree(argv);
      return 2;
    }
  }
  LocalFree(argv);
  const auto opened = radium_embed_open_v1(
      demo::Text(runtime_path), demo::Text(profile_path), &runtime, &error);
  if (opened != RADIUM_OK) {
    MessageBoxW(nullptr,
                L"Unable to initialize SDK. Check --runtime and --profile.",
                L"Radium Views", MB_OK | MB_ICONERROR);
    return 3;
  }
  if (radium_views_open_v1(&views) != RADIUM_OK) {
    runtime->shutdown();
    return 4;
  }
  WNDCLASSW type = {};
  type.hInstance = instance;
  type.lpfnWndProc = &WindowProc;
  type.lpszClassName = L"RadiumNativeControlsDemo";
  type.hCursor = LoadCursorW(nullptr, IDC_ARROW);
  RegisterClassW(&type);
  HWND window = CreateWindowExW(
      0, type.lpszClassName, L"Radium Native Controls",
      WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN, CW_USEDEFAULT, CW_USEDEFAULT, 820,
      720, nullptr, nullptr, instance, nullptr);
  if (window) {
    ShowWindow(window, show);
  }
  MSG message = {};
  while (window && !closed && GetMessageW(&message, nullptr, 0, 0) > 0) {
    TranslateMessage(&message);
    DispatchMessageW(&message);
  }
  gallery.reset();
  const auto stopped = runtime->shutdown();
  return window && stopped == RADIUM_OK ? 0 : 5;
}
