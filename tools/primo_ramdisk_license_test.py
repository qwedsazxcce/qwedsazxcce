#!/usr/bin/env python3
"""Primo Ramdisk 6.6.0 (fancyrd.sys) license data generator - lab test only.

Reproduces the license data layout/encoding used by fancyrd.sys 6.6.0 and the
algorithm previously verified by static analysis:
  - Data3 (184 bytes) plaintext -> reversible encode -> Scode (16 bytes)
  - candidate = seed ** 17 mod N2 (little-endian 1024-bit modulus from driver)
  - mode=permanent: flag 0x84, Scode[0] == 0x58 ('X'); 0x52/0x53 need a machine-bound
    16-byte block (computed inside the driver) and are intentionally not used here
  - mode=term:      flag 0x04, Scode[0] == 0x54 'T'
  - driver time gate: issue FILETIME (candidate[4:12]) <= now and
    elapsed_days = ((now-issue)>>32)//202 < allowed_days (candidate[2:4])

Outputs lic.json + scode.bin + data3.bin into --outdir.
"""
import argparse
import json
import os
import sys
import time

N2_HEX = (
    "7bcbd20ce18710a8ce77842a3ff8e5abfc0761db6d7fd8b46e63958a1a8e6c58"
    "5a8bbe77245248ae6ea6d1a63c038616a2a281bdd5f99df7e7ed42973a6ad606"
    "77b8e3221f37b943cbe1702dd50bd307f0f68539778220603a88cc9c4b2d35a2"
    "c3c6cd87375b8e69a7d3d99c1fd3c1985647982fbd4a2c5775aac902b1451fc1"
)
N2 = int.from_bytes(bytes.fromhex(N2_HEX), "little")
CONST16 = bytes.fromhex("e09e0aa48c81c369580c83a26e217a8e")
BLACKLIST = bytes.fromhex(
    "6256bb4ea95bc64163ea044b9d92cf3962cc007829eb1d132e773b4695151139"
    "62dd50ed1b4820110d918e2369dce93962d2ff1a0c07591ce56be649368c6139"
    "62d5b9e1edccd0452bc69c455a9c2c3962e419ed054642640ded3fafbd717739"
    "6192a63df4affc65057355fcf2434539614e98d8432da86f10847ecd6af84139"
    "62a3c44afe4466c8d0f09647f8196f3962c840b9b657926f0bc14c78dcfcdd39"
)


def blacklisted(x16: bytes) -> bool:
    y = bytes((~(((0x48 + i) + x16[i]) & 0xFF)) & 0xFF for i in range(16))
    return any(y == BLACKLIST[j * 16:(j + 1) * 16] for j in range(10))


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


def trial_status(cand: bytes, now_ft: int):
    ts = int.from_bytes(cand[4:12], "little")
    days = int.from_bytes(cand[2:4], "little")
    ed = elapsed_days(ts, now_ft)
    if ed is None or ed >= days:
        return None
    return days - ed


def simulate_driver(buf: bytes, now_ft: int):
    """Mirror fancyrd.sys verify path against a decoded 184-byte Data3."""
    if (sum(buf[0xD:0xB8]) & 0xFF) != buf[0xC]:
        return 0xC000003E
    seed = buf[0x38:0xB8]
    y = pow(int.from_bytes(seed, "little"), 17, N2).to_bytes(128, "little")
    if y[:16] != buf[0x28:0x38]:
        return 0x80000000
    flag = buf[0xE]
    if not (flag & 4):
        return 0x80000000
    if flag & 0x80:
        if y[0] not in (0x52, 0x53, 0x54, 0x58):
            return 0x80000000
        if not (buf[0x1B] == y[1] and buf[0x1F] == y[12] and buf[0x23] == y[13] and buf[0x27] == y[14]):
            return 0x80000000
        if y[0] in (0x52, 0x53):
            # driver also requires buf[0x18:0x28] == machine-derived 16-byte block
            return 0x80000000
        if blacklisted(buf[0x18:0x28]):
            return 0x80000000
        if buf[0x28] != y[0]:
            return 0x80000000
    else:
        if y[0] != 0x54:
            return 0x80000000
    rem = trial_status(y, now_ft)
    perm = buf[0x28] in (0x53, 0x58)
    if rem is None:
        return 0x50000000 if perm else 0x40000000
    return (0x90000000 | rem) if perm else rem


