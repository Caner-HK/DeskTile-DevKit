"""Exercise the persistent Win32 toolbar across actual application relaunches."""
import ctypes
from ctypes import wintypes
import json
import os
from pathlib import Path
import subprocess
import sys
import time


def main():
    executable, project = (Path(value).resolve() for value in sys.argv[1:3])
    preferences = project / "window-preferences"
    preferences.mkdir()
    settings = preferences / "settings.json"
    settings.write_text(json.dumps({
        "version": 1, "locale": "en-US", "uiLanguage": "en",
        "bounds": False, "performance": False, "zoom": 1, "fit": False,
    }), encoding="utf8")
    api = ctypes.WinDLL("user32", use_last_error=True)
    callback_type = ctypes.WINFUNCTYPE(
        wintypes.BOOL, wintypes.HWND, wintypes.LPARAM)
    api.EnumWindows.argtypes = [callback_type, wintypes.LPARAM]
    api.GetWindowThreadProcessId.argtypes = [
        wintypes.HWND, ctypes.POINTER(wintypes.DWORD)]
    api.GetClassNameW.argtypes = [wintypes.HWND, wintypes.LPWSTR, ctypes.c_int]
    api.GetClientRect.argtypes = [
        wintypes.HWND, ctypes.POINTER(wintypes.RECT)]
    api.GetDpiForWindow.argtypes = [wintypes.HWND]
    api.GetDlgItem.argtypes = [wintypes.HWND, ctypes.c_int]
    api.GetDlgItem.restype = wintypes.HWND
    api.PostMessageW.argtypes = [
        wintypes.HWND, wintypes.UINT, wintypes.WPARAM, wintypes.LPARAM]
    api.SetProcessDPIAware()

    process = subprocess.Popen(
        [str(executable), str(project),
         str(executable.with_name("ui-fonts.pack")), "auto", "auto"],
        env=dict(os.environ, DESKTILE_PREVIEW_CONFIG_DIR=str(preferences),
                 DESKTILE_PREVIEW_PROJECTS_JSON="[]"),
        stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
        creationflags=subprocess.CREATE_NO_WINDOW,
    )

    def require_alive():
        code = process.poll()
        if code is not None:
            output = process.communicate()[0].decode("utf8", "replace")
            raise AssertionError(
                f"Preview crashed with exit {code & 0xffffffff:#x}\n{output}")

    def find_window():
        matches = []

        @callback_type
        def visit(handle, _):
            owner = wintypes.DWORD()
            api.GetWindowThreadProcessId(handle, ctypes.byref(owner))
            name = ctypes.create_unicode_buffer(128)
            api.GetClassNameW(handle, name, len(name))
            if owner.value == process.pid and name.value == "DeskTileLocalPreview":
                matches.append(handle)
            return True

        api.EnumWindows(visit, 0)
        return matches[0] if matches else None

    def send(handle, message, value=0, coordinates=0):
        require_alive()
        assert handle and api.PostMessageW(handle, message, value, coordinates)

    def settle():
        time.sleep(0.2)
        require_alive()

    def expect_setting(key, expected):
        for _ in range(30):
            settle()
            saved = json.loads(settings.read_text(encoding="utf8"))
            if saved.get(key) is expected:
                return
        raise AssertionError(f"Toolbar failed to update {key} to {expected}")

    try:
        window = None
        for _ in range(100):
            require_alive()
            window = find_window()
            if window:
                break
            time.sleep(0.05)
        assert window, "Preview did not create its application window"
        settle()
        for iteration in range(8):
            send(window, 0x100, 0x1B)  # Escape to the desktop.
            settle()
            client = wintypes.RECT()
            assert api.GetClientRect(window, ctypes.byref(client))
            scale = api.GetDpiForWindow(window) / 96.0
            left = max(0, (client.right - 800) // 2)
            top = client.bottom - int(28 * scale) - 1 - 480
            point = (left + 100) | ((top + 140) << 16)
            send(window, 0x201, 1, point)
            time.sleep(0.04)
            send(window, 0x202, 0, point)
            settle()

            bounds = api.GetDlgItem(window, 402)
            performance = api.GetDlgItem(window, 403)
            assert bounds and performance, "The persistent toolbar disappeared"
            send(bounds, 0x100, 0x20)
            send(bounds, 0x101, 0x20)
            expect_setting("bounds", True)

            # Mouse activation must update the newly launched app's host too.
            send(performance, 0x201, 1, (8 << 16) | 8)
            settle()
            send(performance, 0x202, 0, (8 << 16) | 8)
            expect_setting("performance", True)

            # This is the same message used by the UI Automation provider.
            send(bounds, 0x8000 + 41)
            expect_setting("bounds", False)
            send(performance, 0x8000 + 41)
            expect_setting("performance", False)
            print(f"Relaunch {iteration + 1}: keyboard, mouse and accessibility OK",
                  flush=True)

        send(window, 0x10)  # Close through the normal window procedure.
        output = process.communicate(timeout=5)[0].decode("utf8", "replace")
        assert process.returncode == 0, (
            f"Preview close failed {process.returncode & 0xffffffff:#x}\n{output}")
        print("Normal window close: exit 0", flush=True)
    finally:
        if process.poll() is None:
            process.kill()
            process.wait()


if __name__ == "__main__":
    main()
