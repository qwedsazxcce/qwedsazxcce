#!/usr/bin/env python3
"""PrimoCache Server 4.4.1 (rxfcv.sys) license data generator - lab test only.

Server 4.4.1 driver uses its own 1024-bit modulus (N_srv) and a slightly
different prefix/flag check than the desktop build:
  - permanent mode: flag 0x84, Scode[0] = 0x58 ('X')
  - raw[0x1B]=cand[1], raw[0x1F]=cand[12], raw[0x23]=cand[13], raw[0x27]=cand[14]
  - raw[0x28]=cand[0]
  - time gate identical to Ramdisk/desktop: elapsed_days = ((now-issue)>>32)//202
    must be < allowed_days; permanent -> status 0x90000000 | remaining
"""
import argparse
import json
import os
import sys
import time

N_SRV_HEX = (
    "8761cb7587853e18e977613b20b82224233399575fd5d41c551f598ae3a81310"
    "e94353dbe64f75fc46831f973d945df34de4d7d4494b3e513f7748dd53fc9020"
    "f9eef87df748708c5f3de5ef37306bbd2fd2d01939d8b9d30b481bb4cfb3b37e"
    "eb9d0e915a3c04dc69be239dd9e26a769b79cee5e3a85b33d1dc19831a0f00b7"
)
N_SRV = int.from_bytes(bytes.fromhex(N_SRV_HEX), "little")
BLACKLIST_SRV = bytes.fromhex(
    "622e0e54d2a5e21aadc2a1811ebc7d39"
    "62fa09685ebab7744310a947bccc1739"
    "6f6ed56801f40e6805d5aafb72ef263b"
    "628f0c88de9da42c4525db5161c1b539"
)


def blacklisted(x16: bytes) -> bool:
    # Server 4-block variant; the 0x84/0x58 path does not call this check,
    # kept only to avoid generating a block that trips the legacy check.
    y = bytes((~(((0x48 + i) + x16[i]) & 0xFF)) & 0xFF for i in range(16))
    return any(y == BLACKLIST_SRV[j * 16:(j + 1) * 16] for j in range(4))


def encode(raw: bytes) -> bytes:
    out = bytearray(raw)
    out[4:8] = (int.from_bytes(raw[4:8], "little") ^ 0x5AA5AA55).to_bytes(4, "little")
    out[8:12] = ((int.from_bytes(raw[8:12], "little") + 0x432A8F9B) & 0xFFFFFFFF).to_bytes(4, "little")
    B = raw[4:12]
    for i in range(0xAB):
        out[0xD + i] = (
            ((((~raw[0xD + i]) & 0xFF) + B[i & 3]) & 0xFF)
            ^ (((i & 0xFF) + B[i & 7]) & 0xFF)
        )
    out[0xC] = sum(raw[0xD:0xB8]) & 0xFF
    return bytes(out)


def decode(enc: bytes):
    buf = bytearray(enc)
    buf[4:8] = (int.from_bytes(buf[4:8], "little") ^ 0x5AA5AA55).to_bytes(4, "little")
    buf[8:12] = ((int.from_bytes(buf[8:12], "little") + 0xBCD57065) & 0xFFFFFFFF).to_bytes(4, "little")
    B = bytes(buf[4:12])
    for i in range(0xAB):
        e = buf[0xD + i]
        t = ((((i & 0xFF) + B[i & 7]) & 0xFF) ^ e)
        t = (t - B[i & 3]) & 0xFF
        buf[0xD + i] = (~t) & 0xFF
    chk = sum(buf[0xD:0xB8]) & 0xFF
    return bytes(buf), chk == buf[0xC]


def elapsed_days(issue_qword: int, now_qword: int):
    if issue_qword <= 0 or issue_qword > now_qword:
        return None
    x = ((now_qword - issue_qword) >> 32) & 0xFFFFFFFF
    hi = (x * 0x446F8657) >> 32
    q = ((x - hi) >> 1) + hi
    return q >> 7


def remaining_days(cand: bytes, now_ft: int):
    ts = int.from_bytes(cand[4:12], "little")
    days = int.from_bytes(cand[2:4], "little")
    ed = elapsed_days(ts, now_ft)
    if ed is None or ed >= days:
        return None
    return days - ed


def simulate_driver(buf: bytes, now_ft: int):
    """Mirror Server rxfcv.sys verify path (0x14001f748 / 0x14001f308)."""
    if (sum(buf[0xD:0xB8]) & 0xFF) != buf[0xC]:
        return 0xC000003E
    seed = buf[0x38:0xB8]
    y = pow(int.from_bytes(seed, "little"), 17, N_SRV).to_bytes(128, "little")
    flag = buf[0xE]
    if not (flag & 4):
        return 0x80000000
    if flag & 1 or flag & 2:
        # not the mode we generate
        return 0x80000000
    if y[0] not in (0x52, 0x53, 0x54, 0x58):
        return 0x80000000
    if y[2:4] != buf[0x10:0x12] or y[4:8] != buf[4:8] or y[8:12] != buf[8:12]:
        return 0x80000000
    if flag < 0x80:
        if y[0] != 0x54 or y[:16] != buf[0x28:0x38]:
            return 0x80000000
    else:
        if not (buf[0x1B] == y[1] and buf[0x1F] == y[12] and buf[0x23] == y[13] and buf[0x27] == y[14]):
            return 0x80000000
        if buf[0x28] != y[0]:
            return 0x80000000
    rem = remaining_days(y, now_ft)
    perm = (flag & 0x10) == 0 and buf[0x28] in (0x53, 0x58)
    if rem is None:
        return 0x50000000 if perm else 0x40000000
    return (0x90000000 | rem) if perm else rem


