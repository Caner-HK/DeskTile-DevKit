# 权限

[文档首页](/) / [系统服务](/services/)

应用先在 `manifest.json` 的 `permissions` 中声明用途，再通过 SDK 检查和申请授权。权限由系统按包名管理，设置中的授权变化会影响后续调用。

<!-- page-outline -->
[[toc]]

## 声明与申请

例如需要联网的应用声明 `"permissions": ["network"]`。JavaScript 使用数字权限编号调用接口，网络的编号为 0。

```js
const state = DeskTile.permission(0);
if (state !== 1) {
  const request = DeskTile.requestPermission(0, "获取最新列车资讯");
  // request > 0：等待 onPermissionResult。
  // request === 0：已经获得授权，可以继续操作。
  // request < 0：申请未被接受，按错误码处理。
}

function onPermissionResult(request, permission, state) {
  if (permission === 0 && state === 1) {
    // 开始此前等待授权的网络操作。
  }
}
```

状态值为 0（未询问）、1（已授权）、2（已拒绝）。保存申请返回的请求 ID，在回调中核对请求与权限，处理用户拒绝后的页面状态。

## 选择权限

| 用途 | 清单标识 | 编号 |
| --- | --- | --- |
| 网络请求 | `network` | 0 |
| 应用私有存储 | `private-storage` | 1 |
| 读取用户文件 | `user-files.read` | 2 |
| 修改用户文件 | `user-files.write` | 3 |
| 蓝牙 | `bluetooth` | 4 |
| 发布通知 | `notifications` | 5 |
| 系统支持的后台执行 | `background` | 6 |
| 保持屏幕常亮 | `display.keep-awake` | 7 |
| 设备基本信息 | `device.basic-info` | 8 |
| 读取／修改日历 | `calendar.read` / `calendar.write` | 14 / 15 |
| 读取／修改待办 | `tasks.read` / `tasks.write` | 16 / 17 |
| 控制中心 | `control-center` | 18 |

私有存储为应用隐含能力。编号 9 至 13 对应系统管理能力，适用于系统信任范围内的应用。完整定义见[权限清单](/api-source/permissions.json)。

## 授权变化

每次服务调用都处理实际返回结果。用户撤销授权、应用停用或设备状态变化后，原来成功的操作也可能失败。将错误反馈到相关功能，并释放该功能持有的请求或订阅。

后台运行和通知分开申请：前者允许使用对应后台执行机制，后者允许发布提醒。下载等长任务的完整流程见[后台任务](tasks.md)。

## 控制中心

在应用清单中声明 `control-center` 并申请权限 18。授权后，应用会出现在「设置 → 个性化 → 控制中心」的可添加列表里。默认以应用名称显示一个候选项，由用户手动添加。

点击磁贴时，系统会打开或切回应用，再调用 JavaScript 的 `onControlCenter()` 或发送空载荷的 Native 事件 `DT_EVENT_CONTROL_CENTER`。应用应当兼顾首次启动和正在运行两种情况。计时器示例会重复上次倒计时，并保留正在运行的计时。

### 多个快捷操作

应用可在清单的可选字段 `control_center` 中声明 1 到 4 个操作。下例展示相关清单字段及对应的 JavaScript 回调。

~~~json
{
  "sdk": {"minimum":"1.1","target":"1.1"},
  "permissions": ["control-center"],
  "control_center": [
    {"id":"focus","name":{"zh-CN":"专注","zh-HK":"專注","en":"Focus"}},
    {"id":"rest","name":{"zh-CN":"休息","zh-HK":"休息","en":"Rest"}}
  ]
}
~~~

~~~javascript
function onControlCenter(actionId) {
    if (actionId === "focus") startFocus();
    if (actionId === "rest") startBreak();
}
~~~

同一应用内的操作标识要唯一，格式为 `[a-z][a-z0-9_-]{0,15}`。系统按应用标识和操作标识保存用户的选择。更新应用时保持操作标识稳定，调整顺序、翻译名称后仍可触发原来的动作。

名称可以是字符串，也可以用 `zh-CN`、`zh-HK`、`en` 或 `en-US` 提供翻译。英文键任选其一，每个名称占 1 到 31 个 UTF-8 字节。各操作共用应用图标和权限。用户授权后可逐项手动添加，控制中心共两页，每页五格。

原生应用收到 `DT_EVENT_CONTROL_CENTER` 时，按载荷长度读取操作标识的 ASCII 字节，末尾没有零字节。省略 `control_center` 时，原有应用继续收到空载荷或无参数回调。

倒计时等需要独占顶部手势的页面可用 `DeskTile.setBoolean(page, 64, true)` 暂停下拉，暂停或结束计时时传入 `false` 恢复。Native 应用使用根页面属性 `DT_PROPERTY_CONTROL_CENTER_BLOCKED`。此设置仅在该根页面显示时生效，与添加磁贴的授权相互独立。