def generate(mode: str, max_iter: int = 3000000, min_days: int = 0, max_days: int = 65535,
             min_rem: int = 0, max_rem: int = 65535):
    now_ft = int((time.time() + 11644473600) * 10 ** 7)
    it = 0
    while it < max_iter:
        it += 1
        seed = os.urandom(128)
        seed = seed[:-1] + bytes([seed[-1] & 7])
        cand = pow(int.from_bytes(seed, "little"), 17, N2).to_bytes(128, "little")
        if mode == "permanent":
            if cand[0] != 0x58:
                continue
        else:
            if cand[0] != 0x54:
                continue
        days = int.from_bytes(cand[2:4], "little")
        if days < min_days or days > max_days:
            continue
        rem = trial_status(cand, now_ft)
        if rem is None:
            continue
        if rem < min_rem or rem > max_rem:
            continue
        if mode == "permanent":
            while True:
                blk = bytearray(os.urandom(16))
                blk[3] = cand[1]
                blk[7] = cand[12]
                blk[11] = cand[13]
                blk[15] = cand[14]
                blk = bytes(blk)
                if not blacklisted(blk):
                    break
            flag = 0x84
        else:
            blk = CONST16
            flag = 0x04
        raw = bytearray(0xB8)
        raw[0] = 0xB8
        raw[4:8] = cand[4:8]
        raw[8:12] = cand[8:12]
        raw[0xE] = flag
        raw[0x10:0x12] = cand[2:4]
        # +0x16 is what fancyrd.sys reports as the controller "edition" code
        # (rxprd requires it in {3,5,6,9}); 6 = Server Edition.
        raw[0x16] = 0x06
        raw[0x17] = 0x00
        raw[0x18:0x28] = blk
        raw[0x28:0x38] = cand[:16]
        raw[0x38:0xB8] = seed
        raw[0xC] = sum(raw[0xD:0xB8]) & 0xFF
        enc = encode(raw)
        dec, chk_ok = decode(enc)
        if not (chk_ok and dec == bytes(raw)):
            raise RuntimeError("encode/decode round-trip failed")
        status = simulate_driver(dec, now_ft)
        expected = (0x90000000 | rem) if mode == "permanent" else rem
        if status != expected:
            raise RuntimeError("driver simulation mismatch: got %#x expected %#x" % (status, expected))
        return {
            "mode": mode,
            "iterations": it,
            "flag": "0x%02x" % flag,
            "scode_hex": cand[:16].hex(),
            "scode_len": 16,
            "data3_len": 184,
            "scode_bin": cand[:16],
            "raw_data3": bytes(raw),
            "encoded_data3": enc,
            "remaining_days": rem,
            "allowed_days": days,
            "expected_status": "0x%08x" % status,
            "permanent": mode == "permanent",
            "now_filetime": now_ft,
        }
    raise RuntimeError("no candidate found in %d iterations" % max_iter)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--mode", choices=["permanent", "term"], default="permanent")
    ap.add_argument("--outdir", default=".")
    ap.add_argument("--max-iter", type=int, default=10000000)
    ap.add_argument("--min-days", type=int, default=None,
                    help="minimum allowed_days (cand[2:4]); default 60000 for permanent, 0 for term")
    ap.add_argument("--max-days", type=int, default=65535,
                    help="maximum allowed_days (cand[2:4])")
    ap.add_argument("--min-rem", type=int, default=None,
                    help="minimum remaining_days at generation time; default 45000 for permanent")
    ap.add_argument("--max-rem", type=int, default=65535,
                    help="maximum remaining_days at generation time")
    args = ap.parse_args()
    min_days = args.min_days
    min_rem = args.min_rem
    if min_days is None:
        min_days = 60000 if args.mode == "permanent" else 0
    if min_rem is None:
        min_rem = 45000 if args.mode == "permanent" else 0
    if min_days > args.max_days:
        ap.error("--min-days must not exceed --max-days")
    if min_rem > args.max_rem:
        ap.error("--min-rem must not exceed --max-rem")
    os.makedirs(args.outdir, exist_ok=True)
    t0 = time.time()
    info = generate(args.mode, args.max_iter, min_days, args.max_days, min_rem, args.max_rem)
    dt = time.time() - t0
    scode = info.pop("scode_bin")
    raw = info.pop("raw_data3")
    enc = info.pop("encoded_data3")
    with open(os.path.join(args.outdir, "scode.bin"), "wb") as f:
        f.write(scode)
    with open(os.path.join(args.outdir, "data3.bin"), "wb") as f:
        f.write(enc)
    with open(os.path.join(args.outdir, "data3_raw.bin"), "wb") as f:
        f.write(raw)
    info["scode_hex"] = scode.hex()
    info["data3_hex"] = enc.hex()
    info["elapsed_sec"] = round(dt, 2)
    with open(os.path.join(args.outdir, "lic.json"), "w", encoding="utf-8") as f:
        json.dump(info, f, indent=2)
    print(json.dumps(info, indent=2))


if __name__ == "__main__":
    try:
        main()
    except Exception as exc:
        print("ERROR:", exc, file=sys.stderr)
        sys.exit(1)