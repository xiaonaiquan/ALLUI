# 原生 Chromium Views 二进制示例

这个独立 Win32 EXE 的客户区由 Chromium Views 绘制，不使用 HTML、WebUI 或 Qt。
宿主只负责系统标题栏、客户区尺寸和消息循环；所有示例控件均通过 `radium_views.h` 创建。
只需二进制开发包、VS 2022 C++ 和 CMake，不需要 Chromium 源码或 GN。

## 运行截图

来自 `v0.1.0-preview.1` 公开包的实际运行窗口。

Controls 页包含原生输入、checkbox、combobox、slider、progress 和按钮：

![原生控件示例的 Controls 页](../../docs/images/views-controls.jpg)

展开 Environment 的原生下拉菜单：

![Chromium Views Combobox 菜单](../../docs/images/views-combobox.jpg)

Collection 页动态新增第 17 项并滚动到底部：

![Collection 页的原生滚动列表](../../docs/images/views-collection.jpg)

## 编译运行

把本目录复制到自己的项目位置，使用包含 Views 接口的新开发包：

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -DRadiumBinary_DIR="D:/ALLUI-SDK/cmake"
cmake --build build --config Release
.\build\Release\radium_views_demo.exe --runtime D:\ALLUI-SDK\runtime --profile "D:\ALLUI-Profiles\views-demo"
ctest --test-dir build -C Release --output-on-failure
```

只修改示例时，只需重新编译自己的 EXE，不重新编译引擎。
本例不是 `out/radium.exe --radium-sample-views-app`，也不是旧的 `embed_demo`。

## 文件与流程

- `win32.cc`：入口优先分流 Chromium 子进程，再初始化引擎、打开 Views 函数表、创建宿主窗口。
- `gallery.h`：只使用公开 C 接口构建控件树，处理回调，保存业务句柄。
- `tests/abi.c`：用 C 编译器检查结构大小，保证原 WebView ABI 没有变化。
- `tests/runtime.cc`：真实初始化、布局、输入和生命周期回归，不用网页模拟控件。

创建顺序：`radium_embed_open_v1` → `radium_views_open_v1` → `root_create(HWND)` →
`create(root, options)`。宿主每 10ms 调用 `do_work`，`WM_SIZE` 调用 `root_resize`。
父窗口销毁前调用 `root_destroy`，消息循环退出后调用 `shutdown`。不能卸载引擎 DLL。

## 验收

1. Controls 页中修改 Name，点击 Apply 或按 Enter，底部显示当前 Name 和 Environment。
2. 取消 Editing enabled，文本框、下拉框、滑块和 Apply 禁用；重新勾选恢复。
3. 拖动 Progress 滑块，原生进度条和百分比同步变化。Reset 恢复初始值。
4. 下拉菜单可选 Development、Staging、Production，键盘上下方向键也可切换。
5. Collection 页显示可滚动列表；Add item / Remove last 动态创建和销毁控件树。
6. 缩放到较窄窗口，文本框跟随可用宽度；较矮窗口通过 ScrollView 访问内容。
7. Tab 导航、鼠标输入、窗口最大化/还原和关闭应正常，不出现额外业务窗口。

API 的线程、借用字符串、回调销毁、DIP 与像素边界见仓库
[应用开发流程](../../docs/development.md)。首批覆盖常用控件，不声称封装了所有 Chromium 控件；
底层框架具备跨平台设计，但当前二进制只验证 Windows x64。
