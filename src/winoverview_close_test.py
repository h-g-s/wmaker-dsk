import ctypes
import ctypes.util
import importlib.util
import os
from pathlib import Path
import select
import shutil
import subprocess
import sys
import tempfile
import time


CLIENT = """
import sys
import tkinter as tk

root = tk.Tk(className="OverviewCloseTest")
root.withdraw()
windows = []
requests = 0

def close(window):
    global requests
    requests += 1
    with open(sys.argv[1], "w") as log:
        log.write(str(requests))
    if requests == 1:
        return
    if requests == 3:
        dialog = tk.Toplevel(root)
        dialog.title("overview-confirmation")
        dialog.transient(window)
        tk.Button(dialog, text="Cancel", command=dialog.destroy).pack()
        return
    window.destroy()
    if requests == 4:
        root.destroy()

for i in range(2):
    window = tk.Toplevel(root)
    window.title("overview-test-" + str(i))
    window.geometry("400x250+" + str(60 + i * 120) + "+" + str(60 + i * 80))
    window.group(root)
    window.protocol("WM_DELETE_WINDOW", lambda w=window: close(w))
    windows.append(window)
root.mainloop()
"""


def wait_for(predicate, message):
    deadline = time.monotonic() + 10
    while time.monotonic() < deadline:
        result = predicate()
        if result:
            return result
        time.sleep(0.05)
    raise AssertionError(message)


def stop(process):
    if process and process.poll() is None:
        process.terminate()
        try:
            process.wait(timeout=5)
        except subprocess.TimeoutExpired:
            process.kill()
            process.wait()


