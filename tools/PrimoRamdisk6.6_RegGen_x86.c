/* Primo Ramdisk 6.6.0 (fancyrd.sys) license generator / installer
 * Lab / interoperability study tool. 32-bit, Windows XP compatible build.
 *
 * Freestanding Win32 program (no CRT): imports only kernel32.dll and advapi32.dll.
 * Build (zig 0.17.1):
 *   PYTHONPATH=<zigpy> python3 -m ziglang cc -target x86-windows-gnu -mcpu=pentium \
 *       -nostdlib -ffreestanding -fno-builtin -fno-stack-protector -O2 -s \
 *       -Wl,--entry=entry -o PrimoRamdisk6.6_RegGen_x86.exe \
 *       PrimoRamdisk6.6_RegGen_x86.c -lkernel32 -ladvapi32
 * Then patch OptionalHeader OS/subsystem version to 5.1 and DllCharacteristics=0.
 *
 * Algorithm (from fancyrd.sys 6.6.0 static analysis / prior verified port):
 *   Data3 = encode(raw 184 bytes)
 *   candidate = seed^17 mod N2  (1024-bit, little-endian bytes)
 *   permanent license: flag raw[0x0E]=0x84, Scode[0]=candidate[0]=0x58
 *   raw[0x1B]=cand[1], raw[0x1F]=cand[12], raw[0x23]=cand[13], raw[0x27]=cand[14]
 *   raw[0x28..0x38]=cand[0..16], raw[0x38..0xB8]=seed
 *   raw[0x16]=0x06 Server edition marker required by rxprd edition check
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
__declspec(dllimport) LONG __stdcall RegOpenKeyExA(HKEY key, const char *sub, DWORD opt, DWORD sam, HKEY *out);
__declspec(dllimport) LONG __stdcall RegQueryValueExA(HKEY key, const char *name, DWORD *rsv,
                                                      DWORD *type, u8 *data, DWORD *len);
__declspec(dllimport) void * __stdcall OpenSCManagerA(const char *machine, const char *db, DWORD access);
__declspec(dllimport) void * __stdcall OpenServiceA(void *scm, const char *name, DWORD access);
__declspec(dllimport) int __stdcall CloseServiceHandle(void *h);
__declspec(dllimport) int __stdcall QueryServiceConfigA(void *svc, void *buf, DWORD size, DWORD *needed);
__declspec(dllimport) int __stdcall ChangeServiceConfigA(void *svc, DWORD type, DWORD start, DWORD errc,
                                                         const char *bin, const char *group, DWORD *tag,
                                                         const char *deps, const char *user,
                                                         const char *pwd, const char *name);
__declspec(dllimport) int __stdcall QueryServiceStatus(void *svc, void *status);
__declspec(dllimport) int __stdcall ControlService(void *svc, DWORD ctrl, void *status);
__declspec(dllimport) int __stdcall StartServiceA(void *svc, DWORD argc, const char **argv);
__declspec(dllimport) void __stdcall Sleep(DWORD ms);
__declspec(dllimport) DWORD __stdcall GetLastError(void);

#define HKEY_LOCAL_MACHINE ((HKEY)0x80000002u)
#define REG_BINARY 3
#define REG_DWORD 4
#define KEY_QUERY_VALUE 1
#define KEY_SET_VALUE 2
#define GENERIC_WRITE 0x40000000u
#define CREATE_ALWAYS 2
#define FILE_ATTRIBUTE_NORMAL 0x80

#define SERVICE_NAME "FancyRd"
#define SC_MANAGER_CONNECT 1
#define SERVICE_QUERY_CONFIG 1
#define SERVICE_CHANGE_CONFIG 2
#define SERVICE_QUERY_STATUS 4
#define SERVICE_START 0x10
#define SERVICE_STOP 0x20
#define SERVICE_NO_CHANGE 0xFFFFFFFFu
#define SERVICE_DISABLED 4
#define SERVICE_CONTROL_STOP 1
#define SERVICE_STOPPED 1
#define SERVICE_START_PENDING 2
#define SERVICE_STOP_PENDING 3
#define SERVICE_RUNNING 4
#define ERROR_SERVICE_ALREADY_RUNNING 1056

typedef struct {
    DWORD dwServiceType;
    DWORD dwStartType;
    DWORD dwErrorControl;
    const char *lpBinaryPathName;
    const char *lpLoadOrderGroup;
    DWORD dwTagId;
    const char *lpDependencies;
    const char *lpServiceStartName;
    const char *lpDisplayName;
} QSVC_CONFIGA;

typedef struct {
    DWORD dwServiceType;
    DWORD dwCurrentState;
    DWORD dwControlsAccepted;
    DWORD dwWin32ExitCode;
    DWORD dwServiceSpecificExitCode;
    DWORD dwCheckPoint;
    DWORD dwWaitHint;
} SVC_STATUS;

#define PARAMS_KEY "SYSTEM\\CurrentControlSet\\Services\\FancyRd\\Parameters"
#define ROMEX_KEY  "SOFTWARE\\Romex Software\\FancyRd"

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
static void out_hex32(u32 v) {
    static const char h[] = "0123456789abcdef";
    for (int i = 28; i >= 0; i -= 4) out_ch(h[(v >> i) & 15]);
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
static u32 parse_u32(const char *s, int *ok) {
    u32 v = 0; int any = 0;
    while (*s == ' ' || *s == '\t') s++;
    while (*s >= '0' && *s <= '9') {
        v = v * 10u + (u32)(*s - '0'); s++; any = 1;
    }
    *ok = any && *s == 0;
    return v;
}

static void mem_zero(void *p, u32 n) { u8 *q = (u8*)p; while (n--) *q++ = 0; }
static void mem_copy(void *d, const void *s, u32 n) {
    u8 *a = (u8*)d; const u8 *b = (const u8*)s;
    while (n--) *a++ = *b++;
}
static int mem_eq(const void *a, const void *b, u32 n) {
    const u8 *x = (const u8*)a, *y = (const u8*)b;
    while (n--) { if (*x++ != *y++) return 0; }
    return 1;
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
/* N2 (little-endian 128 bytes from fancyrd.sys 6.6.0), as 32 LE limbs */
static const u32 N_RD[L] = {
    0x0cd2cb7bu, 0xa81087e1u, 0x2a8477ceu, 0xabe5f83fu,
    0xdb6107fcu, 0xb4d87f6du, 0x8a95636eu, 0x586c8e1au,
    0x77be8b5au, 0xae485224u, 0xa6d1a66eu, 0x1686033cu,
    0xbd81a2a2u, 0xf79df9d5u, 0x9742ede7u, 0x06d66a3au,
    0x22e3b877u, 0x43b9371fu, 0x2d70e1cbu, 0x07d30bd5u,
    0x3985f6f0u, 0x60208277u, 0x9ccc883au, 0xa2352d4bu,
    0x87cdc6c3u, 0x698e5b37u, 0x9cd9d3a7u, 0x98c1d31fu,
    0x2f984756u, 0x572c4abdu, 0x02c9aa75u, 0xc11f45b1u,
};

