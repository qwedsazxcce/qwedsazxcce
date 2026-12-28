#!/usr/bin/env python3
"""Verify Primo Ramdisk 6.6.0 --gen output against fancyrd.sys license logic."""
import sys
import time
import primo_ramdisk_license_test as m


def main():
    d = sys.argv[1] if len(sys.argv) > 1 else "."
    txt = open(d + "/lic.txt").read()
    kv = dict(line.split("=", 1) for line in txt.splitlines() if "=" in line)
    scode = open(d + "/scode.bin", "rb").read()
    data3 = open(d + "/data3.bin", "rb").read()
    raw = open(d + "/data3_raw.bin", "rb").read()
    assert len(scode) == 16 and len(data3) == 184 and len(raw) == 184
    assert scode.hex() == kv["scode_hex"], "scode text mismatch"
    assert data3.hex() == kv["data3_hex"], "data3 text mismatch"
    dec, ok = m.decode(data3)
    assert ok and dec == raw, "decode mismatch"
    assert raw[0] == 0xB8 and raw[0x16] == 6, "header/edition marker"
    assert raw[0x0E] == int(kv["flag"], 16) == 0x84, "flag"
    assert scode == raw[0x28:0x38] and scode[0] == 0x58, "scode"
    cand = m.N2.to_bytes(128, "little")
    cand = pow(int.from_bytes(raw[0x38:0xB8], "little"), 17, m.N2).to_bytes(128, "little")
    assert cand[:16] == scode, "pow17 scode mismatch"
    assert raw[0x1B] == cand[1] and raw[0x1F] == cand[12] and raw[0x23] == cand[13] and raw[0x27] == cand[14], "flag-0x84 binding fields"
    assert raw[4:12] == cand[4:12], "issue time mismatch"
    assert raw[0x10:0x12] == cand[2:4], "allowed days mismatch"
    assert not m.blacklisted(raw[0x18:0x28]), "block blacklisted"
    now_ft = int((time.time() + 11644473600) * 10 ** 7)
    status = m.simulate_driver(raw, now_ft)
    expected = int(kv["expected_status"], 16)
    days = int.from_bytes(raw[0x10:0x12], "little")
    rem = m.trial_status(cand, now_ft)
    assert status == expected == (0x90000000 | rem), "status mismatch: %#x %#x" % (status, expected)
    assert int(kv["allowed_days"]) == days and int(kv["remaining_days"]) == rem
    print("VERIFY_OK allowed_days=%d remaining_days=%d expected_status=0x%08x" % (days, rem, status))


if __name__ == "__main__":
    main()