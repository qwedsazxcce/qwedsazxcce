#!/usr/bin/env python3
"""Verify files produced by PrimoCache_Srv_4.4.1_RegGen.exe --gen against the
Server 4.4.1 rxfcv.sys verification logic (static model)."""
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


def encode(raw: bytes) -> bytes:
    out = bytearray(raw)
    out[4:8] = (int.from_bytes(raw[4:8], "little") ^ 0x5AA5AA55).to_bytes(4, "little")
    out[8:12] = ((int.from_bytes(raw[8:12], "little") + 0x432A8F9B) & 0xFFFFFFFF).to_bytes(4, "little")
    B = raw[4:12]
    for i in range(0xAB):
        out[0xD + i] = ((((~raw[0xD + i]) & 0xFF) + B[i & 3]) & 0xFF) ^ (((i & 0xFF) + B[i & 7]) & 0xFF)
    out[0xC] = sum(raw[0xD:0xB8]) & 0xFF
    return bytes(out)


def elapsed_days(issue: int, now: int):
    if issue <= 0 or issue > now:
        return None
    x = ((now - issue) >> 32) & 0xFFFFFFFF
    hi = (x * 0x446F8657) >> 32
    return (((x - hi) >> 1) + hi) >> 7


def verify(raw: bytes, enc: bytes, scode: bytes):
    errs = []
    if len(raw) != 184 or len(enc) != 184 or len(scode) != 16:
        return ["bad length"]
    if encode(raw) != enc:
        errs.append("encode(raw) != data3.bin")
    if raw[0] != 0xB8:
        errs.append("raw[0] != 0xB8")
    flag = raw[0x0E]
    if flag != 0x84:
        errs.append("flag != 0x84")
    cand = pow(int.from_bytes(raw[0x38:0xB8], "little"), 17, N_SRV).to_bytes(128, "little")
    if scode != cand[:16]:
        errs.append("scode != cand[:16]")
    if cand[0] != 0x58:
        errs.append("cand[0] != 0x58")
    if cand[2:4] != raw[0x10:0x12]:
        errs.append("cand[2:4] != raw[0x10:16]")
    if cand[4:8] != raw[4:8] or cand[8:12] != raw[8:12]:
        errs.append("cand[4:12] mismatch")
    if not (raw[0x1B] == cand[1] and raw[0x1F] == cand[12] and raw[0x23] == cand[13] and raw[0x27] == cand[14]):
        errs.append("block16 binding mismatch")
    if raw[0x28:0x38] != cand[:16]:
        errs.append("raw[0x28:0x38] != cand[:16]")
    now = int((time.time() + 11644473600) * 10 ** 7)
    issue = int.from_bytes(cand[4:12], "little")
    days = int.from_bytes(cand[2:4], "little")
    ed = elapsed_days(issue, now)
    rem = None if ed is None or ed >= days else days - ed
    status = (0x90000000 | rem) if rem is not None else 0x50000000
    return errs, {"allowed_days": days, "remaining_days": rem, "expected_status": "0x%08x" % status,
                  "flag": "0x%02x" % flag, "prefix": "0x%02x" % cand[0], "scode_hex": scode.hex()}


def main():
    d = sys.argv[1] if len(sys.argv) > 1 else "."
    raw = open(os.path.join(d, "data3_raw.bin"), "rb").read()
    enc = open(os.path.join(d, "data3.bin"), "rb").read()
    scode = open(os.path.join(d, "scode.bin"), "rb").read()
    res = verify(raw, enc, scode)
    if isinstance(res, tuple):
        errs, info = res
    else:
        errs, info = res, {}
    print(json.dumps(info, indent=2))
    if errs:
        print("VERIFY_FAILED:", "; ".join(errs))
        sys.exit(1)
    print("VERIFY_OK")
    # cross-check lic.txt content
    lines = dict(line.strip().split("=", 1) for line in open(os.path.join(d, "lic.txt"), encoding="ascii") if "=" in line)
    if lines.get("scode_hex") != scode.hex() or lines.get("data3_hex") != enc.hex():
        print("VERIFY_FAILED: lic.txt mismatch")
        sys.exit(1)
    print("LIC_TXT_OK")


if __name__ == "__main__":
    main()