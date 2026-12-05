# 首版发布前本地验证记录

日期：2026-12-05。引擎及 C API 来源固定为 `sdk-release.json` 中的 Radium 提交。
本次不重编 Chromium；复用此前实际构建、验收过的 Windows x64 开发包，新增交付文档和工具。

| 检查 | 结果 |
| --- | --- |
| 原始 SDK 48 文件大小和 SHA256 | 通过 |
| 制包、校验、固定版本下载、拒绝覆盖、拒绝路径穿越/重复/链接 | 工具测试通过 |
| 发布器默认草稿、上传校验后才发布、拒绝覆盖已有 Release | Mock 测试通过，不以此代替实际远端发布 |
| Python 工具测试 | 9/9 通过 |
| 从 ZIP 校验后解压安装 | 通过 |
| 解压包内 Views 示例独立 MSVC/CMake 编译 | 通过，未使用 Chromium 源码、GN 或引擎对象文件 |
| 解压包内 WebView 示例独立 MSVC/CMake 编译 | 通过 |
| Views CTest | 2 项各连续执行三次，全部通过，含真实输入、回调和生命周期 |
| WebView CTest | 4 项各连续执行三次，全部通过，含 HWND、键盘、JS、取消和关闭 |

此前 GUI 验收覆盖原生控件两页、输入/Apply、下拉菜单、滑块/进度条联动、启用切换、
新增/滚动和关闭；Qt、跨平台、跨显示器 DPI、完整辅助技术和生产安全升级不在完成声明内。

这份记录是公开发布前的本地验证，不把 Release 发布、上传或公网重新下载当作已完成。
远端附件存在性以 GitHub Release 为准；发布后需按[维护流程](release-process.md)复验公开下载。
`Release verification` 工作流核对下载、清单和示例编译，其非 GUI 测试不替代实际界面验收。

## 2026-12-05 公开发布验证

- [v0.1.0-preview.1](https://github.com/xiaonaiquan/ALLUI/releases/tag/v0.1.0-preview.1) 已公开，
  状态为 prerelease，不是 draft；三个附件均为 uploaded。
- 开发包 ZIP：132,119,155 字节，约 126 MiB；另有同名 SHA256 和 `release-info.json`。
- ZIP SHA256：`7b1e09186494482304d33abd0de4b13efff02bffd008604ec49b0dc2d65cc0cf`，
  GitHub 资产 digest、本地上传源及公开下载侧校验一致。
- 通过不携带 GitHub Token 的公开下载链接重新安装成功；63 项包内清单全部验证通过。
- 独立下载的 `release-info.json` 与仓库版本配置一致，来源仍为 Radium `a54703c...`。
- 在本机使用公开下载包内的两个示例重新配置和编译，通过；Views 2 项、WebView 4 项
  CTest 各连续执行三次，全部通过，包括真实原生输入、JS 和销毁回归，未重编 Chromium。
- [GitHub Actions 发布验证](https://github.com/xiaonaiquan/ALLUI/actions/runs/47530272856)
  通过：在 Windows runner 下载、核验、构建两个示例并运行非 GUI ABI/参数测试。

首版附件及 Tag 保持不可变。维护分支另外修正发布脚本在公开后仍显示草稿 URL 的问题，
改为重新读取正式版本地址并确认公开状态；该维护修正没有替换首版附件。
