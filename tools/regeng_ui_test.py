#!/usr/bin/env python3
"""Console UI test harness for the Primo RegGen EXEs (Windows only).

Runs the EXE inside a real new console window, attaches to that console,
reads the screen text and injects keyboard events -- so the "double-click"
experience (banner, any-key wait, countdown) is tested for real.
"""
import argparse
import ctypes
import os
import subprocess
import sys
import time
from ctypes import wintypes

CREATE_NEW_CONSOLE = 0x00000010
KEY_EVENT = 1
GENERIC_READ = 0x80000000
GENERIC_WRITE = 0x40000000
FILE_SHARE_READ = 1
FILE_SHARE_WRITE = 2
OPEN_EXISTING = 3
INVALID_HANDLE_VALUE = ctypes.c_void_p(-1).value
STILL_ACTIVE = 259


class COORD(ctypes.Structure):
    _fields_ = [("X", wintypes.SHORT), ("Y", wintypes.SHORT)]


class SMALL_RECT(ctypes.Structure):
    _fields_ = [("Left", wintypes.SHORT), ("Top", wintypes.SHORT),
                ("Right", wintypes.SHORT), ("Bottom", wintypes.SHORT)]


class CONSOLE_SCREEN_BUFFER_INFO(ctypes.Structure):
    _fields_ = [("dwSize", COORD), ("dwCursorPosition", COORD),
                ("wAttributes", wintypes.WORD), ("srWindow", SMALL_RECT),
                ("dwMaximumWindowSize", COORD)]


class KEY_EVENT_RECORD(ctypes.Structure):
    _fields_ = [("bKeyDown", wintypes.BOOL),
                ("wRepeatCount", wintypes.WORD),
                ("wVirtualKeyCode", wintypes.WORD),
                ("wVirtualScanCode", wintypes.WORD),
                ("uChar", wintypes.WCHAR),
                ("dwControlKeyState", wintypes.DWORD)]


class _EVENT_UNION(ctypes.Union):
    _fields_ = [("KeyEvent", KEY_EVENT_RECORD), ("raw", ctypes.c_byte * 16)]


class INPUT_RECORD(ctypes.Structure):
    _fields_ = [("EventType", wintypes.WORD), ("Event", _EVENT_UNION)]


assert ctypes.sizeof(KEY_EVENT_RECORD) == 16, ctypes.sizeof(KEY_EVENT_RECORD)
assert ctypes.sizeof(INPUT_RECORD) == 20, ctypes.sizeof(INPUT_RECORD)

k32 = ctypes.WinDLL("kernel32", use_last_error=True)
k32.AttachConsole.argtypes = [wintypes.DWORD]
k32.AttachConsole.restype = wintypes.BOOL
k32.FreeConsole.restype = wintypes.BOOL
k32.GetConsoleScreenBufferInfo.argtypes = [wintypes.HANDLE, ctypes.POINTER(CONSOLE_SCREEN_BUFFER_INFO)]
k32.GetConsoleScreenBufferInfo.restype = wintypes.BOOL
k32.ReadConsoleOutputCharacterW.argtypes = [wintypes.HANDLE, wintypes.LPWSTR, wintypes.DWORD,
                                            COORD, ctypes.POINTER(wintypes.DWORD)]
k32.ReadConsoleOutputCharacterW.restype = wintypes.BOOL
k32.WriteConsoleInputW.argtypes = [wintypes.HANDLE, ctypes.POINTER(INPUT_RECORD),
                                   wintypes.DWORD, ctypes.POINTER(wintypes.DWORD)]
k32.WriteConsoleInputW.restype = wintypes.BOOL
k32.CreateFileW.argtypes = [wintypes.LPCWSTR, wintypes.DWORD, wintypes.DWORD,
                            ctypes.c_void_p, wintypes.DWORD, wintypes.DWORD, wintypes.HANDLE]
k32.CreateFileW.restype = wintypes.HANDLE
k32.CloseHandle.argtypes = [wintypes.HANDLE]
k32.CloseHandle.restype = wintypes.BOOL
k32.CreateMutexW.argtypes = [ctypes.c_void_p, wintypes.BOOL, wintypes.LPCWSTR]
k32.CreateMutexW.restype = wintypes.HANDLE

SPACE = (0x20, " ", 0x39)
ENTER = (0x0D, "\r", 0x1C)
LETTER_A = (0x41, "a", 0x1E)
LETTER_X = (0x58, "x", 0x2D)
SHIFT = (0x10, "\x00", 0x2A)


def flat(text):
    return text.replace("\r", "").replace("\n", "")


def ok(cond, msg, screen=None):
    if cond:
        print("PASS " + msg, flush=True)
        return
    print("FAIL " + msg, flush=True)
    if screen is not None:
        print("------ screen text --------", flush=True)
        print(screen, flush=True)
        print("------ end screen ----------", flush=True)
    raise SystemExit(1)


