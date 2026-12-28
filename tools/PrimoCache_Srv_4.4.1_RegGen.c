/* PrimoCache Server 4.4.1 (rxfcv.sys) license generator / installer
 * Lab / interoperability study tool. 32-bit, Windows XP compatible build.
 *
 * Freestanding Win32 program (no CRT): imports only kernel32.dll and advapi32.dll.
 * Build (zig):
 *   zig cc -target x86-windows-gnu -nostdlib -O2 -s \
 *       -Wl,/entry:entry -Wl,/subsystem:console,5.01 \
 *       -o PrimoCache_Srv_4.4.1_RegGen.exe PrimoCache_Srv_4.4.1_RegGen.c \
 *       -lkernel32 -ladvapi32
 *
 * Algorithm (from rxfcv.sys 4.4.1 Server static analysis):
 *   Data3 = encode(raw 184 bytes)
 *   candidate = seed^17 mod N_srv  (1024-bit, little-endian bytes)
 *   permanent license: flag raw[0x0E]=0x84, Scode[0]=candidate[0]=0x58
 *   raw[0x1B]=cand[1], raw[0x1F]=cand[12], raw[0x23]=cand[13], raw[0x27]=cand[14]
 *   raw[0x28..0x38]=cand[0..16]
 *   time gate: issue=cand[4..12], allowed_days=cand[2..4], elapsed=((now-issue)>>32)/202
 *   permanent status in Info = 0x90000000 | remaining_days
 */

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef unsigned long long u64;
typedef unsigned long DWORD;
typedef long LONG;
typedef void *HANDLE;
typedef void *HKEY;

#define NULL ((void*)0)

/* ---------- Win32 imports (XP-safe APIs only) ---------- */
__declspec(dllimport) HANDLE __stdcall GetStdHandle(DWORD nStdHandle);
__declspec(dllimport) int __stdcall WriteFile(HANDLE h, const void *buf, DWORD n, DWORD *written, void *ov);
__declspec(dllimport) void __stdcall ExitProcess(u32 code);
__declspec(dllimport) char * __stdcall GetCommandLineA(void);
__declspec(dllimport) void __stdcall GetSystemTimeAsFileTime(void *ft);
__declspec(dllimport) DWORD __stdcall GetTickCount(void);
__declspec(dllimport) DWORD __stdcall GetCurrentProcessId(void);
__declspec(dllimport) DWORD __stdcall GetCurrentThreadId(void);
__declspec(dllimport) HANDLE __stdcall CreateFileA(const char *name, DWORD access, DWORD share,
                                                  void *sec, DWORD disp, DWORD flags, HANDLE tmpl);
__declspec(dllimport) int __stdcall CloseHandle(HANDLE h);
__declspec(dllimport) int __stdcall CreateDirectoryA(const char *path, void *sec);
__declspec(dllimport) u8 __stdcall SystemFunction036(void *buf, u32 len);
__declspec(dllimport) LONG __stdcall RegCreateKeyExA(HKEY key, const char *sub, DWORD rsv,
                                                     char *cls, DWORD opt, DWORD sam, void *sec,
                                                     HKEY *out, DWORD *disp);
__declspec(dllimport) LONG __stdcall RegSetValueExA(HKEY key, const char *name, DWORD rsv,
                                                    DWORD type, const u8 *data, DWORD len);
__declspec(dllimport) LONG __stdcall RegDeleteValueA(HKEY key, const char *name);
__declspec(dllimport) LONG __stdcall RegCloseKey(HKEY key);

#define HKEY_LOCAL_MACHINE ((HKEY)0x80000002u)
#define REG_BINARY 3
#define KEY_QUERY_VALUE 1
#define KEY_SET_VALUE 2
#define GENERIC_WRITE 0x40000000u
#define CREATE_ALWAYS 2
#define FILE_ATTRIBUTE_NORMAL 0x80

#define PARAMS_KEY "SYSTEM\\CurrentControlSet\\Services\\FancyCcV\\Parameters"

/* ---------- tiny string / output helpers ---------- */
static char g_out[8192];
static u32 g_outlen;

