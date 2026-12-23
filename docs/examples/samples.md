# DeskTile 示例

[文档首页](/) / [应用开发](/guide/project.md) / [应用示例](/examples/index.md)

[下载 JavaScript 源码](/downloads/samples-js.zip) | [下载 Native C++ 源码](/downloads/samples-native.zip)

两个示例使用相同的应用栏、滚动列表和系统权限流程。进入任一项目目录运行 `desktile build .` 可构建安装包。Native 设备包需要配置 ESP32-S3 工具链。

## 同时预览两个项目

将源码 ZIP 解压到可写目录，再运行：

```sh
desktile preview ./samples-js --with-project ./samples-native
```

在 VS Code 中也可打开两个文件夹，执行「DeskTile DevKit: 本地交互预览」，选择启动项目，再勾选另一个项目。Native 本地预览需要 MSVC x64 工具链。

1. 计数一次并返回桌面。再次打开同一应用，核对计数是否保留。
2. 发送提醒并授权通知。向下拉通知横幅，打开完整面板，再点击通知返回发布它的应用。
3. 在应用中申请控制中心权限。退出应用，在「设置 → 个性化 → 控制中心」添加「计数一次」或「打开计数器」，再横滑到第二页点对应磁贴。应用关闭时也能通过磁贴启动并接收动作。
4. 从「所有应用」切换到另一个运行时，核对各自的计数独立保存。
