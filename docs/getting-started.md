# 下载、编译、运行和部署

## 1. 准备环境

- Windows x64，已验证环境为 Windows 11、VS 2022 MSVC 19.44、Windows SDK 10.0.26100。
- VS Installer 中安装“使用 C++ 的桌面开发”，包含 MSVC x64 和 Windows SDK。
- CMake 3.21+。脚本工具使用 Python 3.11+；手动下载和 CMake 接入不需要 Python。
- 应用使用 x64 Release、`/MD` CRT。Debug CRT、MinGW 和 x86/ARM64 不在当前支持范围。
- 最终用户不需要安装 VS 或 CMake，但需要匹配的 VC++ x64 Redistributable。

不需要 depot_tools、GN、Chromium 源码、Qt 或系统 Chrome。

## 2. 下载并核验

从 [Releases](https://github.com/xiaonaiquan/ALLUI/releases) 进入明确的版本页，下载开发包 ZIP
和同名 `.zip.sha256`。不要下载 GitHub 的 Source code 代替 SDK。

脚本方式，位于本仓库根目录执行：

```powershell
python tools/sdk.py download --version v0.1.0-preview.1 --destination D:\ALLUI-SDK
```

脚本使用固定版本链接，不把 prerelease 错当成 GitHub `/latest`；先验证 ZIP 哈希，
再验证每个文件的大小和哈希，拒绝路径穿越、重复文件及链接，最后放入新目录。
失败时不会把半成品目录当作已安装 SDK。网络需要代理时，可为当前终端配置
`HTTPS_PROXY`，不需要关闭 HTTPS 证书校验。

手动方式：

```powershell
$zip = '.\ALLUI-SDK-v0.1.0-preview.1-windows-x64.zip'
$expected = ((Get-Content "$zip.sha256" -Raw).Trim() -split '\s+')[0]
$actual = (Get-FileHash -LiteralPath $zip -Algorithm SHA256).Hash
if ($actual -ne $expected) { throw 'SDK checksum mismatch' }
if (Test-Path D:\ALLUI-SDK) { throw 'Choose a new SDK directory' }
Expand-Archive -LiteralPath $zip -DestinationPath D:\ALLUI-SDK
python tools/sdk.py verify --sdk D:\ALLUI-SDK
```

解压后应直接出现 `D:\ALLUI-SDK\include`、`lib`、`client`、`cmake`、`runtime`、`samples`、
`licenses` 和 `release-info.json`，无需把源码 checkout 复制进去。

包内也附带 `tools/` 与工具测试。如需直接在已安装 SDK 中运行 Python 工具测试，使用
`python -B -m unittest discover -s tests -v`，避免生成未列入完整性清单的 `__pycache__`。
构建、测试产物和 Profile 应放在 SDK 之外；`verify` 会拒绝未列入清单的额外文件。

## 3. 原生控件示例

以下命令在 ALLUI 仓库根目录执行，仓库与 SDK 安装目录分开。
如果只下载了开发包，先把 `samples/views_demo` 复制到自己的项目目录，再将 `-S` 改为该目录。
不要直接在 SDK 安装目录生成 build，以免完整性检查发现额外文件。

```powershell
cmake -S samples/views_demo -B build-views -G "Visual Studio 17 2022" -A x64 -DRadiumBinary_DIR=D:/ALLUI-SDK/cmake
cmake --build build-views --config Release
.\build-views\Release\radium_views_demo.exe --runtime D:\ALLUI-SDK\runtime --profile D:\ALLUI-Profiles\views-demo
ctest --test-dir build-views -C Release --output-on-failure
```

Controls 页测试输入、Apply/Reset、启用切换、下拉菜单、滑块和进度条联动。
Collection 页测试动态新增/删除和滚动。客户区全部使用 Chromium Views，不是网页。

![原生控件示例实际运行效果](images/views-controls.jpg)

更多状态见 [原生示例截图](../samples/views_demo/README.md#运行截图)。

## 4. WebView 示例

```powershell
cmake -S samples/embed_demo -B build-webview -G "Visual Studio 17 2022" -A x64 -DRadiumBinary_DIR=D:/ALLUI-SDK/cmake
cmake --build build-webview --config Release
.\build-webview\Release\radium_embed_demo.exe --runtime D:\ALLUI-SDK\runtime --profile D:\ALLUI-Profiles\webview-demo
ctest --test-dir build-webview -C Release --output-on-failure
```

默认离线网页不需要外网；Run JS 更新网页和窗口标题，Reload 重置页面。
可加 `--url https://example.com/`。Qt 示例默认关闭，本版不要求也不宣称已验证 Qt。

![点击 Run JS 后的 WebView 和宿主标题](images/webview-js.jpg)

## 5. 接入自己的应用

参考[应用开发流程](development.md)。把示例当作自己的普通 CMake 工程即可；每次修改业务
只重新编译自己的 EXE，不重建 `radium.dll`。库、头文件、客户端和 Runtime 必须来自同一版本。

## 6. 部署和升级

运行机器部署自己的 EXE、完整 `runtime/`、VC++ 运行环境及许可证。Profile 存到用户可写目录，
不要存入只读安装目录。不要只复制一个 `radium.dll`：资源、ICU、图形库、manifest 都有依赖。
`lib/`、`client/`、`include/`、`cmake/` 只在开发阶段使用，不要求最终用户携带。

升级时下载到新的 SDK 目录，重新配置并编译宿主，运行测试后再切换部署；保留旧版本方便回滚。
不要在进程运行期间替换 DLL，不要用另一版本的沙箱静态库搭配当前 Runtime。
文件 SHA256 提供完整性核验，不等于 Authenticode 签名或生产安全认证。

## 常见问题

- `Radium::EmbedClient` 不存在：`RadiumBinary_DIR` 必须指向已下载开发包的 `cmake/`，不是仓库的 `include/`。
- “并行配置不正确”：确认完整复制 Runtime 和所有版本 manifest，没有拆开或改名程序集文件。
- DLL 无法覆盖：先正常退出自己启动的 Demo，不能在 DLL 仍被加载时覆盖。
- 空白、输入失败或额外业务窗口：检查入口是否优先调用子进程 dispatcher、是否定时 pump、EXE manifest 是否通过 CMake 合并。
- Runtime 很大：当前是完整引擎，不是纯控件轻量版；拆分 DLL 不会自动减少引擎总大小。
