# Permissions

[Documentation home](/en/) / [System services](/en/services/)

Declare purposes in manifest `permissions`, then check and request access through the SDK. System settings manage authorization by package identity and affect later calls.

<!-- page-outline -->
[[toc]]

## Request access

For networking, declare `"permissions": ["network"]`. Its numeric ID is 0:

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

States are 0 (not asked), 1 (allowed) and 2 (denied). A positive request ID means wait for `onPermissionResult`; zero means already authorized; a negative result means the request was rejected. Match the callback's request ID and permission and handle refusal in the relevant feature.

## Permission identifiers

| Purpose | Manifest name | ID |
| --- | --- | --- |
| Network | `network` | 0 |
| Private storage | `private-storage` | 1 |
| Read user files | `user-files.read` | 2 |
| Modify user files | `user-files.write` | 3 |
| Bluetooth | `bluetooth` | 4 |
| Notifications | `notifications` | 5 |
| Supported background work | `background` | 6 |
| Keep display awake | `display.keep-awake` | 7 |
| Basic device information | `device.basic-info` | 8 |
| Calendar read/write | `calendar.read`, `calendar.write` | 14, 15 |
| Tasks read/write | `tasks.read`, `tasks.write` | 16, 17 |
| Control center | `control-center` | 18 |

Private storage is implicit application capability. IDs 9–13 are system-management capabilities for system-trusted applications. See the [complete definitions](/api-source/permissions.json).

## Revocation and failures

Check every call's actual result. Revocation, application disabling and device-state changes can invalidate previous successes. Release requests/subscriptions and show the result in the affected feature. Background and notification permissions are separate; see [tasks](tasks.md).

## Control center

Declare `control-center` in the manifest and request permission 18. By default each authorized app appears once in **Settings → Personalization → Control center**. Users choose which tiles to add. On tap the system activates the app before delivering `onControlCenter()` or the native event `DT_EVENT_CONTROL_CENTER` with an empty payload. Handle both cold launch and an existing session. See the Timer sample.

### Multiple actions

Declare one to four actions in the optional `control_center` array. This example shows the relevant manifest fields and the corresponding JavaScript handler.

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

Use a unique, stable ID matching `[a-z][a-z0-9_-]{0,15}` per action. The system remembers the package ID and action ID together. Reordering the array or translating labels keeps each tile bound to its action. A label is a string or a translation map with `zh-CN`, `zh-HK` and either `en` or `en-US`. Each label takes 1–31 UTF-8 bytes. The actions share the application icon and permission. Granting permission makes the actions available for manual selection. Users can add up to ten tiles, five per page.

Native applications receive `DT_EVENT_CONTROL_CENTER` with the ASCII bytes of the selected ID. Use the payload length, as the ID has no trailing zero. With the field omitted, legacy apps receive their original empty payload or zero JavaScript arguments.

The Timer sample reserves the top edge during a countdown with `DeskTile.setBoolean(page, 64, true)`. Use `false` when paused or finished. Native apps set `DT_PROPERTY_CONTROL_CENTER_BLOCKED` on the root page. Only the presented page controls the gesture. Tile registration permission is independent.
