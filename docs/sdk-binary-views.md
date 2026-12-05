# 原生 Views 接口说明入口

本文件保留上游示例使用的文档路径。ALLUI 的完整开发说明已统一到
[应用开发流程](development.md)，接口快照在 `include/radium_views.h`。

创建顺序为 `radium_embed_open_v1` → `radium_views_open_v1` → `root_create` → `create`。
支持常用原生控件、布局、状态、焦点及事件；根节点接收物理像素，内部布局使用 DIP。
宿主定时驱动消息泵并保护定时器重入，父窗口关闭前销毁根节点，循环结束后关闭引擎。

上游示例中的 `D:\RadiumBinarySDK-Views-v1` 是原验证机器的 SDK 位置，不是固定安装要求。
在本发行包中按[接入指南](getting-started.md)使用自己的路径，例如 `D:\ALLUI-SDK`。
公开符号仍为 `radium_*`，不要自行改名或混入其他版本的库。