static const u8 BLACKLIST[160] = {
    0x62,0x56,0xbb,0x4e,0xa9,0x5b,0xc6,0x41,0x63,0xea,0x04,0x4b,0x9d,0x92,0xcf,0x39,
    0x62,0xcc,0x00,0x78,0x29,0xeb,0x1d,0x13,0x2e,0x77,0x3b,0x46,0x95,0x15,0x11,0x39,
    0x62,0xdd,0x50,0xed,0x1b,0x48,0x20,0x11,0x0d,0x91,0x8e,0x23,0x69,0xdc,0xe9,0x39,
    0x62,0xd2,0xff,0x1a,0x0c,0x07,0x59,0x1c,0xe5,0x6b,0xe6,0x49,0x36,0x8c,0x61,0x39,
    0x62,0xd5,0xb9,0xe1,0xed,0xcc,0xd0,0x45,0x2b,0xc6,0x9c,0x45,0x5a,0x9c,0x2c,0x39,
    0x62,0xe4,0x19,0xed,0x05,0x46,0x42,0x64,0x0d,0xed,0x3f,0xaf,0xbd,0x71,0x77,0x39,
    0x61,0x92,0xa6,0x3d,0xf4,0xaf,0xfc,0x65,0x05,0x73,0x55,0xfc,0xf2,0x43,0x45,0x39,
    0x61,0x4e,0x98,0xd8,0x43,0x2d,0xa8,0x6f,0x10,0x84,0x7e,0xcd,0x6a,0xf8,0x41,0x39,
    0x62,0xa3,0xc4,0x4a,0xfe,0x44,0x66,0xc8,0xd0,0xf0,0x96,0x47,0xf8,0x19,0x6f,0x39,
    0x62,0xc8,0x40,0xb9,0xb6,0x57,0x92,0x6f,0x0b,0xc1,0x4c,0x78,0xdc,0xfc,0xdd,0x39,
};

