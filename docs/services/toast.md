# Toast 提示

[文档首页](/) / [系统服务](/services/)

[系统服务](index.md)

从 SDK 1.1 开始，前台应用可以在屏幕右下角短暂显示一条消息，并提供一个可选操作。适用于保存结果、撤销或重试。需要后台提醒时，请使用[通知](notifications.md)。显示 Toast 无需申请通知权限。

<!-- page-outline -->
[[toc]]

## 显示与打断

换页时，Toast 继续显示，计时也会继续。弹窗或菜单打断纯提示时，系统会在遮挡结束后接着显示剩余时长。只有左侧图标的提示也按纯提示处理。带操作按钮的提示被打断时会收起，尚未执行的操作返回 `action: false`。

需要跨页处理操作时，请在应用级 `onRequestComplete` 中核对请求 ID。离开页面时，路由会解除该页的回调。应用退出后，带操作的提示随应用关闭，纯提示可以显示到期。主动调用 `DeskTile.cancelRequest(id)` 可撤回这两种提示。

## 运行示例

[下载 Toast 测试应用源码](/downloads/toast-js.zip)。解压后进入 toast-js 目录，运行以下命令。

    desktile preview .
    desktile build .

示例包含八种样式。点击右侧按钮或等待提示消失，应用顶部会显示操作结果。示例中的删除和撤销只演示回调。

## JavaScript

在 `onRequestComplete` 中匹配 `showToast` 返回的请求 ID，处理用户点击操作按钮的结果。

~~~js
let pending = 0;
function deleted() {
    pending = DeskTile.showToast("已删除一条便笺", {
        leading: "delete", label: "撤销"
    });
}

function onRequestComplete(id, result, payload) {
    if (id !== pending || id <= 0) return;
    pending = 0;
    if (result === 0 && DeskTile.platformResult(payload).action) {
        restoreNote();
    }
}
~~~

将 restoreNote 替换为应用的恢复操作。返回正数表示请求已受理，负数表示请求失败。新提示受理后会直接替换当前提示。若用户尚未点击操作按钮，上一条请求的完成结果为 `action: false`。上一条请求仍在等待完成回调时，新请求可能返回 `DT_ERR_BUSY`。需要撤回自己的请求时调用 DeskTile.cancelRequest(id)。

## 图标与操作

| 字段 | 说明 |
| --- | --- |
| message | 必填，最多 256 个 UTF-8 字节。最多显示两行，超出部分以省略号收尾。 |
| leading | 可选。省略时左侧显示主色竖线。自定义图标大小为 28 × 28。 |
| label | 文字按钮，最多 48 个 UTF-8 字节。 |
| icon | 图标按钮。自定义图标大小为 24 × 24。 |

右侧的 label 和 icon 任选其一，或同时省略。正文和按钮文字应包含可见字符，换行由系统处理。仅右侧操作按钮会返回 action 为 true。单行显示 3 秒，双行或带操作时显示 5 秒。

两侧图标都支持 check、close、refresh、open、delete、copy、settings、save、info 或应用包内的 .dti 相对路径。路径最多 127 个 UTF-8 字节。支持 DTI1 主题蒙版、RGB565 和带蒙版的 RGB565，建议使用主题蒙版跟随系统配色。

~~~js
DeskTile.showToast("已保存");
~~~

~~~js
DeskTile.showToast("日程已更新", {
    leading: "assets/desktopcalendar.dti", icon: "assets/refresh.dti"
});
~~~

## Native C++

~~~cpp
#include <desktile/toast.hpp>

dt_result showFeedback(desktile::sdk::Host host, dt_request_id &id) {
    desktile::sdk::Toast toast(host);
    return toast.withLabel("已删除一条便笺", "撤销", id, "delete");
}
~~~

也可调用 toast.show 或 toast.withIcon。匹配请求 ID 并检查完成结果后，从回调的 JSON 中读取 action 布尔值。[查看头文件](/api-source/include/toast.hpp)

## 版本要求

依赖 Toast 的应用应在 manifest.json 中将 sdk.minimum 和 sdk.target 设为 1.1。兼容旧设备的 JavaScript 应用可先检查 typeof DeskTile.showToast 是否为 "function"，再决定是否调用。SDK 1.0 设备可以使用页面内的文字反馈。
