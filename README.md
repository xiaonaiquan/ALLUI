# ALLUI Windows SDK

面向 Win32 桌面应用的二进制开发包：通过纯 C 接口，在自己的 EXE 中创建真正的
Chromium Views 原生控件或嵌入 WebView。应用开发者不需要下载或编译 Chromium。

**当前版本：`v0.1.0-preview.1`，Windows x64 Release 开发预览。**
这是包含完整 Chromium Runtime 的版本，不是纯 Views 轻量版；Runtime 约 245.5 MiB，
其中 `radium.dll` 约 179.9 MiB。Chromium 142 基线尚未升级到受维护版本，不能当作
已完成安全维护的生产发行。纯 Views 轻量版和跨平台二进制属于后续阶段。

## 下载开发包

- [版本与更新记录](https://github.com/xiaonaiquan/ALLUI/releases)
- [v0.1.0-preview.1 开发包 ZIP](https://github.com/xiaonaiquan/ALLUI/releases/download/v0.1.0-preview.1/ALLUI-SDK-v0.1.0-preview.1-windows-x64.zip)
- [ZIP 的 SHA256](https://github.com/xiaonaiquan/ALLUI/releases/download/v0.1.0-preview.1/ALLUI-SDK-v0.1.0-preview.1-windows-x64.zip.sha256)
- [版本元数据](https://github.com/xiaonaiquan/ALLUI/releases/download/v0.1.0-preview.1/release-info.json)

请下载名称为 `ALLUI-SDK-...-windows-x64.zip` 的附件。
**GitHub 自动生成的 Source code ZIP/TAR 不是二进制开发包，不包含 Runtime 和辅助库。**
仓库本身只保留文档、公开头文件快照、示例及发布工具，不向 Git 历史提交大体积 DLL。

有 Python 3.11+ 时，可下载指定版本、验证 SHA256 和包内清单后安装：

```powershell
git clone git@github.com-work:xiaonaiquan/ALLUI.git
cd ALLUI
python tools/sdk.py download --version v0.1.0-preview.1 --destination D:\ALLUI-SDK
```

安装目录必须是新目录；脚本不覆盖旧 SDK，方便保留版本和回滚。
也可以从上述链接手动下载，按[接入指南](docs/getting-started.md)校验并解压。

## 编译并运行第一个示例

安装 VS 2022 的 C++ 桌面开发组件、Windows SDK 和 CMake；使用 x64 Release 配置。
普通应用开发只编译示例 EXE，不编译引擎。以下在本仓库根目录执行；只有开发包时，
先把示例复制到自己的项目目录，不在 SDK 安装目录生成构建产物：

```powershell
cmake -S samples/views_demo -B build-views -G "Visual Studio 17 2022" -A x64 -DRadiumBinary_DIR=D:/ALLUI-SDK/cmake
cmake --build build-views --config Release
.\build-views\Release\radium_views_demo.exe --runtime D:\ALLUI-SDK\runtime --profile D:\ALLUI-Profiles\views-demo
ctest --test-dir build-views -C Release --output-on-failure
```

客户区的按钮、输入框、复选框、下拉框、滑块、进度条、页签及滚动列表均为真实 Views 控件，
不使用 HTML 或 Qt 来模拟。`samples/embed_demo` 另外展示 WebView 导航与 JS。
所有公开符号仍为 `radium_*`，CMake 目标仍为 `Radium::EmbedClient`；ALLUI 是交付仓库名称，
没有把底层 ABI 随意更名。

## 开发文档

| 文档 | 内容 |
| --- | --- |
| [接入指南](docs/getting-started.md) | 下载、校验、环境、编译、运行、部署 |
| [应用开发流程](docs/development.md) | 创建工程、原生控件、回调、布局、WebView、生命周期 |
| [支持边界](docs/support.md) | 平台、体积、版本兼容、安全和未完成能力 |
| [维护者发布流程](docs/release-process.md) | 引擎来源、制作开发包、测试、Tag、Release、下载复验 |
| [首版发行说明](docs/releases/v0.1.0-preview.1.md) | 版本、能力、验证结果与已知限制 |
| [本地验证记录](docs/validation.md) | 发布前制包与包外编译、运行验证 |

## 目录

```text
include/             公开 C 头文件快照，不含 Chromium 头文件
samples/views_demo/  独立原生控件示例及 C/运行测试
samples/embed_demo/  独立 WebView 示例及测试，Qt 分支可选且未验收
tools/               制包、校验、下载及 Release 发布工具
docs/                中文接入、开发、支持和发布文档
sdk-release.json     本版平台、ABI、引擎基线及来源提交
```

开发包还包含 `runtime/`、`lib/`、`client/`、`cmake/`、许可证和完整文件清单。
引擎源码和构建维护位于 [Radium 仓库](https://github.com/xiaonaiquan/radium2)。
许可证见 [LICENSE](LICENSE)；二进制包随附 Chromium 及第三方许可证。
