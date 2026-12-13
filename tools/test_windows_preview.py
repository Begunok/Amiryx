"""Test the extracted Windows preview on a native runner with an SDL desktop."""
from argparse import ArgumentParser
import ctypes
from ctypes import wintypes
import hashlib
from pathlib import Path
import os
import shutil
import subprocess
import sys
import tempfile
import time
import zipfile


def checked_archive(archive, directory):
    with zipfile.ZipFile(archive) as bundle:
        bundle.extractall(directory)
    editor = directory / "Amiryx"
    inventory = {p.relative_to(editor).as_posix(): hashlib.sha256(p.read_bytes()).hexdigest()
                 for p in editor.rglob("*") if p.is_file() and p.name != "SHA256SUMS.txt"}
    expected = sorted(f"{digest}  {name}" for name, digest in inventory.items())
    assert sorted((editor / "SHA256SUMS.txt").read_text(encoding="utf-8").splitlines()) == expected
    assert (editor / "Amiryx.exe").is_file()
    return editor


def wait_until(check, process, timeout, description):
    until = time.monotonic() + timeout
    while time.monotonic() < until:
        if process.poll() is not None:
            raise RuntimeError(f"Amiryx exited ({process.returncode}) before {description}")
        result = check()
        if result:
            return result
        time.sleep(.12)
    raise RuntimeError("Timed out waiting for " + description)


def verify_native_window(editor, directory, env):
    user = ctypes.WinDLL("user32", use_last_error=True)
    gfx = ctypes.WinDLL("gdi32", use_last_error=True)
    cb_type = ctypes.WINFUNCTYPE(wintypes.BOOL,wintypes.HWND,wintypes.LPARAM)
    user.EnumWindows.argtypes = [cb_type,wintypes.LPARAM]
    user.GetWindowThreadProcessId.argtypes = [wintypes.HWND,ctypes.POINTER(wintypes.DWORD)]
    user.GetWindowTextW.argtypes = [wintypes.HWND,wintypes.LPWSTR,ctypes.c_int]
    user.IsWindowVisible.argtypes = [wintypes.HWND]
    user.GetWindowRect.argtypes = [wintypes.HWND,ctypes.POINTER(wintypes.RECT)]
    user.GetWindowRgn.argtypes = [wintypes.HWND,wintypes.HANDLE]
    user.SetWindowPos.argtypes = [wintypes.HWND,wintypes.HWND,ctypes.c_int,ctypes.c_int,ctypes.c_int,ctypes.c_int,wintypes.UINT]
    user.PostMessageW.argtypes = [wintypes.HWND,wintypes.UINT,wintypes.WPARAM,wintypes.LPARAM]
    gfx.CreateRectRgn.argtypes = [ctypes.c_int]*4
    gfx.CreateRectRgn.restype = wintypes.HANDLE
    gfx.PtInRegion.argtypes = [wintypes.HANDLE,ctypes.c_int,ctypes.c_int]
    gfx.DeleteObject.argtypes = [wintypes.HANDLE]

    def get_window(pid):
        handles = []

        @cb_type
        def visitor(hwnd, _):
            owner = wintypes.DWORD()
            user.GetWindowThreadProcessId(hwnd,ctypes.byref(owner))
            title = ctypes.create_unicode_buffer(256)
            if owner.value == pid and user.IsWindowVisible(hwnd):
                user.GetWindowTextW(hwnd,title,len(title))
                if title.value.startswith("Amiryx Studio "):
                    handles.append(hwnd)
            return True

        user.EnumWindows(visitor,0)
        return next(iter(handles),None)

    def verify_region(hwnd, width=None):
        rect = wintypes.RECT()
        if not user.GetWindowRect(hwnd,ctypes.byref(rect)):
            return False
        w,h = rect.right-rect.left,rect.bottom-rect.top
        if w <= 0 or h <= 0 or (width is not None and w != width):
            return False
        region = gfx.CreateRectRgn(0,0,0,0)
        if not region:
            raise ctypes.WinError(ctypes.get_last_error())
        try:
            return (user.GetWindowRgn(hwnd,region) > 1 and
                    not gfx.PtInRegion(region,0,0) and
                    not gfx.PtInRegion(region,w-1,h-1) and
                    gfx.PtInRegion(region,w//2,h//2))
        finally:
            gfx.DeleteObject(region)

    with (directory / "desktop.log").open("w+") as log:
        proc = subprocess.Popen([str(editor / "Amiryx.exe")],cwd=directory,env=env,stdout=log,stderr=log)
        try:
            hwnd = wait_until(lambda: get_window(proc.pid),proc,18,"the extracted editor window")
            wait_until(lambda: verify_region(hwnd),proc,8,"rounded native window corners")
            # SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_ASYNCWINDOWPOS
            if not user.SetWindowPos(hwnd,None,0,0,980,650,0x4016):
                raise ctypes.WinError(ctypes.get_last_error())
            wait_until(lambda: verify_region(hwnd,980),proc,8,"rounded corners after resize")
            if not user.PostMessageW(hwnd,0x0010,0,0):  # WM_CLOSE, scoped to this process's editor.
                raise ctypes.WinError(ctypes.get_last_error())
            if proc.wait(timeout=10) != 0:
                raise RuntimeError("The installed editor did not exit cleanly")
        except Exception:
            log.seek(0)
            print(log.read(),file=sys.stderr)
            raise
        finally:
            if proc.poll() is None:
                proc.kill()
                proc.wait(timeout=5)
    print("PASS: extracted Windows editor starts; native rounded corners survive resize; closes cleanly")


def main():
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("archive", type=Path)
    parser.add_argument("testing_exe", type=Path)
    parser.add_argument("captures", type=Path)
    args = parser.parse_args()
    if sys.platform != "win32":
        parser.error("this test needs native Windows")
    captures = args.captures.resolve()
    captures.mkdir(parents=True,exist_ok=True)
    with tempfile.TemporaryDirectory(prefix="Amiryx Windows test ") as tmp:
        directory = Path(tmp)
        editor = checked_archive(args.archive,directory)
        mesa = Path(os.environ["LUNORYX_MESA_DIR"])
        libs = list(mesa.glob("*.dll"))
        if not libs:
            raise RuntimeError("Mesa test driver was not prepared")
        for library in libs:
            shutil.copy2(library,editor / library.name)
        env = dict(os.environ, GALLIUM_DRIVER="llvmpipe", SDL_VIDEODRIVER="windows")
        for variable in ("TEST_TIMEOUT","AMIRYX_SPLASH_CAPTURE","AMIRYX_SPINNER_CAPTURE","LUNORYX_CAPTURE_PATH"):
            env.pop(variable,None)
        verify_native_window(editor,directory,env)
        instrumented = editor / "engine-testing.exe"
        shutil.copy2(args.testing_exe,instrumented)
        start,rotated,ready = [captures / n for n in ("startup.png","startup-rotated.png","editor.png")]
        env.update(TEST_TIMEOUT="2",AMIRYX_SPLASH_CAPTURE=str(start),
                   AMIRYX_SPINNER_CAPTURE=str(rotated),LUNORYX_CAPTURE_PATH=str(ready))
        subprocess.run([str(instrumented)],cwd=directory,env=env,check=True,timeout=30)
        for path in (start,rotated,ready):
            assert path.read_bytes().startswith(b"\x89PNG\r\n\x1a\n"),path
        assert start.read_bytes()!=rotated.read_bytes()
        print("PASS: Windows rendered both startup frames and reached the editor")


if __name__ == "__main__":
    main()
