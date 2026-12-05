// Copyright 2026 The Radium Authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef RADIUM_SAMPLES_VIEWS_DEMO_GALLERY_H_
#define RADIUM_SAMPLES_VIEWS_DEMO_GALLERY_H_

#include <cstdio>
#include <cstring>
#include <stdexcept>
#include <string>
#include <vector>

#include "radium_views.h"

namespace demo {
inline radium_string Text(const char* value) {
  return {value, static_cast<uint32_t>(std::strlen(value))};
}
inline radium_string Text(const std::string& value) {
  return {value.data(), static_cast<uint32_t>(value.size())};
}
inline void Check(radium_status status) {
  if (status != RADIUM_OK) {
    throw std::runtime_error("SDK status " + std::to_string(status));
  }
}

// Business state contains C handles only, never Chromium types or ownership.
class Gallery {
 public:
  explicit Gallery(const radium_views_api_v1* api) : api_(api) {}
  ~Gallery() {
    if (root) {
      api_->root_destroy(root);
    }
  }
  Gallery(const Gallery&) = delete;
  Gallery& operator=(const Gallery&) = delete;

  void Build(uintptr_t hwnd, radium_embed_rect_v1 pixels) {
    Check(api_->root_create(hwnd, pixels, &root));
    auto heading = Add(root, RADIUM_CONTROL_LABEL, "Radium Views");
    Check(api_->set_tooltip(heading, Text("Chromium Views")));
    tabs = Add(root, RADIUM_CONTROL_TABS);
    Check(api_->set_flex(tabs, 1));
    radium_handle controls = 0, list_page = 0;
    Check(api_->tab_add(tabs, Text("Controls"), &controls));
    Check(api_->tab_add(tabs, Text("Collection"), &list_page));
    auto scroll = Add(controls, RADIUM_CONTROL_SCROLL);
    Check(api_->set_flex(scroll, 1));
    Add(scroll, RADIUM_CONTROL_LABEL, "Name");
    name = Add(scroll, RADIUM_CONTROL_TEXTFIELD, "Radium");
    Check(api_->set_tooltip(name, Text("Profile name")));
    Check(api_->set_size(name, 240, 36));
    enabled = Add(scroll, RADIUM_CONTROL_CHECKBOX, "Editing enabled", 1);
    Add(scroll, RADIUM_CONTROL_LABEL, "Environment");
    const radium_string choices[] = {Text("Development"), Text("Staging"),
                                     Text("Production")};
    radium_control_options_v1 combo = {};
    combo.struct_size = sizeof(combo);
    combo.type = RADIUM_CONTROL_COMBOBOX;
    combo.items = choices;
    combo.item_count = 3;
    combo.accessible_name = Text("Environment");
    Check(api_->create(scroll, &combo, &environment));
    Add(scroll, RADIUM_CONTROL_LABEL, "Progress");
    slider = Add(scroll, RADIUM_CONTROL_SLIDER, "Progress", .4);
    Check(api_->set_size(slider, 240, 32));
    progress = Add(scroll, RADIUM_CONTROL_PROGRESS, "Progress", .4);
    percent = Add(scroll, RADIUM_CONTROL_LABEL, "40%");
    auto actions = Add(scroll, RADIUM_CONTROL_CONTAINER);
    Layout(actions, RADIUM_LAYOUT_HORIZONTAL);
    apply = Add(actions, RADIUM_CONTROL_BUTTON, "Apply");
    reset = Add(actions, RADIUM_CONTROL_BUTTON, "Reset");
    Check(api_->set_tooltip(apply, Text("Apply current settings")));

    auto list_actions = Add(list_page, RADIUM_CONTROL_CONTAINER);
    Layout(list_actions, RADIUM_LAYOUT_HORIZONTAL);
    add = Add(list_actions, RADIUM_CONTROL_BUTTON, "Add item");
    remove = Add(list_actions, RADIUM_CONTROL_BUTTON, "Remove last");
    list = Add(list_page, RADIUM_CONTROL_SCROLL);
    Check(api_->set_flex(list, 1));
    for (int i = 0; i < 16; ++i) {
      AddRow();
    }
    status = Add(root, RADIUM_CONTROL_LABEL, "Ready");
    Check(api_->on_event(root, &Event, this));
  }

