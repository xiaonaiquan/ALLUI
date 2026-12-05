# 维护者发布流程

本仓库维护二进制交付，不在这里重新编译 Chromium。应用开发者只需[接入指南](getting-started.md)。
版本由 Git Tag、GitHub Release 附件、`sdk-release.json` 和包内元数据共同标识。

## 1. 准备引擎开发包

在 [Radium 源码仓库](https://github.com/xiaonaiquan/radium2)固定提交和构建配置，先完成
Windows x64 Release 引擎及 native COFF 沙箱辅助库构建。首版固定提交见 `sdk-release.json`。
实际构建目录由维护者管理，不要求下游使用同一绝对路径。

```powershell
# 在带当前 Radium 补丁的 Chromium src 中，使用独立、已配置的输出目录。
autoninja -C out/YourOutput radium radium/sdk/binary:native_sandbox -j 8
python3 radium/sdk/binary/tools/package.py --runtime out/YourOutput --sandbox-library out/YourOutput/win_clang_embed_x64/obj/radium/sdk/binary/radium_embed_sandbox.lib --rust-library out/YourOutput/win_clang_embed_x64/obj/radium/sdk/binary/libradium_ssdk_sbinary_cnative_urust_usupport.lib --destination D:/RadiumExport-NewVersion --pe-reader "C:/Program Files/Microsoft Visual Studio/2022/Professional/VC/Tools/MSVC/14.44.35207/bin/Hostx64/x64/dumpbin.exe"
```

使用本地 VS 工具链的维护环境可能需要当前终端设置 `DEPOT_TOOLS_WIN_TOOLCHAIN=0`。
不要在脏的 Chromium checkout 执行旧 reset/sync/patch hooks；不要覆盖已验收的输出/开发包。
本轮现成的上游输入为 `D:\RadiumBinarySDK-Views-v1`，不能把用户 Profile、PDB 或源码树混进去。

## 2. 更新版本和来源

修改 `sdk-release.json` 的 SemVer、完整来源提交、基线和支持状态；为新版本创建
`docs/releases/<version>.md`，更新 README 下载链接和示例说明。
从同版上游 SDK 同步 `include/` 及两个示例的实现，保留各自许可证。
已有公开版本不覆盖、不移动 Tag；修错发布新的 preview/patch 版本。

首版是 `v0.1.0-preview.1`，必须标记 prerelease。公开 C 表版本仍为 1，不能把包的 SemVer
等同于任意引擎之间 ABI 兼容；宿主、辅助库、客户端和 Runtime 须来自同包。

## 3. 制作附件并检查

在 ALLUI 根目录执行；`--output` 选新目录，脚本拒绝覆盖已有附件：

```powershell
python -B -m unittest discover -s tests -v
python tools/sdk.py pack --sdk D:\RadiumBinarySDK-Views-v1 --output dist --version v0.1.0-preview.1
python tools/sdk.py download --version v0.1.0-preview.1 --archive dist/ALLUI-SDK-v0.1.0-preview.1-windows-x64.zip --checksum dist/ALLUI-SDK-v0.1.0-preview.1-windows-x64.zip.sha256 --destination D:\ALLUI-LocalCheck
python tools/sdk.py verify --sdk D:\ALLUI-LocalCheck
```

制包前验证上游 48 文件清单及完整开发/许可证输入，拒绝额外文件；公开头文件快照须一致。
新增中文文档、ALLUI README、工具及测试、版本元数据和覆盖全部交付文件的 `package-manifest.json`。
ZIP 使用固定条目元数据，同输入可重现；SHA256 针对 ZIP，内部清单逐项验证内容。
开发包不含用户 Profile、密码、令牌、构建缓存和调试符号。

## 4. 包外编译、运行验收

用新解压包配置并构建两个示例，各运行 CTest 三次，再做实际 GUI 验收：

```powershell
cmake -S samples/views_demo -B build-views -G "Visual Studio 17 2022" -A x64 -DRadiumBinary_DIR=D:/ALLUI-LocalCheck/cmake
cmake --build build-views --config Release
ctest --test-dir build-views -C Release --output-on-failure --repeat until-fail:3
cmake -S samples/embed_demo -B build-webview -G "Visual Studio 17 2022" -A x64 -DRadiumBinary_DIR=D:/ALLUI-LocalCheck/cmake
cmake --build build-webview --config Release
ctest --test-dir build-webview -C Release --output-on-failure --repeat until-fail:3
```

GUI 核对原生输入、按钮/checkbox/slider 联动、下拉菜单、动态列表、滚动、布局/关闭，
以及 WebView 导航、键盘、JS、Reload；使用独立 Profile，不依赖已登录用户数据。
把实际结果与未测范围写入发行说明，不能把静态校验当作真实运行验收。

## 5. 推送仓库与 Tag

```powershell
git add README.md LICENSE .gitignore .gitattributes sdk-release.json include samples docs tools tests .github
git commit -m "Publish ALLUI Windows SDK preview"
git push origin main
git tag -a v0.1.0-preview.1 -m "ALLUI SDK v0.1.0-preview.1"
git push origin v0.1.0-preview.1
```

Git 只负责源文件和版本 Tag；大体积 ZIP/DLL 不入 Git。SSH Git 权限不能代替 GitHub Release API 权限。

## 6. 创建 Release

安装官方 GitHub CLI，并由维护者自行完成登录，不把 Token 写进脚本或文档：

```powershell
gh auth login --hostname github.com --web
python tools/publish.py --version v0.1.0-preview.1 --assets dist
```

脚本验证本地附件、权限和远端 Tag，创建 **draft prerelease**，上传以下三个附件并核对大小：

1. `ALLUI-SDK-v0.1.0-preview.1-windows-x64.zip`
2. `ALLUI-SDK-v0.1.0-preview.1-windows-x64.zip.sha256`
3. `release-info.json`

审阅草稿后可通过 `gh release edit v0.1.0-preview.1 --repo xiaonaiquan/ALLUI --draft=false --prerelease` 发布。
若已完成全部审核，可在首次脚本调用加 `--publish`，脚本仍先创建并核对草稿，再公开。
失败时先查看草稿，不重复创建、不自动删除已有版本；不要上传凭据或本地 Profile。
使用受限 Token 时需有该仓库 Contents write，经典 OAuth/Token 由维护者按实际权限策略配置。

## 7. 从公开链接重新下载

```powershell
python tools/sdk.py download --version v0.1.0-preview.1 --destination D:\ALLUI-PublicDownloadCheck
python tools/sdk.py verify --sdk D:\ALLUI-PublicDownloadCheck
```

最终必须从公开下载的包再次配置/构建两个示例并运行测试，不能只验证本地上传源。
`Release verification` 工作流还会在发布后验证下载、清单和示例编译；CI 的 ABI/参数测试
不替代本机图形界面验收。发现附件错误不要静默覆盖已公开版本，撤回状态并发布下一版本。
