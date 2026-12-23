# DeskTile Samples

[Documentation home](/en/) / [Application development](/en/guide/project.md) / [Examples](/en/examples/index.md)

[JavaScript source](/downloads/samples-js.zip) | [Native C++ source](/downloads/samples-native.zip)

Both examples use the same system app bar, scrollable list, permissions and event lifecycle. For an installed build, run `desktile build .` from the chosen project. Native device builds use the configured ESP32-S3 compiler.

## Preview both runtimes

Extract the two source ZIPs into writable folders and run:

```sh
desktile preview ./samples-js --with-project ./samples-native
```

In VS Code, open both folders, run **DeskTile DevKit: Local Interactive Preview**, select the starting project and check the additional project. Native preview requires the MSVC x64 toolchain.

1. Count once and return to the desktop. Open the same app and check the saved count.
2. Send a reminder and grant notification access. Pull down the banner to open the full panel, then click the notification to return to the posting app.
3. Grant Control Center access, exit the app, and add **Count once** or **Open counter** under **Settings → Personalization → Control center**. Swipe to the second tile page and select the action. A cold launch receives the action as well.
4. Try the other runtime through **All apps**. Private counters remain independent.