static const u8 CONST16[16] = {
    0xe0,0x9e,0x0a,0xa4,0x8c,0x81,0xc3,0x69,0x58,0x0c,0x83,0xa2,0x6e,0x21,0x7a,0x8e
};

static u32 RR[L];      /* R^2 mod N_RD, R = 2^1024 */
static u32 N0INV;      /* -N_RD[0]^-1 mod 2^32 */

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
    for (int i = 0; i < 6; i++) inv *= 2u - N_RD[0] * inv;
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
        if (carry || geL(x, N_RD)) subL(x, N_RD);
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
            u64 uv2 = (u64)m * (u64)N_RD[j] + (u64)t[j] + carry;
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
    if (tmp[L] || geL(tmp, N_RD)) {
        u32 borrow = 0;
        for (int i = 0; i <= L; i++) {
            u64 d = (u64)tmp[i] - (u64)(i < L ? N_RD[i] : 0u) - borrow;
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
static int g_permanent = 1;
static const char *g_mode = "permanent";
static u8 g_flag = 0x84;
static u8 g_prefix = 0x58;

static u32 elapsed_days_from(u64 issue, u64 now) {
    if (issue == 0 || issue > now) return 0xFFFFFFFFu;
    u32 x = (u32)((now - issue) >> 32);
    u32 hi = (u32)(((u64)x * 0x446F8657ULL) >> 32);
    u32 q = ((x - hi) >> 1) + hi;
    return q >> 7;
}

static int blacklisted(const u8 *blk) {
    u8 y[16];
    for (int i = 0; i < 16; i++) {
        u8 t = (u8)(0x48 + (u8)i + blk[i]);
        y[i] = (u8)(~t);
    }
    for (int j = 0; j < 10; j++) {
        if (mem_eq(y, BLACKLIST + j * 16, 16)) return 1;
    }
    return 0;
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

static int generate_license(u32 max_iter, u32 min_days, u32 min_rem) {
    u8 ft[8];
    u64 now;
    u8 seed[128], cand[128], blk[16];

    GetSystemTimeAsFileTime(ft);
    now = (u64)rd32(ft) | ((u64)rd32(ft + 4) << 32);

    for (u32 it = 1; it <= max_iter; it++) {
        random_bytes(seed, 128);
        seed[127] &= 7;
        pow17(cand, seed);
        if (cand[0] != g_prefix) continue;
        u32 days = (u32)cand[2] | ((u32)cand[3] << 8);
        if (days < min_days) continue;
        u64 issue = (u64)rd32(cand + 4) | ((u64)rd32(cand + 8) << 32);
        u32 ed = elapsed_days_from(issue, now);
        if (ed == 0xFFFFFFFFu || ed >= days) continue;
        u32 rem = days - ed;
        if (rem < min_rem) continue;

        if (g_permanent) {
            int tries = 0;
            do {
                random_bytes(blk, 16);
                blk[3] = cand[1];
                blk[7] = cand[12];
                blk[11] = cand[13];
                blk[15] = cand[14];
                tries++;
            } while (blacklisted(blk) && tries < 16);
            if (blacklisted(blk)) continue;
        } else {
            mem_copy(blk, CONST16, 16);
        }

        mem_zero(g_raw, 184);
        g_raw[0x00] = 0xB8;
        mem_copy(g_raw + 4, cand + 4, 8);
        g_raw[0x0E] = g_flag;
        g_raw[0x10] = cand[2];
        g_raw[0x11] = cand[3];
        g_raw[0x16] = 0x06;              /* Server edition marker needed by rxprd */
        g_raw[0x17] = 0x00;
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
        g_expected_status = (g_permanent ? 0x90000000u : 0u) | rem;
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

static void buf_ch(char *buf, u32 *p, char c) { buf[(*p)++] = c; }
static void buf_str(char *buf, u32 *p, const char *s) { while (*s) buf_ch(buf, p, *s++); }
static void buf_dec(char *buf, u32 *p, u32 v) {
    char t[12]; int n = 0;
    if (!v) t[n++] = '0';
    while (v) { t[n++] = (char)('0' + (v % 10)); v /= 10; }
    while (n--) buf_ch(buf, p, t[n]);
}
static void buf_hex(char *buf, u32 *p, const u8 *b, u32 n) {
    static const char hx[] = "0123456789abcdef";
    for (u32 i = 0; i < n; i++) {
        buf_ch(buf, p, hx[b[i] >> 4]);
        buf_ch(buf, p, hx[b[i] & 15]);
    }
}
static void buf_hex32(char *buf, u32 *p, u32 v) {
    static const char hx[] = "0123456789abcdef";
    for (int i = 28; i >= 0; i -= 4) buf_ch(buf, p, hx[(v >> i) & 15]);
}

static int write_lic_txt(const char *dir) {
    char buf[1024];
    u32 p = 0;
    buf_str(buf, &p, "mode="); buf_str(buf, &p, g_mode); buf_str(buf, &p, "\r\n");
    buf_str(buf, &p, "flag=0x"); buf_hex(buf, &p, &g_flag, 1); buf_str(buf, &p, "\r\n");
    buf_str(buf, &p, "prefix=0x"); buf_hex(buf, &p, &g_prefix, 1); buf_str(buf, &p, "\r\n");
    buf_str(buf, &p, "algorithm=N2 pow(seed,17)\r\n");
    buf_str(buf, &p, "scode_hex="); buf_hex(buf, &p, g_scode, 16); buf_str(buf, &p, "\r\n");
    buf_str(buf, &p, "data3_hex="); buf_hex(buf, &p, g_data3, 184); buf_str(buf, &p, "\r\n");
    buf_str(buf, &p, "allowed_days="); buf_dec(buf, &p, g_allowed_days); buf_str(buf, &p, "\r\n");
    buf_str(buf, &p, "remaining_days="); buf_dec(buf, &p, g_remaining_days); buf_str(buf, &p, "\r\n");
    buf_str(buf, &p, "expected_status=0x"); buf_hex32(buf, &p, g_expected_status); buf_str(buf, &p, "\r\n");
    return write_file_join(dir, "lic.txt", (const u8*)buf, p)
        && write_file_join(dir, "scode.bin", g_scode, 16)
        && write_file_join(dir, "data3.bin", g_data3, 184)
        && write_file_join(dir, "data3_raw.bin", g_raw, 184);
}

/* ---------- registry install / automatic service flow ---------- */
static int read_info_dword(u32 *val) {
    HKEY h = NULL;
    DWORD type = 0, len = 4;
    u32 v = 0;
    if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, PARAMS_KEY, 0, KEY_QUERY_VALUE, &h) != 0) return 0;
    LONG r = RegQueryValueExA(h, "Info", NULL, &type, (u8*)&v, &len);
    RegCloseKey(h);
    if (r != 0 || type != REG_DWORD || len != 4) return 0;
    *val = v;
    return 1;
}

static int set_service_start_type(void *svc, DWORD start_type) {
    return ChangeServiceConfigA(svc, SERVICE_NO_CHANGE, start_type, SERVICE_NO_CHANGE,
                                NULL, NULL, NULL, NULL, NULL, NULL, NULL) != 0;
}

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

    /* Optional user-mode marker read by the GUI: Server Edition = 6 */
    HKEY hk2 = NULL;
    if (RegCreateKeyExA(HKEY_LOCAL_MACHINE, ROMEX_KEY, 0, NULL, 0,
                        KEY_SET_VALUE, NULL, &hk2, &disp) == 0) {
        DWORD ed = 6;
        RegSetValueExA(hk2, "Edition", 0, REG_DWORD, (const u8*)&ed, sizeof(ed));
        RegCloseKey(hk2);
    }
    return 0;
}

static int status_is_valid(u32 v) {
    if (g_permanent) return (v & 0xFFFF0000u) == 0x90000000u;
    return v > 0u && v <= 65535u;
}

/* Full flow: disable service -> stop service -> write license -> restore start type
 * -> start service -> query Info -> print reboot notice. */
static u32 install_full_flow(void) {
    void *scm = OpenSCManagerA(NULL, NULL, SC_MANAGER_CONNECT);
    if (!scm) {
        out_str("ERROR: OpenSCManager failed, code="); out_dec(GetLastError());
        out_str(" (run as Administrator)\r\n"); out_flush();
        return 4;
    }
    void *svc = OpenServiceA(scm, SERVICE_NAME,
                             SERVICE_QUERY_CONFIG | SERVICE_CHANGE_CONFIG |
                             SERVICE_QUERY_STATUS | SERVICE_START | SERVICE_STOP);
    if (!svc) {
        out_str("ERROR: OpenService "); out_str(SERVICE_NAME); out_str(" failed, code=");
        out_dec(GetLastError()); out_str(" (is Primo Ramdisk installed?)\r\n");
        out_flush(); CloseServiceHandle(scm); return 4;
    }

    static char cfg[4096];
    DWORD needed = 0;
    if (!QueryServiceConfigA(svc, cfg, sizeof(cfg), &needed)) {
        out_str("ERROR: QueryServiceConfig failed, code="); out_dec(GetLastError());
        out_str("\r\n"); out_flush();
        CloseServiceHandle(svc); CloseServiceHandle(scm); return 4;
    }
    DWORD orig_start = ((QSVC_CONFIGA*)cfg)->dwStartType;

    SVC_STATUS st;
    mem_zero(&st, sizeof(st));
    int qok = QueryServiceStatus(svc, &st);
    DWORD initial_state = qok ? st.dwCurrentState : 0;
    int was_running = (qok && initial_state == SERVICE_RUNNING);
    out_str("SERVICE_NAME="); out_str(SERVICE_NAME); out_str("\r\n");
    out_str("SERVICE_ORIGINAL_START_TYPE="); out_dec(orig_start);
    out_str(" INITIAL_STATE="); out_dec(initial_state); out_str("\r\n");

    /* 1. Disable the service first so it cannot be auto-started while we edit the license. */
    if (!set_service_start_type(svc, SERVICE_DISABLED)) {
        out_str("ERROR: failed to disable service, code="); out_dec(GetLastError());
        out_str("\r\n"); out_flush();
        CloseServiceHandle(svc); CloseServiceHandle(scm); return 4;
    }
    out_str("STEP1 SERVICE_DISABLED ok\r\n");

    /* 2. Stop the service and wait until STOPPED. */
    DWORD state = initial_state;
    if (qok && state != SERVICE_STOPPED) {
        ControlService(svc, SERVICE_CONTROL_STOP, &st);
        for (int i = 0; i < 40; i++) {
            Sleep(500);
            mem_zero(&st, sizeof(st));
            if (!QueryServiceStatus(svc, &st)) break;
            state = st.dwCurrentState;
            if (state == SERVICE_STOPPED) break;
        }
    }
    int stop_ok = (qok && state == SERVICE_STOPPED);
    if (stop_ok) {
        out_str("STEP2 SERVICE_STOPPED ok\r\n");
    } else {
        out_str("STEP2 SERVICE_STOP_UNSUPPORTED state="); out_dec(state);
        out_str(" fallback=write-and-reboot\r\n");
    }

    /* 3. Write license to registry. */
    LONG rr = install_registry();
    if (rr != 0) {
        set_service_start_type(svc, orig_start);
        if (was_running) StartServiceA(svc, 0, NULL);
        out_str("ERROR: registry write failed, code="); out_dec((u32)rr);
        out_str(" (run as Administrator; service start type restored)\r\n"); out_flush();
        CloseServiceHandle(svc); CloseServiceHandle(scm); return 4;
    }
    out_str("STEP3 REGISTRY_WRITTEN ok\r\n");

    /* 4. Restore original service start type. */
    if (!set_service_start_type(svc, orig_start)) {
        out_str("WARN: failed to restore service start type, code="); out_dec(GetLastError());
        out_str("\r\n");
    } else {
        out_str("STEP4 SERVICE_START_TYPE_RESTORED="); out_dec(orig_start); out_str("\r\n");
    }

    /* 5. Start the service to let the driver verify the license immediately.
     *    If the driver does not support SCM stop (common for boot filter drivers),
     *    it is still running with the old in-memory license; the new registry
     *    license will be picked up on the next boot. */
    mem_zero(&st, sizeof(st));
    qok = QueryServiceStatus(svc, &st);
    state = qok ? st.dwCurrentState : 0;
    if (stop_ok) {
        if (state != SERVICE_RUNNING) {
            int sr = StartServiceA(svc, 0, NULL);
            DWORD se = sr ? 0 : GetLastError();
            if (!sr && se != ERROR_SERVICE_ALREADY_RUNNING) {
                out_str("STEP5 SERVICE_START failed code="); out_dec(se); out_str("\r\n");
            } else {
                out_str("STEP5 SERVICE_START requested\r\n");
            }
            for (int i = 0; i < 40; i++) {
                Sleep(500);
                mem_zero(&st, sizeof(st));
                if (!QueryServiceStatus(svc, &st)) break;
                state = st.dwCurrentState;
                if (state == SERVICE_RUNNING) break;
            }
        }
    } else {
        out_str("STEP5 SKIP_START driver_was_not_stopped state="); out_dec(state);
        out_str(" reboot_required=1\r\n");
    }
    out_str("SERVICE_FINAL_STATE="); out_dec(state); out_str("\r\n");

    /* 6. Query the registration result (Info value written by the driver after load). */
    u32 info = 0;
    int has_info = 0;
    int polls = stop_ok ? 12 : 1;
    for (int i = 0; i < polls; i++) {
        if (read_info_dword(&info)) {
            has_info = 1;
            if (stop_ok && status_is_valid(info)) break;
        }
        if (i + 1 < polls) Sleep(500);
    }
    out_str("INFO_STATUS=");
    if (has_info) { out_str("0x"); out_hex32(info); } else out_str("<absent>");
    out_str(" EXPECTED=0x"); out_hex32(g_expected_status);
    if (stop_ok && has_info && status_is_valid(info)) {
        out_str(" QUERY_RESULT=OK\r\n");
    } else {
        out_str(" QUERY_RESULT=PENDING_REBOOT\r\n");
    }

    if (stop_ok && state == SERVICE_RUNNING && has_info && status_is_valid(info)) {
        out_str("INSTALL_SUCCESS: license is active now (driver RUNNING).\r\n");
    } else {
        out_str("INSTALL_WRITTEN: license was written; driver will apply it on next boot.\r\n");
    }
    out_str("PLEASE RESTART WINDOWS to finish activation cleanly.\r\n");
    out_flush();
    CloseServiceHandle(svc);
    CloseServiceHandle(scm);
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
    char a0[512], tok[512];
    char gendir[512];
    gendir[0] = 0;
    const char *p = GetCommandLineA();
    if (!next_arg(&p, a0, sizeof(a0))) a0[0] = 0;

    int do_install = 1;
    int show_help = 0;
    g_permanent = 1;
    u32 max_iter = 10000000u;
    u32 min_days = 60000u, min_rem = 45000u;
    int set_min_days = 0, set_min_rem = 0;

    while (next_arg(&p, tok, sizeof(tok))) {
        if (str_eq(tok, "--help") || str_eq(tok, "-h") || str_eq(tok, "/?")) {
            show_help = 1;
        } else if (str_eq(tok, "--install")) {
            do_install = 1;
        } else if (str_eq(tok, "--gen")) {
            do_install = 0;
            if (next_arg(&p, gendir, sizeof(gendir)) == NULL) gendir[0] = '.';
        } else if (str_eq(tok, "--mode")) {
            if (next_arg(&p, tok, sizeof(tok))) {
                if (str_eq(tok, "permanent")) g_permanent = 1;
                else if (str_eq(tok, "term")) g_permanent = 0;
                else { out_str("ERROR: --mode must be permanent or term\r\n"); out_flush(); return 1; }
            }
        } else if (str_eq(tok, "--max-iter")) {
            int ok = 0; u32 v = 0;
            if (next_arg(&p, tok, sizeof(tok))) v = parse_u32(tok, &ok);
            if (!ok || v == 0) { out_str("ERROR: bad --max-iter\r\n"); out_flush(); return 1; }
            max_iter = v > 50000000u ? 50000000u : v;
        } else if (str_eq(tok, "--min-days")) {
            int ok = 0; u32 v = 0;
            if (next_arg(&p, tok, sizeof(tok))) v = parse_u32(tok, &ok);
            if (!ok) { out_str("ERROR: bad --min-days\r\n"); out_flush(); return 1; }
            min_days = v; set_min_days = 1;
        } else if (str_eq(tok, "--min-rem")) {
            int ok = 0; u32 v = 0;
            if (next_arg(&p, tok, sizeof(tok))) v = parse_u32(tok, &ok);
            if (!ok) { out_str("ERROR: bad --min-rem\r\n"); out_flush(); return 1; }
            min_rem = v; set_min_rem = 1;
        } else if (tok[0]) {
            out_str("ERROR: unknown option: "); out_str(tok); out_str("\r\n"); out_flush();
            return 1;
        }
    }

    if (show_help) {
        out_str("Primo Ramdisk 6.6.0 RegGen (x86, XP compatible, freestanding)\r\n");
        out_str("Usage:\r\n");
        out_str("  PrimoRamdisk6.6_RegGen_x86.exe                full auto: disable/stop FancyRd, write license, restore/start, query info, prompt reboot\r\n");
        out_str("  PrimoRamdisk6.6_RegGen_x86.exe --install      same as above\r\n");
        out_str("  PrimoRamdisk6.6_RegGen_x86.exe --gen [DIR]    only write scode.bin/data3.bin/data3_raw.bin/lic.txt\r\n");
        out_str("Options:\r\n");
        out_str("  --mode permanent|term   license mode (default permanent)\r\n");
        out_str("  --max-iter N            candidate search limit (default 10000000)\r\n");
        out_str("  --min-days N            minimum allowed days (default 60000 permanent)\r\n");
        out_str("  --min-rem N             minimum remaining days (default 45000 permanent)\r\n");
        out_str("Registry: HKLM\\SYSTEM\\CurrentControlSet\\Services\\FancyRd\\Parameters (Data3, Scode; delete Info)\r\n");
        out_str("Automatic install flow handles FancyRd service; reboot Windows when prompted.\r\n");
        out_flush();
        return 0;
    }

    if (g_permanent) {
        g_mode = "permanent"; g_flag = 0x84; g_prefix = 0x58;
        if (!set_min_days) min_days = 60000u;
        if (!set_min_rem) min_rem = 45000u;
    } else {
        g_mode = "term"; g_flag = 0x04; g_prefix = 0x54;
        if (!set_min_days) min_days = 0u;
        if (!set_min_rem) min_rem = 0u;
    }

    seed_rng();
    mont_init();
    out_str("Generating Primo Ramdisk 6.6.0 license ...\r\n");
    if (!generate_license(max_iter, min_days, min_rem)) {
        out_str("ERROR: no candidate found\r\n"); out_flush();
        return 2;
    }
    out_str("OK  mode="); out_str(g_mode);
    out_str(" iterations="); out_dec(g_iters);
    out_str(" allowed_days="); out_dec(g_allowed_days);
    out_str(" remaining_days="); out_dec(g_remaining_days);
    out_str("\r\nFlag=0x"); out_hex(&g_flag, 1);
    out_str("\r\nScode="); out_hex(g_scode, 16);
    out_str("\r\nData3="); out_hex(g_data3, 184);
    out_str("\r\nExpected Info status=0x"); out_hex32(g_expected_status);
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

    return install_full_flow();
}

void __stdcall entry(void) {
    u32 code = run();
    ExitProcess(code);
}