class ConsoleSession:
    def __init__(self, pid):
        self.pid = pid
        self.hin = None
        self.hout = None

    def __enter__(self):
        # The console for a CREATE_NEW_CONSOLE child may take a few ms to exist;
        # retry AttachConsole instead of failing on an early ERROR_INVALID_HANDLE.
        deadline = time.time() + 10
        while True:
            k32.FreeConsole()
            if k32.AttachConsole(self.pid):
                break
            err = ctypes.get_last_error()
            if time.time() > deadline:
                raise OSError("AttachConsole(%d) failed, winerr=%d" % (self.pid, err))
            time.sleep(0.1)
        self.hin = k32.CreateFileW("CONIN$", GENERIC_READ | GENERIC_WRITE,
                                   FILE_SHARE_READ | FILE_SHARE_WRITE, None, OPEN_EXISTING, 0, None)
        self.hout = k32.CreateFileW("CONOUT$", GENERIC_READ | GENERIC_WRITE,
                                    FILE_SHARE_READ | FILE_SHARE_WRITE, None, OPEN_EXISTING, 0, None)
        if self.hin in (None, INVALID_HANDLE_VALUE) or self.hout in (None, INVALID_HANDLE_VALUE):
            raise OSError("cannot open CONIN$/CONOUT$, winerr=%d" % ctypes.get_last_error())
        return self

    def __exit__(self, *exc):
        try:
            if self.hin:
                k32.CloseHandle(self.hin)
            if self.hout:
                k32.CloseHandle(self.hout)
        finally:
            k32.FreeConsole()

    def screen(self):
        info = CONSOLE_SCREEN_BUFFER_INFO()
        if not k32.GetConsoleScreenBufferInfo(self.hout, ctypes.byref(info)):
            raise OSError("GetConsoleScreenBufferInfo failed, winerr=%d" % ctypes.get_last_error())
        cols = max(1, info.dwSize.X)
        rows = max(1, info.dwCursorPosition.Y + 1)
        buf = ctypes.create_unicode_buffer(cols + 1)
        n = wintypes.DWORD(0)
        lines = []
        for r in range(rows):
            if not k32.ReadConsoleOutputCharacterW(self.hout, buf, cols, COORD(0, r), ctypes.byref(n)):
                break
            lines.append(buf.value[:n.value].rstrip())
        return "\n".join(lines)

    def send_key(self, key):
        vk, ch, scan = key
        for down in (True, False):
            rec = INPUT_RECORD()
            rec.EventType = KEY_EVENT
            rec.Event.KeyEvent.bKeyDown = down
            rec.Event.KeyEvent.wRepeatCount = 1
            rec.Event.KeyEvent.wVirtualKeyCode = vk
            rec.Event.KeyEvent.wVirtualScanCode = scan
            rec.Event.KeyEvent.uChar = ch
            rec.Event.KeyEvent.dwControlKeyState = 0
            written = wintypes.DWORD(0)
            if not k32.WriteConsoleInputW(self.hin, ctypes.byref(rec), 1, ctypes.byref(written)):
                raise OSError("WriteConsoleInputW failed, winerr=%d" % ctypes.get_last_error())


def launch_console(exe, args=None):
    return subprocess.Popen([exe] + list(args or []), creationflags=CREATE_NEW_CONSOLE)


def wait_screen(sess, proc, needles, timeout, forbid=None, dump=False):
    deadline = time.time() + timeout
    text = ""
    while time.time() < deadline:
        text = sess.screen()
        ft = flat(text)
        if all(n in ft for n in needles) and not (forbid and any(f in ft for f in forbid)):
            return text
        if proc.poll() is not None:
            time.sleep(0.3)
            return sess.screen()
        time.sleep(0.3)
    if dump:
        print("------ timeout screen ------", flush=True)
        print(text, flush=True)
        print("------ end screen ----------", flush=True)
    return text


def kill_proc(proc):
    if proc.poll() is None:
        try:
            proc.kill()
        except Exception:
            pass


def cmd_wait_space(a):
    title = a.title
    service = a.service
    proc = launch_console(a.exe)
    try:
        with ConsoleSession(proc.pid) as sess:
            t = wait_screen(sess, proc, ["Press any key to continue"], 25, dump=True)
            ok("Press any key to continue" in flat(t), "banner + wait prompt shown", t)
            ok(title in flat(t), "banner title present", t)
            print("------ screen after start ------", flush=True)
            print(t, flush=True)
            print("------", flush=True)

            time.sleep(2.5)
            t = sess.screen()
            ok("Generating " not in flat(t) and proc.poll() is None, "still waiting without a key press", t)

            sess.send_key(SHIFT)
            time.sleep(1.2)
            t = sess.screen()
            ok("Generating " not in flat(t) and proc.poll() is None, "modifier key (Shift) ignored", t)

            sess.send_key(SPACE)
            t = wait_screen(sess, proc, ["Generating "], 20, dump=True)
            ok("Generating " in flat(t), "SPACE key alone accepted as any-key", t)

            t = wait_screen(sess, proc, ["Will exit in 30 second(s)"], 150, dump=True)
            ok(("OpenService " + service) in flat(t) and "code=1060" in flat(t), "1060 service-not-installed message shown", t)
            ok("Will exit in 30 second(s)" in flat(t), "failure countdown is 30 seconds", t)
            time.sleep(3.2)
            t = sess.screen()
            ok(("28 second(s)" in flat(t)) or ("29 second(s)" in flat(t)), "countdown actually decrements (key-up did not skip it)", t)

            sess.send_key(LETTER_A)
            try:
                rc = proc.wait(timeout=6)
            except subprocess.TimeoutExpired:
                rc = None
            ok(rc == 4, "any key exits the 30s countdown immediately (rc=%r)" % (rc,))
            print("WAIT_SPACE_FLOW_OK", flush=True)
    finally:
        kill_proc(proc)


