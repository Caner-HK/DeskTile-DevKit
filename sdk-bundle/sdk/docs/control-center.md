# Control center

An app can offer up to four shortcuts in SDK 1.1. Add `"control-center"` to the manifest's `permissions` array. Use the existing runtime permission flow when the user chooses to enable the action. The native permission is `DT_PERMISSION_CONTROL_CENTER` (18).

```javascript
function enableShortcut() {
    return DeskTile.requestPermission(18, "Show the timer in the list of available controls.");
}
function onControlCenter() {
    repeatLastTimer();
}
```

After granting permission the user can add the app under **Settings → Personalization → Control center**. When the manifest omits `control_center` the system uses the localized application name. Users choose up to ten tiles across two pages and can remove or reorder them at any time.

Tapping this single shortcut opens or reuses the foreground app, then delivers `onControlCenter()` in JavaScript or `DT_EVENT_CONTROL_CENTER` with an empty payload in native apps. Handle a cold start by reading saved state during initialization. Check for an existing operation before starting another one. The timer example preserves a running countdown.

The system checks availability and permission again on activation. Other capabilities, including notifications and background work, require their own permissions.

## Multiple actions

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

## Top-edge gesture

The current root page can temporarily reserve the top edge. For example, the Timer app calls
`DeskTile.setBoolean(page, 64, running)` whenever the countdown starts, pauses, resumes or ends.
Pass `false` to restore access immediately. A newly presented page allows the gesture by default.
The setting belongs to the page and expires with it. A cached page retains its value when shown again.

Native apps use `ui_set` on the root page with `DT_PROPERTY_CONTROL_CENTER_BLOCKED` and a one-byte boolean.
Treat an unsupported property on earlier firmware as a request to keep normal system gestures.
The shortcut registration permission is independent of this property.
