# Changelog

## [1.1.1]

SDK 1.1, Tools 4. SDK 1.0 projects remain supported.

- Fixed a Windows preview crash when interacting with toolbar checkboxes after exiting and reopening an application.
- Restored the divider beneath the 24-hour time switch in the preview's Date and time settings.
- Matched the device's default status bar clock: AM and PM labels remain off until enabled in Status bar settings.
- Added a real-window regression test for repeated app relaunches and mouse, keyboard and accessibility toggle events.
- Run JavaScript and Native projects in one local session, with a desktop, All apps, and app exit and relaunch.
- Preview the status bar, two-stage Control Center and notifications, including cross-app activation.
- Use the preview Settings app with the device's category hierarchy and shared components.
- Build the JavaScript and Native DeskTile Samples and follow the offline multi-project guide.
- Use the device scan compositor for Control Center paging, notifications, screenshots and desktop transitions. Reuse the firmware's alphabetic index and sticky app-list headings.

## [1.1.0] - 2026-12-22

SDK 1.1, Tools 3. Existing SDK 1.0 projects remain supported.

- Added Toast feedback to the JavaScript and Native C++ SDKs and the Windows interactive preview.
- Added a multilingual Toast sample with eight message and action combinations.
- Updated the Windows preview to report the selected QuickJS heap budget and load compressed scripts.
- Updated the bilingual API reference and JavaScript declarations.
- Added Control Center actions, permission diagnostics and page-level gesture control.
- Added Link components and dedicated notification icon validation.
- Aligned SDK version checks across the CLI, VS Code extension and package builder.

## [1.0.1] - 2026-11-02

SDK 1.0, Tools 2. The SDK series remains 1.0.

### Added

- Dedicated Activity Bar toolbox with an Explorer placement preference and a five-tab Settings editor for SDK, environment, updates, interface and product information.
- Inline environment checks and GitHub update checks, including progress, cancellation, recovery actions and SDK-compatible release selection.
- Graphical application creation and SDK-driven HTML, JavaScript and Native C++ completion.
- Separate application icon/tile design and resource import workflows. Resource import has distinct icon and image tabs.
- System-managed icon/title tile layouts and custom tile artwork with positioned image, text, title and rectangle layers, localized names and system-font previews.

### Fixed

- Consistent square controls, custom dropdowns, selected-option colours, checkbox drawing, typography and layout across DevKit and desktop preview.
- Matching Check/Cancel action rows with 8 px spacing in both environment and update settings.
- Cancellation reports a normal result and cleans up host subprocesses. Device metrics retain port and state information; documentation hosting has an explicit stop action.
- Desktop preview theme/language settings, font rendering and icon/tile preview behaviour.

Complete custom tile artwork requires matching System firmware and SDK build tools. Existing projects retain their SDK paths and application versions.

## [1.0.0] - 2026-10-31

Initial public release: SDK 1.0, Tools 1.

### Added

- A VS Code tools panel for environment checks, package inspection and USB device installation, with Chinese and English interfaces, progress, cancellation and setup actions.
- Separate tool-version and supported-SDK metadata in CLI output, environment results and distribution manifests.
- Automatic ESP32-S3 toolchain discovery and validated compiler selection, with an installation guide and build retry.

- VS Code extension with Chinese and English interfaces, project creation, environment checks, application builds, manifest validation and SDK completion.
- Command-line tools for JavaScript and Native C++ projects, `.dtapp` packaging, package validation and SD deployment.
- Windows x64 interactive preview for JavaScript and host-built Native applications, including application menus, input, scrolling and local storage.
- Preview settings for system language, theme, font, display scale and simulated status-bar values, with persistent local configuration.
- Preview adapters for HTTP/HTTPS requests, notification queues and activation callbacks, user files, calendars and tasks.
- Image conversion and icon editing tools with system-colored and original-color assets, notification icons and per-size tile previews.
- USB application installation, application launch, serial monitoring and device performance visualization.
- File upload and download commands through the device File app's FTP server.
- Chinese and English SDK documentation, component examples, API references and downloadable Notes, Timer and ToDo application sources.
- Apache-2.0 licensing for original DevKit content, with third-party license and attribution files.

### Fixed

- Native builds now check the selected compiler, target and matching strip executable before invoking the package builder.
- SDK navigation pixel rounding builds in GCC 14 freestanding mode without depending on hosted C++ math headers.

[1.0.0]: https://github.com/Caner-HK/DeskTile-DevKit/releases/tag/v1.0.0
[1.0.1]: https://github.com/Caner-HK/DeskTile-DevKit/releases/tag/v1.0.1