def generate(max_iter: int = 10000000, min_days: int = 60000, max_days: int = 65535,
             min_rem: int = 45000, max_rem: int = 65535):
    now_ft = int((time.time() + 11644473600) * 10 ** 7)
    for it in range(1, max_iter + 1):
        seed = os.urandom(128)
        seed = seed[:-1] + bytes([seed[-1] & 7])
        cand = pow(int.from_bytes(seed, "little"), 17, N_SRV).to_bytes(128, "little")
        if cand[0] != 0x58:
            continue
        days = int.from_bytes(cand[2:4], "little")
        if days < min_days or days > max_days:
            continue
        rem = remaining_days(cand, now_ft)
        if rem is None or rem < min_rem or rem > max_rem:
            continue
        while True:
            blk = bytearray(os.urandom(16))
            blk[3] = cand[1]
            blk[7] = cand[12]
            blk[11] = cand[13]
            blk[15] = cand[14]
            blk = bytes(blk)
            if not blacklisted(blk):
                break
        raw = bytearray(0xB8)
        raw[0] = 0xB8
        raw[4:8] = cand[4:8]
        raw[8:12] = cand[8:12]
        raw[0xE] = 0x84
        raw[0x10:0x12] = cand[2:4]
        raw[0x16] = 0x06
        raw[0x17] = 0x00
        raw[0x18:0x28] = blk
        raw[0x28:0x38] = cand[:16]
        raw[0x38:0xB8] = seed
        raw[0xC] = sum(raw[0xD:0xB8]) & 0xFF
        enc = encode(raw)
        dec, ok = decode(enc)
        if not (ok and dec == bytes(raw)):
            raise RuntimeError("encode/decode round-trip failed")
        status = simulate_driver(dec, now_ft)
        expected = 0x90000000 | rem
        if status != expected:
            raise RuntimeError("sim mismatch got %#x expected %#x" % (status, expected))
        return {
            "iterations": it,
            "flag": "0x84",
            "preifx": "0x58",
            "scode_hex": cand[:16].hex(),
            "data3_hex": enc.hex(),
            "scode_bin": cand[:16],
            "raw": bytes(raw),
            "enc": enc,
            "allowed_days": days,
            "remaining_days": rem,
            "expected_status": "0x%08x" % status,
        }
    raise RuntimeError("no candidate found")


def install_winreg(scode: bytes, data3: bytes):
    import winreg
    key = winreg.OpenKey(winreg.HKEY_LOCAL_MACHINE,
                         r"SYSTEM\CurrentControlSet\Services\FancyCcV\Parameters",
                         0, winreg.KEY_SET_VALUE | winreg.KEY_QUERY_VALUE)
    winreg.SetValueEx(key, "Data3", 0, winreg.REG_BINARY, data3)
    winreg.SetValueEx(key, "Scode", 0, winreg.REG_BINARY, scode)
    try:
        winreg.DeleteValue(key, "Info")
    except FileNotFoundError:
        pass
    winreg.CloseKey(key)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--outdir", default=".")
    ap.add_argument("--install", action="store_true")
    ap.add_argument("--max-iter", type=int, default=10000000)
    args = ap.parse_args()
    os.makedirs(args.outdir, exist_ok=True)
    t0 = time.time()
    info = generate(args.max_iter)
    dt = time.time() - t0
    scode = info.pop("scode_bin")
    raw = info.pop("raw")
    enc = info.pop("enc")
    with open(os.path.join(args.outdir, "scode.bin"), "wb") as f:
        f.write(scode)
    with open(os.path.join(args.outdir, "data3.bin"), "wb") as f:
        f.write(enc)
    with open(os.path.join(args.outdir, "data3_raw.bin"), "wb") as f:
        f.write(raw)
    info["elapsed_sec"] = round(dt, 2)
    with open(os.path.join(args.outdir, "lic.json"), "w", encoding="utf-8") as f:
        json.dump(info, f, indent=2)
    print(json.dumps(info, indent=2))
    if args.install:
        install_winreg(scode, enc)
        print("INSTALLED to HKLM\\SYSTEM\\CurrentControlSet\\Services\\FancyCcV\\Parameters")


if __name__ == "__main__":
    try:
        main()
    except Exception as exc:
        print("ERROR:", exc, file=sys.stderr)
        sys.exit(1)