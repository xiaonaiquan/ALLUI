# 应用开发流程

## 工程结构

最小工程只需要自己的 `CMakeLists.txt` 和 `main.cc`，链接下载包提供的小型加载客户端：

```cmake
cmake_minimum_required(VERSION 3.21)
project(MyApp LANGUAGES CXX)
find_package(RadiumBinary CONFIG REQUIRED)
add_executable(my_app WIN32 main.cc)
target_compile_features(my_app PRIVATE cxx_std_17)
target_compile_definitions(my_app PRIVATE UNICODE _UNICODE NOMINMAX)
target_link_libraries(my_app PRIVATE Radium::EmbedClient)
```

配置时设置 `-DRadiumBinary_DIR=D:/ALLUI-SDK/cmake`，构建 `Release`。
不链接 Chromium C++ 对象、不暴露 STL 到 DLL 边界，也不需要导入一个很大的 DLL import lib。
加载客户端负责绝对路径加载和版本检查，沙箱静态库必须链接进宿主 EXE。
CMake 目标还会合并 Windows 10 兼容性 manifest，不能在手动接入时遗漏。

## 启动与关闭

1. 在 `WinMain/main` 最前面调用 `radium_embed_dispatch_v1`，早于业务窗口、COM 等初始化。
2. 返回 `child_exit_code >= 0` 时直接返回该值。这是 Chromium 子进程，不创建自己的业务窗口。
3. 主进程配置 DPI awareness，使用绝对 Runtime 和 Profile 路径调用 `radium_embed_open_v1`。
4. 原生控件调用 `radium_views_open_v1`，然后创建自己的 Win32 顶层窗口和 SDK 根节点。
5. 宿主维护正常消息循环，通常每 10ms 调用 `do_work`。定时器需加重入保护，Chromium 会运行嵌套消息泵。
6. `WM_SIZE` 更新 SDK 子区域尺寸；`WM_DPICHANGED` 按宿主 DPI 策略处理。
7. 关闭时先销毁 SDK 根节点/WebView，再销毁父 HWND；退出宿主循环后调用一次 `shutdown`。

所有操作与回调在初始化 UI 线程。禁止回调内递归 `do_work` 或 `shutdown`，不支持 FreeLibrary、
引擎热更新、shutdown 后重启，或与另一套已初始化 Chromium 混用。
窗口过程应单独记录 `WM_DESTROY`，不能假设嵌套消息泵始终保留外层的 `WM_QUIT`。
完整可编译版本见 `samples/views_demo/win32.cc`，不要只复制不完整的启动片段。

## 创建原生控件

打开函数表并创建根节点后，使用 C 数据结构和句柄，不传 `views::View*`：

```cpp
radium_control_options_v1 options = {};
options.struct_size = sizeof(options);
options.type = RADIUM_CONTROL_BUTTON;
options.text = {"Apply", 5};
radium_handle button = 0;
const auto result = views->create(root, &options, &button);
if (result != RADIUM_OK) {
  // Report the failure; do not continue with an invalid handle.
}
```

支持 container、label、button、textfield、checkbox、combobox、slider、progress、tabs、scroll。
`tab_add` 创建页签内容容器；不能单独删除 tab page，可删除整个 tabs。
scroll 自动创建内部容器，按视口宽度布局并纵向滚动。

## 布局与状态

- `set_layout` 设置 container/tab page/scroll 的横向或纵向 BoxLayout、间距和内边距。
- `set_flex` 分配多余空间，0 清除 flex；`set_size` 设置首选尺寸。
- 根节点 `root_create/root_resize` 坐标是父客户区物理像素；内部尺寸和 `get_bounds` 是 DIP。
- `set_text/copy_text` 操作 UTF-8；后者先 NULL/0 查询容量，再由调用方分配包含 NUL 的缓冲区。
- checkbox 值为 0/1；slider 0..1；progress 0..1 或 -1 不定进度；combo/tabs 为整数索引。
- `set_enabled/set_visible/set_tooltip/request_focus` 提供常用状态和交互能力。
- `get_state` 读取类型和状态；等宿主 pump 完成布局后再读取 `get_bounds`。

## 事件和生命周期

每个根节点用 `on_event(root, callback, userdata)` 注册一个回调，根据 control 句柄区分来源。
事件包含点击、文本变化/Enter、值变化、选择变化及页签变化。通过 setter 更新属性不产生
用户输入事件，方便双向绑定而不形成回调循环。

`radium_string` 是当前调用/回调期间有效的 UTF-8 借用跨度。需要保留时自行复制，尤其不能
把临时 `std::string` 的 data 保存到后续使用的 combobox items 数组。不要让异常穿过 C 回调。
userdata 至少保持到注销回调或根节点销毁返回。

回调中可以设置属性、创建或销毁控件；销毁立即使整棵子树句柄失效，SDK 在安全 UI 任务释放
视图和监听器。不能重复使用旧句柄。示例的 `gallery.h` 演示业务状态、布局和事件完整处理。

## WebView

使用原 `radium_embed_api_v1` 的 `view_create`、`view_load_url`、`view_on_navigation`、
`view_execute_js`、`view_reload` 和 `view_destroy`。JS 在隔离世界执行，可操作 DOM，
返回 JSON；接受的请求在销毁/导航/失败或超时后返回 CANCELLED 一次。
URL 只支持 HTTP(S)、data、about:blank，不自动授予文件、证书例外或设备权限。

Windows 沙箱要求 renderer/GPU 重新执行同一个宿主 EXE，SDK 自动转发 Runtime 路径；
不要改成另一个 `runtime/radium.exe`，不要用 no-sandbox/single-process 绕开接入要求。

## 日常开发与验收

修改应用源码 → 仅构建自己的 Release EXE → 跑 CTest → 实际检查输入、布局、下拉菜单、
窗口缩放和关闭 → 固定 SDK 版本及来源 → 部署完整 Runtime 和许可证。
更换 SDK 版本或编译器时重新编译宿主并回归，不假定跨任意版本 ABI 稳定。
