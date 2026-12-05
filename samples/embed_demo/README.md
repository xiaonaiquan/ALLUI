# Win32 / Qt 进程内嵌入 Demo

这个独立 CMake 工程只使用二进制 SDK 的 C 头文件、加载客户端和预编译沙箱静态库。
WebView 位于当前 EXE 的 HWND 下，宿主保留自己的窗口和消息循环；不是源码 GN provider，
也不是把业务 DLL 加载到另一个 radium.exe 的模式。

## 运行截图

公开开发包编译的 Win32 示例，点击 Run JS 后网页计数和窗口标题同步变化。
此图展示 WebView，顶部 Reload / Run JS 是宿主的 Win32 按钮；原生 Chromium 控件
另见 [views_demo](../views_demo/README.md)。

![WebView 的 Native JS count: 1 与宿主 JS: 1 标题](../../docs/images/webview-js.jpg)

## 编译运行

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -DRadiumBinary_DIR="D:/ALLUI-SDK/cmake"
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
.\build\Release\radium_embed_demo.exe --runtime D:\ALLUI-SDK\runtime --profile D:\ALLUI-Profiles\webview-demo
```

`win32.cc` 创建标准 Win32 窗口和原生按钮，初始化引擎，然后把 WebView 加入自己的客户区。
入口首先调用 `radium_embed_dispatch_v1`，识别同 EXE 的 Chromium 子进程；子进程不会
继续创建业务窗口。该调用必须早于自己的框架和窗口初始化，不能省略。
WM_SIZE 调整物理像素边界，WM_TIMER 驱动 SDK 队列，WM_CLOSE 先销毁 WebView，主循环退出后
关闭引擎。Run JS 改变网页并把返回值写入原生标题栏；默认页面离线可用。

`qt.cc` 使用 Qt 原生容器 HWND 和 QTimer。通过 `-DRADIUM_BUILD_QT_DEMO=ON` 和实际
`CMAKE_PREFIX_PATH` 启用；需要 Qt 6.5+ MSVC x64。编译后以 Runtime 目录、Profile 目录两个
绝对路径参数启动。Qt 的实际编译和交互必须单独验收，不能用 Win32 成功代替。

只支持 Release、`/MD`，不需要 Chromium/GN/depot_tools，也不重新链接引擎。
请保留整个 Runtime、对应辅助静态库和许可证，勿混用其他版本。
完整契约见 [应用开发流程](../../docs/development.md)及开发包根目录 README。

CTest 包含 C 结构布局、参数拒绝和真实 Runtime 测试。最后一项创建临时原生窗口，验证
导航、JS 返回 42、缩放、线程/句柄/URL 检查、回调重入、销毁时取消及关闭；使用 build
下独立 Profile。Qt 仍需单独安装并验证，不能用 Win32 测试代替。
