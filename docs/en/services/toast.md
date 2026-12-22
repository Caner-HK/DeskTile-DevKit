# Toast

[Documentation home](/en/) / [System services](/en/services/)

[System services](index.md)

SDK 1.1 adds Toast support. Set both `sdk.minimum` and `sdk.target` to 1.1 for apps that require this API. When supporting older firmware, check whether DeskTile.showToast is a function before calling it.

[Download the Toast example](/downloads/toast-js.zip). Extract it and run `desktile preview .` in the toast-js folder. Try each of the eight rows and watch the status text after pressing an action or waiting for dismissal. The example simulates deletion and undo.

Use a Toast for brief feedback in the foreground. It uses the existing
`platform_request` operation `toast.show` (schema 1). A Toast needs no
notification permission. For reminders and background delivery, use
[local notifications](notifications.md).

<!-- page-outline -->
[[toc]]

## Lifetime

The system keeps a Toast on screen across page changes. Navigation does
not restart its timer. When a dialog or menu interrupts a message without
an action, the system restores it for the remaining time. A leading icon
is decorative. A Toast with a button closes on interruption and reports
`action: false` if the action was not already taken.

Use the application's `onRequestComplete` and match the request ID when
an action must work across pages. The JavaScript router detaches the
outgoing page's handler. The application instance that requested the Toast
owns the callback. On exit, actionable Toasts close and plain messages
can finish displaying without a callback. Explicit cancellation withdraws
either kind of Toast.

## JavaScript

Match the request ID in `onRequestComplete` to handle the button tap.

```js
let undoRequest = 0;

function taskDeleted() {
    undoRequest = DeskTile.showToast("Task deleted", {
        leading: "check", label: "Undo"
    });
}

function onRequestComplete(request, result, payload) {
    if (request !== undoRequest || undoRequest <= 0) return;
    undoRequest = 0;
    if (result === 0 && DeskTile.platformResult(payload).action) {
        restoreDeletedTask();
    }
}
```

For a message alone use `DeskTile.showToast("Saved")`. To offer an icon
action use `DeskTile.showToast("Download complete", {icon: "open"})`.
A positive return value identifies the request. A negative result indicates
an error. A new accepted Toast immediately replaces the visible Toast.
The previous request completes with `action: false` if no action was taken.
If completion is still pending, the new call can return `DT_ERR_BUSY`.
Use `DeskTile.cancelRequest(id)` to withdraw an outstanding request.

## Native C++

```cpp
#include <desktile/toast.hpp>

dt_result showDownload(desktile::sdk::Host host, dt_request_id &id) {
    desktile::sdk::Toast toast(host);
    return toast.withIcon("Download complete", "open", id, "assets/download.dti");
}
```

Other forms are `toast.show("Saved", id)` and
`toast.withLabel("Task deleted", "Undo", id, "check")`.
On successful completion match the request ID and read the JSON boolean
`action`. Only a completed tap on the right button returns true. Expiry
returns false. Treat cancellation or an error as dismissal.

## Content and icons

- Pass nonblank text without control characters. The UTF-8 limits are 256
  bytes for the message and 48 for a label. The system wraps at two lines
  and shortens overflow with an ellipsis.
- Omit `leading` for a 5 px accent stripe. A leading icon occupies an
  accent tile and is decorative.
- Choose at most one of `label` and `icon` for the right button.
- Either icon slot accepts `check`, `close`, `refresh`, `open`, `delete`,
  `copy`, `settings`, `save`, `info`, or a relative path to a DTI1 image
  in the calling app's package. Paths must end in `.dti` and fit in
  127 UTF-8 bytes. Use 28 × 28 pixels for `leading` and 24 × 24 for `icon`.
  Prefer `DT_IMAGE_THEME_MASK` for automatic tinting. RGB565 and masked
  RGB565 are supported too.
- A single line stays visible for three seconds. Two lines or a button
  extend the duration to five seconds. With limited memory the system
  draws the Toast directly and skips the slide animation.
