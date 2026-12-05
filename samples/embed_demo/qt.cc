// Copyright 2026 The Radium Authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include <windows.h>

#include <QApplication>
#include <QHBoxLayout>
#include <QPushButton>
#include <QResizeEvent>
#include <QTimer>
#include <QVBoxLayout>
#include <QWidget>

#include "radium_embed.h"

namespace {
const radium_embed_api_v1* api = nullptr;
radium_handle view = 0;

radium_string Span(const QByteArray& bytes) {
  return {bytes.constData(), static_cast<uint32_t>(bytes.size())};
}

class Container final : public QWidget {
 public:
  Container() { setAttribute(Qt::WA_NativeWindow); }
  void resizeEvent(QResizeEvent* event) override {
    QWidget::resizeEvent(event);
    if (!view) {
      return;
    }
    RECT rect = {};
    GetClientRect(reinterpret_cast<HWND>(winId()), &rect);
    api->view_resize(view, {0, 0, rect.right, rect.bottom});
  }
};
}  // namespace

int main(int argc, char** argv) {
  int32_t child_exit_code = -1;
  uint32_t child_error = 0;
  if (radium_embed_dispatch_v1(&child_exit_code, &child_error) != RADIUM_OK) {
    return 6;
  }
  if (child_exit_code >= 0) {
    return child_exit_code;
  }
  QApplication application(argc, argv);
  const auto args = application.arguments();
  if (args.size() != 3) {
    return 2;
  }
  const auto runtime = args[1].toUtf8(), profile = args[2].toUtf8();
  uint32_t error = 0;
  if (radium_embed_open_v1(Span(runtime), Span(profile), &api, &error) !=
      RADIUM_OK) {
    return 3;
  }
  QWidget window;
  window.setWindowTitle("Radium Embedded Qt");
  auto* layout = new QVBoxLayout(&window);
  auto* buttons = new QHBoxLayout();
  auto* reload = new QPushButton("Reload", &window);
  buttons->addWidget(reload);
  layout->addLayout(buttons);
  auto* container = new Container();
  layout->addWidget(container, 1);
  window.resize(1000, 720);
  window.show();
  RECT rect = {};
  GetClientRect(reinterpret_cast<HWND>(container->winId()), &rect);
  if (api->view_create(static_cast<uintptr_t>(container->winId()),
                       {0, 0, rect.right, rect.bottom}, &view) != RADIUM_OK) {
    return 4;
  }
  const auto url = QByteArray("https://example.com/");
  api->view_load_url(view, Span(url));
  QObject::connect(reload, &QPushButton::clicked,
                   [&] { api->view_reload(view); });
  QTimer timer;
  QObject::connect(&timer, &QTimer::timeout, [&] { api->do_work(); });
  timer.start(10);
  const int result = application.exec();
  timer.stop();
  api->view_destroy(view);
  view = 0;
  return api->shutdown() == RADIUM_OK ? result : 5;
}
