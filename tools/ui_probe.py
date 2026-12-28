#!/usr/bin/env python3
"""Probe console creation / AttachConsole behaviour on the runner."""
import ctypes
import subprocess
import sys
import time
from ctypes import wintypes

k32 = ctypes.WinDLL("kernel32", use_last_error=True)
k32.AttachConsole.argtypes = [wintypes.DWORD]
k32.AttachConsole.restype = wintypes.BOOL
k32.FreeConsole.restype = wintypes.BOOL
k32.GetConsoleWindow.restype = wintypes.HWND
k32.GetProcessId.argtypes = [wintypes.HANDLE]
k32.GetProcessId.restype = wintypes.DWORD
k32.ProcessIdToSessionId.argtypes = [wintypes.DWORD, ctypes.POINTER(wintypes.DWORD)]
k32.ProcessIdToSessionId.restype = wintypes.BOOL
k32.WTSGetActiveConsoleSessionId.restype = wintypes.DWORD

CREATE_NEW_CONSOLE = 0x00000010


def sess(pid):
    sid = wintypes.DWORD(0)
    k32.ProcessIdToSessionId(pid, ctypes.byref(sid))
    return sid.value


def try_attach(pid, label):
    print("%s session=%d" % (label, sess(pid)), flush=True)
    ctypes.set_last_error(0)
    k32.FreeConsole()
    rc = k32.AttachConsole(pid)
    err = ctypes.get_last_error()
    print("%s pid=%d attach_rc=%d err=%d" % (label, pid, rc, err), flush=True)
    if rc:
        k32.FreeConsole()


def spawn(cmd, label):
    p = subprocess.Popen(cmd, creationflags=CREATE_NEW_CONSOLE)
    time.sleep(0.6)
    print("%s pid=%d poll=%r" % (label, p.pid, p.poll()), flush=True)
    try_attach(p.pid, label)
    return p


my = ctypes.windll.kernel32.GetCurrentProcessId()
print("python pid=%d session=%d active_console_session=%d" % (my, sess(my), k32.WTSGetActiveConsoleSessionId()), flush=True)
# Does python itself have a console?
h = k32.GetConsoleWindow()
print("GetConsoleWindow=%r" % (h,), flush=True)

p1 = spawn(["cmd.exe", "/c", "ping -n 20 127.0.0.1 >nul"], "cmd")
p2 = spawn([sys.argv[1]], "exe")
time.sleep(1.0)
print("after 1s: cmd_poll=%r exe_poll=%r" % (p1.poll(), p2.poll()), flush=True)
if p2.poll() is not None:
    print("EXE_EXIT_CODE=%d" % p2.returncode, flush=True)

# Try launching via "cmd /c start" (uses ShellExecute-like path)
p3 = subprocess.Popen(["cmd.exe", "/c", "start", "", sys.argv[1]], creationflags=0)
time.sleep(2.0)
print("start-launched poll=%r" % (p3.poll(),), flush=True)
try_attach(p3.pid, "cmd-start-wrapper")

for p in (p1, p2):
    if p.poll() is None:
        p.kill()
print("PROBE_DONE", flush=True)