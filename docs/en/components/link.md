# Link

[Documentation home](/en/) / [Design and components](/en/components/) / Lists and dialogs

Place `dt-link` after a list in a column. Set `has-following-content="true"` on the list to retain its divider. Only the underlined accent text responds to taps. Omit the surrounding text for a standalone link. Each span accepts up to 256 UTF-8 bytes. Build the markup with `ui.link({id: "privacy", text: "Privacy"})` or create a native `DT_COMPONENT_LINK`. Handle `DT_EVENT_ACTIVATE` on the link to open its destination.

<!-- page-outline -->
[[toc]]

## Example

[Download the runnable example](/component-examples/link.zip). Open it in the interactive preview. The shared example retains its original UI labels; the geometry and behavior are the same in both language editions. The complete parent layout is in `page.html`.

```html
<dt-list has-following-content="true">
<dt-list-row text="查看全部应用" height="76"/>
<dt-list-row text="安装应用" height="76"/>
</dt-list>
<dt-link id="privacy" prefix="如需查看所有应用的权限，请前往" text="隐私权" suffix="。"/>
```

```js
function onEvent(event,target){if(event===0&&target===DeskTile.byId('privacy'))DeskTile.setText(DeskTile.byId('catalog-title'),0,'隐私权');}
```

## Final divider

Show the last row divider when the whole list fits in the viewport with space below it. For a scrolling list whose last row is off-screen, preserve the viewport clipping. When a note or other content follows the list, always show the final divider. `has-following-content` marks following content drawn by another container. Both list densities use this rule.

## Properties

| Property | Meaning |
| --- | --- |
| `prefix` | Text before the link. |
| `text` | UTF-8 display text. |
| `suffix` | Text or punctuation after the link. |
| `enabled` | Accept input and use the corresponding enabled/disabled appearance. |

## Events

Handle `activate`. Identify the target, update application state and refresh the affected properties. Event IDs are listed in the [contract](../api/contract.md).

## Light theme

![Light theme](/previews/link/light.png)

## Dark theme

![Dark theme](/previews/link/dark.png)

These 800 × 480 images use the native component renderer. See the [contract](../api/contract.md) for all properties and [patterns](patterns.md) for common combinations.