static void out_reset(void) { g_outlen = 0; }
static void out_ch(char c) { if (g_outlen < sizeof(g_out)) g_out[g_outlen++] = c; }
static void out_str(const char *s) { while (*s) out_ch(*s++); }
static void out_hexbyte(u8 b) {
    static const char h[] = "0123456789abcdef";
    out_ch(h[b >> 4]); out_ch(h[b & 15]);
}
static void out_hex(const u8 *p, u32 n) { for (u32 i = 0; i < n; i++) out_hexbyte(p[i]); }
static void out_dec(u32 v) {
    char t[12]; int n = 0;
    if (!v) { out_ch('0'); return; }
    while (v) { t[n++] = (char)('0' + (v % 10)); v /= 10; }
    while (n--) out_ch(t[n]);
}
static void out_flush(void) {
    DWORD w = 0;
    HANDLE h = GetStdHandle((DWORD)-11); /* STD_OUTPUT_HANDLE */
    if (g_outlen) WriteFile(h, g_out, g_outlen, &w, NULL);
    out_reset();
}

static int str_eq(const char *a, const char *b) {
    while (*a && *a == *b) { a++; b++; }
    return *a == *b;
}
static u32 str_len(const char *s) { u32 n = 0; while (s[n]) n++; return n; }

static void mem_zero(void *p, u32 n) { u8 *q = (u8*)p; while (n--) *q++ = 0; }
static void mem_copy(void *d, const void *s, u32 n) {
    u8 *a = (u8*)d; const u8 *b = (const u8*)s;
    while (n--) *a++ = *b++;
}
static u32 rd32(const u8 *p) {
    return (u32)p[0] | ((u32)p[1] << 8) | ((u32)p[2] << 16) | ((u32)p[3] << 24);
}
static void wr32(u8 *p, u32 v) {
    p[0] = (u8)v; p[1] = (u8)(v >> 8); p[2] = (u8)(v >> 16); p[3] = (u8)(v >> 24);
}

/* ---------- random ---------- */
static u32 g_rng = 0x1234567u;
static u32 xr32(void) {
    u32 x = g_rng;
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    g_rng = x;
    return x;
}
static void seed_rng(void) {
    u8 ft[8];
    GetSystemTimeAsFileTime(ft);
    g_rng = rd32(ft) ^ (rd32(ft + 4) * 2654435761u) ^ GetTickCount()
            ^ (GetCurrentProcessId() << 16) ^ GetCurrentThreadId() ^ 0x9E3779B9u;
    if (!g_rng) g_rng = 0x1234567u;
    for (int i = 0; i < 8; i++) xr32();
}
static int random_bytes(u8 *buf, u32 len) {
    if (SystemFunction036(buf, len)) return 1;
    for (u32 i = 0; i < len; i += 4) {
        u32 v = xr32();
        u32 n = (len - i < 4) ? (len - i) : 4;
        for (u32 j = 0; j < n; j++) buf[i + j] = (u8)(v >> (8 * j));
    }
    return 0;
}

/* ---------- 1024-bit modular arithmetic, 32 x 32-bit limbs ---------- */
#define L 32
/* N_srv (little-endian bytes from rxfcv.sys RVA 0x25160, 128 bytes), as 32 LE limbs */
static const u32 N_SRV[L] = {
    0x75cb6187u, 0x183e8587u, 0x3b6177e9u, 0x2422b820u,
    0x57993323u, 0x1cd4d55fu, 0x8a591f55u, 0x1013a8e3u,
    0xdb5343e9u, 0xfc754fe6u, 0x971f8346u, 0xf35d943du,
    0xd4d7e44du, 0x513e4b49u, 0xdd48773fu, 0x2090fc53u,
    0x7df8eef9u, 0x8c7048f7u, 0xefe53d5fu, 0xbd6b3037u,
    0x19d0d22fu, 0xd3b9d839u, 0xb41b480bu, 0x7eb3b3cfu,
    0x910e9debu, 0xdc043c5au, 0x9d23be69u, 0x766ae2d9u,
    0xe5ce799bu, 0x335ba8e3u, 0x8319dcd1u, 0xb7000f1au,
};