  void Resize(radium_embed_rect_v1 pixels) {
    Check(api_->root_resize(root, pixels));
  }
  std::string Read(radium_handle id) const {
    uint32_t size = 0;
    Check(api_->copy_text(id, nullptr, 0, &size));
    std::vector<char> buffer(size);
    Check(api_->copy_text(id, buffer.data(), size, &size));
    return std::string(buffer.data(), size - 1);
  }
  radium_control_state_v1 State(radium_handle id) const {
    radium_control_state_v1 state = {};
    state.struct_size = sizeof(state);
    Check(api_->get_state(id, &state));
    return state;
  }
  radium_handle root = 0, tabs = 0, name = 0, enabled = 0, environment = 0;
  radium_handle slider = 0, progress = 0, percent = 0, apply = 0, reset = 0;
  radium_handle list = 0, add = 0, remove = 0, status = 0;
  std::vector<radium_handle> rows;

 private:
  radium_handle Add(radium_handle parent,
                    uint32_t type,
                    const std::string& text = {},
                    double value = 0) {
    radium_control_options_v1 options = {};
    options.struct_size = sizeof(options);
    options.type = type;
    options.text = Text(text);
    options.accessible_name = Text(text);
    options.value = value;
    radium_handle result = 0;
    const auto created = api_->create(parent, &options, &result);
    if (created != RADIUM_OK) {
      throw std::runtime_error("create type " + std::to_string(type) +
                               ": SDK status " + std::to_string(created));
    }
    return result;
  }
  void Layout(radium_handle id, uint32_t orientation) {
    const radium_layout_v1 layout = {sizeof(layout), orientation, 0, 8};
    Check(api_->set_layout(id, &layout));
  }
  void AddRow() {
    auto row = Add(list, RADIUM_CONTROL_CONTAINER);
    Layout(row, RADIUM_LAYOUT_HORIZONTAL);
    auto title =
        Add(row, RADIUM_CONTROL_LABEL, "Item " + std::to_string(++serial_));
    Check(api_->set_flex(title, 1));
    Add(row, RADIUM_CONTROL_CHECKBOX, "Selected");
    rows.push_back(row);
  }
  void SetEditing(bool value) {
    for (auto id : {name, environment, slider, apply}) {
      Check(api_->set_enabled(id, value ? 1 : 0));
    }
  }
  void Handle(const radium_control_event_v1& event) {
    if (event.control == slider) {
      Check(api_->set_value(progress, event.value));
      Check(api_->set_text(
          percent,
          Text(std::to_string(static_cast<int>(event.value * 100)) + "%")));
    } else if (event.control == enabled) {
      SetEditing(event.value != 0);
    } else if (event.control == apply ||
               (event.control == name &&
                event.type == RADIUM_EVENT_TEXT_ACCEPTED)) {
      Check(api_->set_text(
          status, Text("Applied: " + Read(name) + " / " + Read(environment))));
    } else if (event.control == reset) {
      Check(api_->set_text(name, Text("Radium")));
      Check(api_->set_value(environment, 0));
      Check(api_->set_value(enabled, 1));
      SetEditing(true);
      Check(api_->set_value(slider, .4));
      Check(api_->set_value(progress, .4));
      Check(api_->set_text(percent, Text("40%")));
      Check(api_->set_text(status, Text("Reset")));
    } else if (event.control == add && rows.size() < 100) {
      AddRow();
      Check(api_->set_text(status,
                           Text("Items: " + std::to_string(rows.size()))));
    } else if (event.control == remove && !rows.empty()) {
      Check(api_->destroy(rows.back()));
      rows.pop_back();
      Check(api_->set_text(status,
                           Text("Items: " + std::to_string(rows.size()))));
    } else if (event.type == RADIUM_EVENT_SELECTION_CHANGED) {
      Check(api_->set_text(status, Text("Environment: " + Read(environment))));
    }
  }
  static void RADIUM_CALL Event(void* data,
                                const radium_control_event_v1* event) {
    auto* self = static_cast<Gallery*>(data);
    try {
      self->Handle(*event);
    } catch (const std::exception& error) {
      std::fprintf(stderr, "Views event: %s\n", error.what());
    }
  }
  const radium_views_api_v1* api_;
  int serial_ = 0;
};
}  // namespace demo
#endif  // RADIUM_SAMPLES_VIEWS_DEMO_GALLERY_H_