def main():
    if (any(shutil.which(tool) is None for tool in ("Xvfb", "xdotool", "xprop"))
            or not importlib.util.find_spec("tkinter") or not importlib.util.find_spec("_tkinter")):
        print("SKIP: overview close test needs Xvfb, xdotool, xprop and tkinter")
        return 77
    wmaker = Path(sys.argv[1]).resolve()
    server = manager = client = None
    with tempfile.TemporaryDirectory(prefix="wmaker-overview-") as directory:
        root = Path(directory)
        (root / "Defaults").mkdir()
        composite = "NO" if os.environ.get("WM_TEST_NO_COMPOSITE") else "YES"
        defaults = root / "Defaults" / "WindowMaker"

        def set_title_font(size):
            texture = ('(vgradient, "rgb:20/60/60", "rgb:20/a0/a0")'
                       if os.environ.get("WM_TEST_GRADIENT") else '(solid, "rgb:20/80/80")')
            style = os.environ.get("WM_TEST_TITLE_STYLE", "new")
            defaults.write_text(
                f'{{ NoAnimations = YES; WindowOverviewKey = "Control+F8"; '
                f'CompositeWindowPreviews = {composite}; WindowTitleFont = "Sans:bold:pixelsize={size}"; '
                f'NewStyle = {style}; FTitleBack = {texture}; PTitleBack = {texture}; UTitleBack = {texture}; }}')

        set_title_font(10)
        try:
            server = subprocess.Popen(
                ["Xvfb", "-displayfd", "1", "-screen", "0", "800x600x24", "-nolisten", "tcp"],
                stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, text=True)
            assert select.select([server.stdout], [], [], 10)[0], "Xvfb did not start"
            display = server.stdout.readline().strip()
            assert display.isdigit()
            env = dict(os.environ, HOME=directory, WMAKER_USER_ROOT=directory, DISPLAY=f":{display}")

            def run(*args):
                result = subprocess.run(args, env=env, capture_output=True, text=True, timeout=10)
                assert result.returncode == 0, (args, result.stderr)
                return result.stdout

            def visible():
                ids = run("xdotool", "search", "--onlyvisible", "--name", "").splitlines()
                windows = {}
                for window in ids:
                    result = subprocess.run(["xdotool", "getwindowgeometry", "--shell", window],
                                            env=env, capture_output=True, text=True)
                    if result.returncode == 0:
                        geom = dict(line.split("=", 1) for line in result.stdout.splitlines())
                        windows[window] = tuple(int(geom[k]) for k in ("X", "Y", "WIDTH", "HEIGHT"))
                return windows

            xlib = ctypes.CDLL(ctypes.util.find_library("X11"))
            xlib.XOpenDisplay.argtypes = [ctypes.c_char_p]
            xlib.XOpenDisplay.restype = ctypes.c_void_p
            xlib.XStringToKeysym.argtypes = [ctypes.c_char_p]
            xlib.XStringToKeysym.restype = ctypes.c_ulong
            xlib.XKeysymToKeycode.argtypes = [ctypes.c_void_p, ctypes.c_ulong]
            xlib.XKeysymToKeycode.restype = ctypes.c_ubyte
            xlib.XGetImage.argtypes = [ctypes.c_void_p, ctypes.c_ulong, ctypes.c_int, ctypes.c_int,
                                      ctypes.c_uint, ctypes.c_uint, ctypes.c_ulong, ctypes.c_int]
            xlib.XGetImage.restype = ctypes.c_void_p
            xlib.XDestroyImage.argtypes = [ctypes.c_void_p]
            xlib.XCloseDisplay.argtypes = [ctypes.c_void_p]
            xdisplay = xlib.XOpenDisplay(env["DISPLAY"].encode())
            assert xdisplay
            f8 = str(xlib.XKeysymToKeycode(xdisplay, xlib.XStringToKeysym(b"F8")))
            tab = str(xlib.XKeysymToKeycode(xdisplay, xlib.XStringToKeysym(b"Tab")))

            class XImage(ctypes.Structure):
                _fields_ = [("width", ctypes.c_int), ("height", ctypes.c_int),
                            ("xoffset", ctypes.c_int), ("format", ctypes.c_int),
                            ("data", ctypes.c_void_p), ("byte_order", ctypes.c_int),
                            ("bitmap_unit", ctypes.c_int), ("bitmap_bit_order", ctypes.c_int),
                            ("bitmap_pad", ctypes.c_int), ("depth", ctypes.c_int),
                            ("bytes_per_line", ctypes.c_int), ("bits_per_pixel", ctypes.c_int)]

            def titlebars(window):
                image = xlib.XGetImage(xdisplay, int(window), 0, 0, 800, 600, 0xffffffff, 2)
                assert image
                try:
                    info = ctypes.cast(image, ctypes.POINTER(XImage)).contents
                    assert info.bits_per_pixel == 32
                    data = ctypes.string_at(info.data, info.bytes_per_line * info.height)
                    rows = {}
                    for y in range(info.height):
                        columns = []
                        for x in range(info.width):
                            offset = y * info.bytes_per_line + x * 4
                            value = int.from_bytes(data[offset:offset + 4],
                                                   "little" if info.byte_order == 0 else "big")
                            r, g, b = (value >> 16) & 255, (value >> 8) & 255, value & 255
                            if 24 <= r <= 40 and 85 <= g <= 170 and abs(g - b) <= 3:
                                columns.append(x)
                        if len(columns) >= 10:
                            rows[y] = columns

                    def groups(values, gap=1):
                        result = []
                        for value in sorted(values):
                            if not result or value > result[-1][-1] + gap:
                                result.append([])
                            result[-1].append(value)
                        return result

                    bars = []
                    for row in groups(rows):
                        if len(row) < 4:
                            continue
                        columns = set(x for y in row for x in rows[y])
                        for col in groups(columns, 4):
                            if len(col) >= 10:
                                bars.append((col[0], row[0], col[-1], row[-1]))
                    return sorted(bars, key=lambda bar: (bar[1], bar[0]))
                finally:
                    xlib.XDestroyImage(image)

            def close_buttons(window):
                return [(right - (bottom - top + 3) // 2, (top + bottom) // 2)
                        for left, top, right, bottom in titlebars(window)]

            def real_title_height(window):
                extents = run("xprop", "-id", window, "_NET_FRAME_EXTENTS").split("=", 1)[1]
                left, _, top, _ = (int(value) for value in extents.split(","))
                return top - left

            def start_overview():
                before = visible()
                run("xdotool", "keydown", "ctrl", "key", f8, "keyup", "ctrl")
                try:
                    return wait_for(lambda: next((key for key, g in visible().items()
                                                  if key not in before and g == (0, 0, 800, 600)), None),
                                    "overview did not appear")
                except AssertionError:
                    raise AssertionError(f"overview did not appear: focus={run('xdotool', 'getwindowfocus')}, "
                                         f"before={before}, after={visible()}, "
                                         f"log={(root / 'wmaker.log').read_text()}")

            def click(point):
                run("xdotool", "mousemove", str(point[0]), str(point[1]), "click", "1")

            with (root / "wmaker.log").open("w+") as log:
                manager = subprocess.Popen(
                    [str(wmaker), "--for-real", "--no-autolaunch", "--dont-restore",
                     "--no-dock", "--no-clip", "--no-drawer"], env=env, stdout=log, stderr=log)
                wait_for(lambda: "window id" in run("xprop", "-root", "_NET_SUPPORTING_WM_CHECK"),
                         "window manager did not start")
                requests = root / "requests"
                client = subprocess.Popen([sys.executable, "-c", CLIENT, str(requests)], env=env,
                                          stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
                windows = wait_for(lambda: (ids if len(ids := subprocess.run(
                    ["xdotool", "search", "--onlyvisible", "--name", "overview-test-"], env=env,
                    capture_output=True, text=True).stdout.splitlines()) == 2 else None),
                                   "client windows did not start")
                run("xdotool", "windowactivate", "--sync", windows[0])
                actual_small_title = real_title_height(windows[0])
                overview = start_overview()
                buttons = wait_for(lambda: (b if len(b := close_buttons(overview)) == 2 else None),
                                   "two overview close buttons missing")
                for _, top, _, bottom in titlebars(overview):
                    assert abs((bottom - top + 1) - actual_small_title) <= 4
                click(buttons[0])
                wait_for(lambda: requests.exists() and requests.read_text() == "1", "close request missing")
                assert overview in visible() and len(close_buttons(overview)) == 2, "cancel removed a window"
                click(buttons[0])
                wait_for(lambda: requests.read_text() == "2", "second close request missing")
                remaining = wait_for(lambda: (b if len(b := close_buttons(overview)) == 1 else None),
                                     "overview did not reflow after close")
                assert remaining != buttons, "remaining window did not move"
                _, top, _, bottom = titlebars(overview)[0]
                small_title = bottom - top + 1
                assert small_title > 0, "overview title not drawn"
                click(remaining[0])
                wait_for(lambda: requests.read_text() == "3", "confirmation request missing")
                dialog = wait_for(lambda: subprocess.run(
                    ["xdotool", "search", "--onlyvisible", "--name", "overview-confirmation"], env=env,
                    capture_output=True, text=True).stdout.strip(), "confirmation dialog not shown")
                wait_for(lambda: overview not in visible(), "overview blocked the confirmation dialog")
                geometry = visible()[dialog]
                run("xdotool", "windowactivate", "--sync", dialog, "mousemove",
                    str(geometry[0] + geometry[2] // 2), str(geometry[1] + geometry[3] // 2), "click", "1")
                wait_for(lambda: dialog not in visible(), "confirmation dialog could not be dismissed")
                time.sleep(1.1)
                set_title_font(20)
                run("xdotool", "mousemove", "10", "10")
                time.sleep(0.3)
                surviving = run("xdotool", "search", "--onlyvisible", "--name", "overview-test-").strip()
                actual_large_title = real_title_height(surviving)
                overview = start_overview()
                remaining = wait_for(lambda: (b if len(b := close_buttons(overview)) == 1 else None),
                                     "remaining window missing after cancellation")
                _, top, _, bottom = titlebars(overview)[0]
                large_title = bottom - top + 1
                assert large_title > small_title + 3, (small_title, large_title)
                assert abs(large_title - actual_large_title) <= 4, (large_title, actual_large_title)
                click(remaining[0])
                wait_for(lambda: client.poll() is not None, "last window did not close")
                wait_for(lambda: overview not in visible(), "empty overview did not close")

                requests.unlink()
                client = subprocess.Popen([sys.executable, "-c", CLIENT, str(requests)], env=env,
                                          stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
                windows = wait_for(lambda: (ids if len(ids := subprocess.run(
                    ["xdotool", "search", "--onlyvisible", "--name", "overview-test-"], env=env,
                    capture_output=True, text=True).stdout.splitlines()) == 2 else None),
                                   "cycling client windows did not start")
                run("xdotool", "windowactivate", "--sync", windows[0])
                before = visible()
                run("xdotool", "keydown", "alt", "key", tab)
                overview = wait_for(lambda: next((key for key, g in visible().items()
                                                  if key not in before and g == (0, 0, 800, 600)), None),
                                    "cycling overview did not appear")
                buttons = wait_for(lambda: (b if len(b := close_buttons(overview)) == 2 else None),
                                   "cycling close buttons missing")
                click(buttons[0])
                wait_for(lambda: requests.exists() and requests.read_text() == "1", "cycling close missing")
                click(buttons[0])
                wait_for(lambda: requests.read_text() == "2", "cycling second close missing")
                wait_for(lambda: len(close_buttons(overview)) == 1, "cycling overview did not reflow")
                run("xdotool", "keyup", "alt")
                wait_for(lambda: overview not in visible(), "cycling overview did not finish")
                assert manager.poll() is None, "window manager exited"
            xlib.XCloseDisplay(xdisplay)
        finally:
            stop(client)
            stop(manager)
            stop(server)
    print(f"Window overview font scaling, close, reflow, confirmation and cycling tests passed (Composite {composite})")
    return 0


if __name__ == "__main__":
    sys.exit(main())