static u32 RR[L];      /* R^2 mod N, R = 2^1024 */
static u32 N0INV;      /* -N[0]^-1 mod 2^32 */

static int geL(const u32 *a, const u32 *b) {
    for (int i = L - 1; i >= 0; i--) {
        if (a[i] > b[i]) return 1;
        if (a[i] < b[i]) return 0;
    }
    return 1;
}
static void subL(u32 *a, const u32 *b) {
    u32 borrow = 0;
    for (int i = 0; i < L; i++) {
        u32 ai = a[i];
        u64 d = (u64)ai - (u64)b[i] - borrow;
        a[i] = (u32)d;
        borrow = (u32)((d >> 32) & 1u);
    }
}

static void mont_init(void) {
    u32 inv = 1;
    for (int i = 0; i < 6; i++) inv *= 2u - N_SRV[0] * inv;
    N0INV = 0u - inv;
    u32 x[L];
    mem_zero(x, sizeof(x));
    x[0] = 1;
    for (int i = 0; i < 2048; i++) {
        u32 carry = 0;
        for (int j = 0; j < L; j++) {
            u32 nc = x[j] >> 31;
            x[j] = (x[j] << 1) | carry;
            carry = nc;
        }
        if (carry || geL(x, N_SRV)) subL(x, N_SRV);
    }
    mem_copy(RR, x, sizeof(RR));
}

static void mont_mul(u32 *r, const u32 *a, const u32 *b) {
    u32 t[L + 2];
    mem_zero(t, sizeof(t));
    for (int i = 0; i < L; i++) {
        u64 carry = 0;
        for (int j = 0; j < L; j++) {
            u64 uv = (u64)a[i] * (u64)b[j] + (u64)t[j] + carry;
            t[j] = (u32)uv;
            carry = uv >> 32;
        }
        u64 uv = (u64)t[L] + carry;
        t[L] = (u32)uv;
        t[L + 1] = (u32)(uv >> 32);

        u32 m = (u32)((u64)t[0] * (u64)N0INV);
        carry = 0;
        for (int j = 0; j < L; j++) {
            u64 uv2 = (u64)m * (u64)N_SRV[j] + (u64)t[j] + carry;
            if (j > 0) t[j - 1] = (u32)uv2;
            carry = uv2 >> 32;
        }
        uv = (u64)t[L] + carry;
        t[L - 1] = (u32)uv;
        t[L] = (u32)((u64)t[L + 1] + (uv >> 32));
        t[L + 1] = 0;
    }
    u32 tmp[L + 1];
    for (int i = 0; i < L; i++) tmp[i] = t[i];
    tmp[L] = t[L];
    if (tmp[L] || geL(tmp, N_SRV)) {
        u32 borrow = 0;
        for (int i = 0; i <= L; i++) {
            u64 d = (u64)tmp[i] - (u64)(i < L ? N_SRV[i] : 0u) - borrow;
            tmp[i] = (u32)d;
            borrow = (u32)((d >> 32) & 1u);
        }
    }
    for (int i = 0; i < L; i++) r[i] = tmp[i];
}

static void bytes_to_limbs(u32 *limbs, const u8 *b, u32 nbytes) {
    mem_zero(limbs, L * sizeof(u32));
    for (u32 i = 0; i < nbytes; i++) limbs[i >> 2] |= (u32)b[i] << (8 * (i & 3));
}
static void limbs_to_bytes(u8 *out, const u32 *limbs) {
    for (int i = 0; i < L; i++) {
        u32 v = limbs[i];
        out[i * 4 + 0] = (u8)v;
        out[i * 4 + 1] = (u8)(v >> 8);
        out[i * 4 + 2] = (u8)(v >> 16);
        out[i * 4 + 3] = (u8)(v >> 24);
    }
}

static void pow17(u8 *out_bytes, const u8 *seed_bytes) {
    u32 seed[L], base[L], x2[L], x4[L], x8[L], x16[L], res[L], one[L], acc[L];
    bytes_to_limbs(seed, seed_bytes, 128);
    mont_mul(base, seed, RR);              /* seed * R mod N */
    mont_mul(x2, base, base);
    mont_mul(x4, x2, x2);
    mont_mul(x8, x4, x4);
    mont_mul(x16, x8, x8);
    mont_mul(res, x16, base);              /* seed^17 * R mod N */
    mem_zero(one, sizeof(one));
    one[0] = 1;
    mont_mul(acc, res, one);               /* seed^17 mod N */
    limbs_to_bytes(out_bytes, acc);
}

