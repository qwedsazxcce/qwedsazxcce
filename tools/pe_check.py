#!/usr/bin/env python3
"""Static PE checks for the RegGen EXEs (run in CI, Windows or anywhere with pefile)."""
import sys
import pefile

exe = sys.argv[1]
need_modules = [m.strip().upper() for m in sys.argv[2].split(",") if m.strip()]
need_imports = [m.strip() for m in sys.argv[3].split(",") if m.strip()] if len(sys.argv) > 3 else []
ban_imports = [m.strip() for m in sys.argv[4].split(",") if m.strip()] if len(sys.argv) > 4 else []

pe = pefile.PE(exe)
o = pe.OPTIONAL_HEADER
print("PE machine=0x%x subsystem=%d ver=%d.%d osver=%d.%d dllchars=0x%x" % (
    pe.FILE_HEADER.Machine, o.Subsystem, o.MajorSubsystemVersion, o.MinorSubsystemVersion,
    o.MajorOperatingSystemVersion, o.MinorOperatingSystemVersion, o.DllCharacteristics))

mods = {}
for e in pe.DIRECTORY_ENTRY_IMPORT:
    n = e.dll.decode().upper()
    mods[n] = sorted(i.name.decode() for i in e.imports if i.name)
    print("IMPORT", n, mods[n])

assert pe.FILE_HEADER.Machine == 0x14c, "not i386"
assert o.Subsystem == 3, "not console subsystem"
assert (o.MajorSubsystemVersion, o.MinorSubsystemVersion) == (5, 1), "subsystem version != 5.1"
assert (o.MajorOperatingSystemVersion, o.MinorOperatingSystemVersion) == (5, 1), "os version != 5.1"
assert o.DllCharacteristics == 0, "DllCharacteristics != 0"

k = mods.get("KERNEL32.DLL", [])
for m in need_modules:
    assert m in mods, "missing module " + m
for name in need_imports:
    assert name in k, "missing KERNEL32 import " + name
for name in ban_imports:
    assert name not in k, "unexpected KERNEL32 import " + name
print("PE_CHECK_OK")