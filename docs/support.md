# 支持边界

本仓库是 ALLUI 开发包交付入口，引擎来自 Radium；公开 ABI 仍使用 `radium_*`。

| 项目 | v0.1.0-preview.1 |
| --- | --- |
| 平台 | Windows x64 Release，Win32 进程内嵌入 |
| 编译器 | 已验证 VS 2022 MSVC 19.44，x64 /MD |
| 原生 UI | 常用 Chromium Views 控件、BoxLayout、事件和状态 |
| 网页 | 完整 Chromium WebView、导航、隔离 JS 和 JSON 回调 |
| 分发 | 独立 SDK ZIP、SHA256、版本/来源元数据和包内文件清单 |
| 安全定位 | Chromium 142 开发预览，不是受维护安全基线的生产发行 |
| 体积 | Runtime 约 245.5 MiB；DLL 约 179.9 MiB；不是纯 Views 轻量版 |
| Qt | 原示例中可选分支保留，默认不启用，尚未验收，不要求安装 |

## 本版不承诺

- 纯 Views 无浏览器依赖的轻量 Runtime。
- macOS/Linux/Android 二进制；Views 本身可跨平台不等于已经交付全部平台适配。
- 全部 Chromium 控件、TreeView/TableView、菜单/复杂对话框及所有源码 SDK 服务的 C 封装。
- 任意 Chromium/MSVC/SDK 版本之间的长期 ABI 兼容。
- Debug CRT、MinGW、x86、ARM64、FreeLibrary 或进程内重启引擎。
- 生产安全升级、完整辅助技术体验、跨显示器 DPI 和第三方宿主全矩阵验收。
- Authenticode 签名。文件哈希只能核验下载完整性，不替代代码签名和漏洞维护。

开发包使用配套的 EXE 沙箱静态库、加载客户端和 DLL。不要混合版本，即使公开函数表
版本号相同，也不能据此认为所有私有 Chromium/CRT 布局完全兼容。

分发应用时保留 LICENSE、Chromium 和第三方许可证；媒体编解码能力和相关专利/授权要求
需按实际发行地区及用途另行评估。不要对公开预览版本作生产安全或完整许可合规保证。