/* ---------- license format ---------- */
static u8 g_scode[16];
static u8 g_raw[184];
static u8 g_data3[184];
static u32 g_allowed_days, g_remaining_days, g_elapsed_days, g_iters;
static u32 g_expected_status;

static u32 elapsed_days_from(u64 issue, u64 now) {
    if (issue == 0 || issue > now) return 0xFFFFFFFFu;
    u32 x = (u32)((now - issue) >> 32);
    u32 hi = (u32)(((u64)x * 0x446F8657ULL) >> 32);
    u32 q = ((x - hi) >> 1) + hi;
    return q >> 7;
}

static void encode_data3(const u8 *raw, u8 *out) {
    mem_copy(out, raw, 184);
    wr32(out + 4, rd32(raw + 4) ^ 0x5AA5AA55u);
    wr32(out + 8, rd32(raw + 8) + 0x432A8F9Bu);
    u32 s = 0;
    for (u32 i = 0; i < 0xAB; i++) {
        u8 b3 = raw[4 + (i & 3)];
        u8 b7 = raw[4 + (i & 7)];
        u8 v = (u8)(((u8)(~raw[0x0D + i])) + b3);
        v ^= (u8)((u8)i + b7);
        out[0x0D + i] = v;
        s += raw[0x0D + i];
    }
    out[0x0C] = (u8)(s & 0xFFu);
}

static int generate_license(void) {
    u8 ft[8];
    u64 now;
    u8 seed[128], cand[128], blk[16];

    GetSystemTimeAsFileTime(ft);
    now = (u64)rd32(ft) | ((u64)rd32(ft + 4) << 32);

    for (u32 it = 1; it <= 50000000u; it++) {
        random_bytes(seed, 128);
        seed[127] &= 7;
        pow17(cand, seed);
        if (cand[0] != 0x58) continue;
        u32 days = (u32)cand[2] | ((u32)cand[3] << 8);
        if (days < 30000u) continue;
        u64 issue = (u64)rd32(cand + 4) | ((u64)rd32(cand + 8) << 32);
        u32 ed = elapsed_days_from(issue, now);
        if (ed == 0xFFFFFFFFu || ed >= days) continue;
        u32 rem = days - ed;
        if (rem < 15000u) continue;

        /* build raw plaintext */
        mem_zero(g_raw, 184);
        g_raw[0x00] = 0xB8;
        mem_copy(g_raw + 4, cand + 4, 8);
        g_raw[0x0E] = 0x84;              /* flag: bit2 + bit7, permanent subscription */
        g_raw[0x10] = cand[2];
        g_raw[0x11] = cand[3];
        g_raw[0x16] = 0x06;              /* Server edition marker (unused in 0x84 verify path) */
        g_raw[0x17] = 0x00;
        random_bytes(blk, 16);
        blk[3] = cand[1];
        blk[7] = cand[12];
        blk[11] = cand[13];
        blk[15] = cand[14];
        mem_copy(g_raw + 0x18, blk, 16);
        mem_copy(g_raw + 0x28, cand, 16);
        mem_copy(g_raw + 0x38, seed, 128);
        u32 s = 0;
        for (u32 i = 0; i < 0xAB; i++) s += g_raw[0x0D + i];
        g_raw[0x0C] = (u8)(s & 0xFFu);

        encode_data3(g_raw, g_data3);
        mem_copy(g_scode, cand, 16);
        g_allowed_days = days;
        g_remaining_days = rem;
        g_elapsed_days = ed;
        g_iters = it;
        g_expected_status = 0x90000000u | rem;
        return 1;
    }
    return 0;
}

