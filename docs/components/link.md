# 链接

[文档首页](/) / [设计与组件](/components/) / 列表与弹窗

在说明文字中提供一个可点击的入口。

<!-- page-outline -->
[[toc]]

## 使用方式

将 `dt-link` 放在列表后的纵向容器中，设置列表的 `has-following-content="true"` 保留分隔线。只有带下划线的主色文字响应轻触。省略前后文时可作为独立链接。每段最多 256 个 UTF-8 字节。用 `ui.link({id: "privacy", text: "隐私权"})` 构建标记，或用 Native 的 `DT_COMPONENT_LINK`。收到 `DT_EVENT_ACTIVATE` 时，根据目标打开对应页面。

## 示例

[下载完整可运行示例](/component-examples/link.zip)。解压后使用 DevKit 的交互预览运行，下面列出正文组件标记。完整页面及其父容器布局位于包内 `page.html`。

```html
<dt-list has-following-content="true">
<dt-list-row text="查看全部应用" height="76"/>
<dt-list-row text="安装应用" height="76"/>
</dt-list>
<dt-link id="privacy" prefix="如需查看所有应用的权限，请前往" text="隐私权" suffix="。"/>
```

### 示例逻辑

```js
function onEvent(event,target){if(event===0&&target===DeskTile.byId('privacy'))DeskTile.setText(DeskTile.byId('catalog-title'),0,'隐私权');}
```

## 末项分隔线

短列表完整位于视口内、底部还有留白时，显示最后一行的分隔线。列表超出视口需要滚动时，屏幕边缘由内容裁切决定；末项位于屏幕外时，视口底部保持原有裁切。列表后面紧跟说明或其他内容时，末项分隔线保持显示。使用 `has-following-content` 可明确标记由其他容器绘制的后续内容。宽松和紧密列表共用此规则。

## 常用属性

| 属性 | 用途 |
| --- | --- |
| `prefix` | 链接前的说明文字。 |
| `text` | 显示的 UTF-8 文本。 |
| `suffix` | 链接后的说明文字或标点。 |
| `enabled` | 是否接受用户操作；禁用时使用对应的视觉状态。 |

## 处理事件

关注 `activate` 事件。根据事件目标识别组件，将新值写入应用状态，再更新需要变化的组件。事件编号见[组件契约](../api/contract.md)。

## 浅色外观

![链接浅色](/previews/link/light.png)

## 深色外观

![链接深色](/previews/link/dark.png)

预览使用系统原生渲染器，尺寸为 800×480。完整属性见[组件契约](../api/contract.md)，组合用法见[组合模式](patterns.md)。