def cmd_double_instance(a):
    proc = launch_console(a.exe)
    try:
        with ConsoleSession(proc.pid) as sess:
            t = wait_screen(sess, proc, ["Press any key to continue"], 25, dump=True)
            ok("Press any key to continue" in flat(t), "instance A waiting at prompt", t)

            r = subprocess.run([a.exe], capture_output=True, timeout=40, stdin=subprocess.DEVNULL)
            out = (r.stdout or b"").decode("utf-8", "replace") + (r.stderr or b"").decode("utf-8", "replace")
            print("B_OUT:" + out.replace("\r", "").replace("\n", " | "), flush=True)
            ok(r.returncode == 5, "second instance exits with code 5")
            ok("Another instance of this registration tool is already running." in out,
               "second instance reports already running", out)

            t2 = sess.screen()
            ok("Generating " not in flat(t2) and proc.poll() is None, "instance A undisturbed and still waiting", t2)

            sess.send_key(SPACE)
            t = wait_screen(sess, proc, ["Generating "], 20, dump=True)
            ok("Generating " in flat(t), "instance A continues after space", t)
            t = wait_screen(sess, proc, ["Will exit in 30 second(s)"], 150, dump=True)
            sess.send_key(LETTER_A)
            try:
                proc.wait(timeout=6)
            except subprocess.TimeoutExpired:
                pass
    finally:
        kill_proc(proc)

    # external mutex holder: the EXE must treat it as another instance; releasing it must unblock
    h = k32.CreateMutexW(None, False, a.mutex)
    ok(bool(h), "python holds mutex %s" % a.mutex)
    try:
        r = subprocess.run([a.exe], capture_output=True, timeout=40, stdin=subprocess.DEVNULL)
        out = (r.stdout or b"").decode("utf-8", "replace")
        ok(r.returncode == 5 and "Another instance" in out, "external mutex holder blocks EXE", out)
    finally:
        k32.CloseHandle(h)

    r = subprocess.run([a.exe], capture_output=True, timeout=180, stdin=subprocess.DEVNULL)
    out = (r.stdout or b"").decode("utf-8", "replace")
    print("UNBLOCKED_OUT_TAIL:" + out[-600:].replace("\r", "").replace("\n", " | "), flush=True)
    ok("Another instance" not in out and "Generating " in out, "after mutex release the EXE runs normally", out)
    print("DOUBLE_INSTANCE_FLOW_OK", flush=True)


def cmd_install_flow(a):
    proc = launch_console(a.exe)
    try:
        with ConsoleSession(proc.pid) as sess:
            t = wait_screen(sess, proc, ["Press any key to continue"], 25, dump=True)
            ok("Press any key to continue" in flat(t), "banner + wait prompt shown", t)
            sess.send_key(SPACE)
            t = wait_screen(sess, proc, ["INSTALL_SUCCESS"], 180, dump=True)
            ok("INSTALL_SUCCESS" in flat(t), "install succeeded after space key", t)
            ok("QUERY_RESULT=OK" in flat(t), "QUERY_RESULT=OK present", t)
            t = wait_screen(sess, proc, ["Will exit in 10 second(s)"], 15, dump=True)
            ok("Will exit in 10 second(s)" in flat(t), "success countdown is 10 seconds", t)
            print("------ screen tail ------", flush=True)
            print("\n".join(t.splitlines()[-15:]), flush=True)
            print("------", flush=True)
            sess.send_key(SPACE)
            try:
                rc = proc.wait(timeout=6)
            except subprocess.TimeoutExpired:
                rc = None
            ok(rc == 0, "install exit code 0 (rc=%r)" % (rc,))
            print("INSTALL_FLOW_OK", flush=True)
    finally:
        kill_proc(proc)


def main():
    ap = argparse.ArgumentParser()
    sub = ap.add_subparsers(dest="cmd", required=True)

    p = sub.add_parser("wait-space")
    p.add_argument("--exe", required=True)
    p.add_argument("--title", required=True)
    p.add_argument("--service", required=True)
    p.set_defaults(fn=cmd_wait_space)

    p = sub.add_parser("double-instance")
    p.add_argument("--exe", required=True)
    p.add_argument("--mutex", required=True)
    p.set_defaults(fn=cmd_double_instance)

    p = sub.add_parser("install-flow")
    p.add_argument("--exe", required=True)
    p.add_argument("--title", required=True)
    p.add_argument("--service", required=True)
    p.set_defaults(fn=cmd_install_flow)

    args = ap.parse_args()
    args.exe = os.path.abspath(args.exe)
    args.fn(args)


if __name__ == "__main__":
    main()