/* ---------- file output ---------- */
static int write_file_join(const char *dir, const char *name, const u8 *data, u32 len) {
    char path[520];
    u32 n = 0;
    while (dir[n] && n < 460) { path[n] = dir[n]; n++; }
    if (n == 0) { path[n++] = '.'; }
    path[n] = 0;
    CreateDirectoryA(path, NULL);
    if (path[n - 1] != '\\' && path[n - 1] != '/') path[n++] = '\\';
    u32 i = 0;
    while (name[i] && n < sizeof(path) - 1) path[n++] = name[i++];
    path[n] = 0;
    HANDLE h = CreateFileA(path, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (h == (HANDLE)-1) return 0;
    DWORD w = 0;
    int ok = WriteFile(h, data, len, &w, NULL) && w == len;
    CloseHandle(h);
    return ok;
}

static int write_lic_txt(const char *dir) {
    char buf[1024];
    u32 p = 0;
    const char *lines[] = {
        "mode=permanent\r\nflag=0x84\r\nprefix=0x58\r\nalgorithm=N_srv pow(seed,17)\r\n"
    };
    while (lines[0][p]) { buf[p] = lines[0][p]; p++; }
    const char *keys[] = { "scode_hex=", "data3_hex=" };
    const u8 *vals[] = { g_scode, g_data3 };
    u32 lens[] = { 16, 184 };
    for (int k = 0; k < 2; k++) {
        const char *s = keys[k];
        while (*s) buf[p++] = *s++;
        for (u32 i = 0; i < lens[k]; i++) {
            static const char hx[] = "0123456789abcdef";
            buf[p++] = hx[vals[k][i] >> 4];
            buf[p++] = hx[vals[k][i] & 15];
        }
        buf[p++] = '\r'; buf[p++] = '\n';
    }
    const char *k2 = "allowed_days=";
    while (*k2) buf[p++] = *k2++;
    char t[12]; int tn = 0; u32 v = g_allowed_days;
    if (!v) t[tn++] = '0'; while (v) { t[tn++] = (char)('0' + v % 10); v /= 10; }
    while (tn--) buf[p++] = t[tn];
    const char *k3 = "\r\nremaining_days=";
    while (*k3) buf[p++] = *k3++;
    tn = 0; v = g_remaining_days;
    if (!v) t[tn++] = '0'; while (v) { t[tn++] = (char)('0' + v % 10); v /= 10; }
    while (tn--) buf[p++] = t[tn];
    const char *k4 = "\r\nexpected_status=0x9000";
    while (*k4) buf[p++] = *k4++;
    {
        static const char hx[] = "0123456789abcdef";
        u32 r = g_expected_status & 0xFFFFu;
        buf[p++] = hx[(r >> 12) & 15]; buf[p++] = hx[(r >> 8) & 15];
        buf[p++] = hx[(r >> 4) & 15]; buf[p++] = hx[r & 15];
    }
    buf[p++] = '\r'; buf[p++] = '\n';
    return write_file_join(dir, "lic.txt", (const u8*)buf, p)
        && write_file_join(dir, "scode.bin", g_scode, 16)
        && write_file_join(dir, "data3.bin", g_data3, 184)
        && write_file_join(dir, "data3_raw.bin", g_raw, 184);
}

/* ---------- registry install ---------- */
static LONG install_registry(void) {
    HKEY h = NULL;
    DWORD disp = 0;
    LONG r = RegCreateKeyExA(HKEY_LOCAL_MACHINE, PARAMS_KEY, 0, NULL, 0,
                             KEY_SET_VALUE | KEY_QUERY_VALUE, NULL, &h, &disp);
    if (r != 0) return r;
    LONG r1 = RegSetValueExA(h, "Data3", 0, REG_BINARY, g_data3, 184);
    LONG r2 = RegSetValueExA(h, "Scode", 0, REG_BINARY, g_scode, 16);
    RegDeleteValueA(h, "Info");
    RegCloseKey(h);
    if (r1 != 0) return r1;
    if (r2 != 0) return r2;
    return 0;
}

/* ---------- command line ---------- */
static const char *next_arg(const char **pp, char *dst, u32 max) {
    const char *p = *pp;
    while (*p == ' ' || *p == '\t') p++;
    if (!*p) { *pp = p; return NULL; }
    u32 n = 0;
    if (*p == '"') {
        p++;
        while (*p && *p != '"') { if (n + 1 < max) dst[n++] = *p; p++; }
        if (*p == '"') p++;
    } else {
        while (*p && *p != ' ' && *p != '\t') { if (n + 1 < max) dst[n++] = *p; p++; }
    }
    dst[n] = 0;
    *pp = p;
    return dst;
}

static u32 run(void) {
    char a0[512], a1[512], a2[512];
    const char *p = GetCommandLineA();
    if (!next_arg(&p, a0, sizeof(a0))) a0[0] = 0;
    a1[0] = 0; a2[0] = 0;
    next_arg(&p, a1, sizeof(a1));
    next_arg(&p, a2, sizeof(a2));

    int do_install = 1;
    const char *gendir = NULL;
    if (str_eq(a1, "--help") || str_eq(a1, "-h") || str_eq(a1, "/?")) {
        out_str("PrimoCache Server 4.4.1 RegGen (x86, XP compatible)\r\n");
        out_str("Usage:\r\n");
        out_str("  PrimoCache_Srv_4.4.1_RegGen.exe                 generate license and install to registry\r\n");
        out_str("  PrimoCache_Srv_4.4.1_RegGen.exe --install       same as above\r\n");
        out_str("  PrimoCache_Srv_4.4.1_RegGen.exe --gen [DIR]     only write scode.bin/data3.bin/data3_raw.bin/lic.txt\r\n");
        out_str("Registry: HKLM\\SYSTEM\\CurrentControlSet\\Services\\FancyCcV\\Parameters (Data3, Scode; delete Info)\r\n");
        out_str("Reboot Windows after install to let the FancyCcV boot filter driver apply the license.\r\n");
        out_flush();
        return 0;
    }
    if (str_eq(a1, "--gen")) {
        do_install = 0;
        gendir = a2[0] ? a2 : ".";
    } else if (str_eq(a1, "--install")) {
        do_install = 1;
    } else if (a1[0]) {
        out_str("Unknown option: "); out_str(a1); out_str("\r\n"); out_flush();
        return 1;
    }

    seed_rng();
    mont_init();
    out_str("Generating PrimoCache Server 4.4.1 license ...\r\n");
    if (!generate_license()) {
        out_str("ERROR: no candidate found\r\n"); out_flush();
        return 2;
    }
    out_str("OK  iterations="); out_dec(g_iters);
    out_str(" allowed_days="); out_dec(g_allowed_days);
    out_str(" remaining_days="); out_dec(g_remaining_days);
    out_str("\r\nScode="); out_hex(g_scode, 16);
    out_str("\r\nData3="); out_hex(g_data3, 184);
    out_str("\r\nExpected Info status=0x");
    {
        static const char hx[] = "0123456789abcdef";
        out_ch(hx[(g_expected_status >> 28) & 15]); out_ch(hx[(g_expected_status >> 24) & 15]);
        out_ch(hx[(g_expected_status >> 20) & 15]); out_ch(hx[(g_expected_status >> 16) & 15]);
        out_ch(hx[(g_expected_status >> 12) & 15]); out_ch(hx[(g_expected_status >> 8) & 15]);
        out_ch(hx[(g_expected_status >> 4) & 15]); out_ch(hx[g_expected_status & 15]);
    }
    out_str("\r\n");

    if (!do_install) {
        if (!write_lic_txt(gendir)) {
            out_str("ERROR: failed to write license files\r\n"); out_flush();
            return 3;
        }
        out_str("Files written to: "); out_str(gendir); out_str("\r\n");
        out_flush();
        return 0;
    }

    LONG rr = install_registry();
    if (rr != 0) {
        out_str("ERROR: registry write failed, code="); out_dec((u32)rr);
        out_str(" (run as Administrator)\r\n"); out_flush();
        return 4;
    }
    out_str("INSTALLED to HKLM\\SYSTEM\\CurrentControlSet\\Services\\FancyCcV\\Parameters\r\n");
    out_str("Please restart Windows so the FancyCcV driver applies the new license.\r\n");
    out_flush();
    return 0;
}

void __stdcall entry(void) {
    u32 code = run();
    ExitProcess(code);
}