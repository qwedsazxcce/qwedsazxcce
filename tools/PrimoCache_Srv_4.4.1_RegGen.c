/* PrimoCache Server 4.4.1 (rxfcv.sys) license generator / installer
 * Lab / interoperability study tool. 32-bit, Windows XP compatible build.
 *
 * Freestanding Win32 program (no CRT): imports only kernel32.dll, advapi32.dll,
 * shell32.dll.
 * Build (zig 0.17.1):
 *   zig cc -target x86-windows-gnu -mcpu=pentium -nostdlib -ffreestanding \
 *       -fno-builtin -fno-stack-protector -O2 -s \
 *       -Wl,--entry=entry -Wl,--subsystem=console \
 *       -o PrimoCache_Srv_4.4.1_RegGen.exe PrimoCache_Srv_4.4.1_RegGen.c \
 *       -lkernel32 -ladvapi32 -lshell32
 * Then patch the PE optional header: OS/Subsystem version to 5.1,
 * DllCharacteristics to 0.
 *
 * Interaction: self-elevation via ShellExecuteEx runas, banner, key-to-continue,
 * live search heartbeat, 10s countdown exit, log mirror written next to the EXE.
 * In non-interactive pipes the waits and countdown are skipped automatically.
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
/* --- interactive / elevation helpers (XP-safe APIs) --- */
__declspec(dllimport) DWORD __stdcall GetCurrentDirectoryA(DWORD n, char *buf);
__declspec(dllimport) DWORD __stdcall GetModuleFileNameA(void *mod, char *buf, DWORD n);
__declspec(dllimport) int __stdcall GetConsoleMode(HANDLE h, DWORD *mode);
__declspec(dllimport) int __stdcall ReadConsoleInputA(HANDLE h, void *buf, DWORD n, DWORD *read);
__declspec(dllimport) int __stdcall PeekConsoleInputA(HANDLE h, void *buf, DWORD n, DWORD *read);
__declspec(dllimport) int __stdcall FlushConsoleInputBuffer(HANDLE h);
__declspec(dllimport) DWORD __stdcall WaitForSingleObject(HANDLE h, DWORD ms);
__declspec(dllimport) void __stdcall FileTimeToSystemTime(const void *ft, void *st);
__declspec(dllimport) int __stdcall IsUserAnAdmin(void);
__declspec(dllimport) int __stdcall ShellExecuteExA(void *info);
__declspec(dllimport) HANDLE __stdcall CreateMutexA(void *sec, int owned, const char *name);

#define WAIT_TIMEOUT 258u
#define SW_SHOWNORMAL 1
#define SEE_MASK_NOCLOSEPROCESS 0x40u
#define ERROR_ALREADY_EXISTS 183u
#define MUTEX_NAME "PrimoPc44_RegGen_SingleInstance"
#define KEY_EVENT 1u
#define VK_SHIFT 0x10u
#define VK_CONTROL 0x11u
#define VK_MENU 0x12u
#define VK_LSHIFT 0xA0u
#define VK_RSHIFT 0xA1u
#define VK_LCONTROL 0xA2u
#define VK_RCONTROL 0xA3u
#define VK_LMENU 0xA4u
#define VK_RMENU 0xA5u

typedef struct {
    u16 EventType;
    u16 Reserved;
    u32 bKeyDown;
    u16 wRepeatCount;
    u16 wVirtualKeyCode;
    u16 wVirtualScanCode;
    u16 uCharLo;
    u16 uCharHi;
    u32 dwControlKeyState;
} INPUT_RECORD;

typedef struct {
    DWORD cbSize;
    DWORD fMask;
    void *hwnd;
    const char *lpVerb;
    const char *lpFile;
    const char *lpParameters;
    const char *lpDirectory;
    int nShow;
    void *hInstApp;
    void *lpIDList;
    const char *lpClass;
    void *lpShellExecInfo;
    DWORD dwHotKey;
    void *hIcon;
    void *hProcess;
} SHELLEXECUTEINFOA;

typedef struct {
    u16 wYear, wMonth, wDayOfWeek, wDay, wHour, wMinute, wSecond, wMilliseconds;
} SYSTEMTIME_LOCAL;

#define HKEY_LOCAL_MACHINE ((HKEY)0x80000002u)
#define REG_BINARY 3
#define REG_DWORD 4
#define KEY_QUERY_VALUE 1
#define KEY_SET_VALUE 2
#define GENERIC_WRITE 0x40000000u
#define CREATE_ALWAYS 2
#define FILE_ATTRIBUTE_NORMAL 0x80

#define PARAMS_KEY "SYSTEM\\CurrentControlSet\\Services\\FancyCcV\\Parameters"

#define SERVICE_NAME "FancyCcV"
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

/* ---------- tiny string / output helpers ---------- */
static char g_out[8192];
static u32 g_outlen;

/* full-run log mirror, dumped to a file on exit so errors remain copyable */
static char g_log[65536];
static u32 g_loglen;
static int g_interactive;   /* stdin/stdout attached to a real console */
static int g_is_admin;
static int g_elevated;     /* internal: already relaunched by self */

static void log_append(const char *s) {
    while (*s) {
        if (g_loglen < sizeof(g_log) - 1) g_log[g_loglen++] = *s++;
        else break;
    }
}

static void out_reset(void) { g_outlen = 0; }
static void out_ch(char c) { if (g_outlen < sizeof(g_out)) g_out[g_outlen++] = c; }
static void out_str(const char *s) { while (*s) out_ch(*s++); }
static void out_hexbyte(u8 b) {
    static const char h[] = "0123456789abcdef";
    out_ch(h[b >> 4]); out_ch(h[b & 15]);
}
static void out_hex(const u8 *p, u32 n) { for (u32 i = 0; i < n; i++) out_hexbyte(p[i]); }
static void out_hex32(u32 v) {
    static const char h[] = "0123456789abcdef";
    for (int i = 28; i >= 0; i -= 4) out_ch(h[(v >> i) & 15]);
}
static void out_dec(u32 v) {
    char t[12]; int n = 0;
    if (!v) { out_ch('0'); return; }
    while (v) { t[n++] = (char)('0' + (v % 10)); v /= 10; }
    while (n--) out_ch(t[n]);
}
static void out_flush(void) {
    DWORD w = 0;
    HANDLE h = GetStdHandle((DWORD)-11); /* STD_OUTPUT_HANDLE */
    if (g_outlen) {
        log_append(g_out);
        WriteFile(h, g_out, g_outlen, &w, NULL);
    }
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
        if ((it % 250000u) == 0) {
            out_str("SEARCHING iterations="); out_dec(it); out_str("\r\n"); out_flush();
        }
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
    return 0;
}

static int status_is_valid(u32 v) {
    return (v & 0xFFFF0000u) == 0x90000000u;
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
        out_dec(GetLastError());
        out_str(" (service does not exist: install the official PrimoCache Server 4.4.1 setup first, then run this tool again)\r\n");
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

/* ---------- interaction / elevation layer ---------- */
static void detect_context(void) {
    DWORD mode = 0;
    HANDLE in = GetStdHandle((DWORD)-10);
    HANDLE out = GetStdHandle((DWORD)-11);
    g_interactive = (in && in != (HANDLE)-1 && GetConsoleMode(in, &mode))
                  && (out && out != (HANDLE)-1 && GetConsoleMode(out, &mode));
    g_is_admin = IsUserAnAdmin() != 0;
}

static void banner(const char *title, const char *steps) {
    out_str("========================================\r\n");
    out_str(title); out_str("\r\n");
    out_str("========================================\r\n");
    out_str(steps);
    out_flush();
}

static int is_modifier_key(u16 vk) {
    return vk == VK_SHIFT || vk == VK_CONTROL || vk == VK_MENU ||
           vk == VK_LSHIFT || vk == VK_RSHIFT || vk == VK_LCONTROL ||
           vk == VK_RCONTROL || vk == VK_LMENU || vk == VK_RMENU;
}

static void wait_key(const char *prompt) {
    if (!g_interactive) return;
    out_str(prompt); out_flush();
    INPUT_RECORD ir; DWORD rd = 0;
    HANDLE in = GetStdHandle((DWORD)-10);
    while (ReadConsoleInputA(in, &ir, 1, &rd)) {
        if (ir.EventType == KEY_EVENT && ir.bKeyDown && !is_modifier_key(ir.wVirtualKeyCode))
            break;
    }
}

static void countdown_exit(u32 seconds) {
    if (!g_interactive) return;
    HANDLE in = GetStdHandle((DWORD)-10);
    FlushConsoleInputBuffer(in);   /* drop key-up / mouse leftovers so the countdown really shows */
    for (u32 i = seconds; i > 0; i--) {
        out_str("Will exit in "); out_dec(i);
        out_str(" second(s). Press any key to exit now...\r\n"); out_flush();
        if (WaitForSingleObject(in, 1000) != WAIT_TIMEOUT) {
            INPUT_RECORD ir; DWORD rd = 0;
            while (PeekConsoleInputA(in, &ir, 1, &rd) && rd) {
                ReadConsoleInputA(in, &ir, 1, &rd);
                if (ir.EventType == KEY_EVENT && ir.bKeyDown && !is_modifier_key(ir.wVirtualKeyCode))
                    return;   /* real key press: exit now; mouse events are ignored */
            }
        }
    }
}

/* success waits 10s, failure/error holds 30s so the message can be read or copied */
static void finish_pause(u32 rc) {
    countdown_exit(rc == 0 ? 10u : 30u);
}

/* Single-instance guard. Called only by the process that will actually do the
 * work (after self-elevation), never by the pre-elevation launcher: the
 * launcher exits only after the elevated copy is created, so checking the
 * mutex before elevation would make the elevated child trip over its parent. */
static void check_single_instance(void) {
    HANDLE h = CreateMutexA(NULL, 0, MUTEX_NAME);
    if (h && GetLastError() == ERROR_ALREADY_EXISTS) {
        detect_context();
        out_str("Another instance of this registration tool is already running.\r\n");
        out_str("This window will exit.\r\n");
        out_flush();
        finish_pause(5);
        ExitProcess(5);
    }
}

static void u16_4(char *dst, u32 *p, u16 v) {
    char t[5]; int n = 0;
    if (!v) t[n++] = '0';
    while (v) { t[n++] = (char)('0' + v % 10); v /= 10; }
    while (n < 4) t[n++] = '0';
    while (n--) dst[(*p)++] = t[n];
}

static void write_log_file(const char *tag) {
    static char self[520], dir[520], path[580], ts[24];
    self[0] = 0; dir[0] = 0; ts[0] = 0;
    GetModuleFileNameA(NULL, self, sizeof(self));
    u32 n = 0, slash = 0;
    while (self[n] && n < sizeof(dir) - 1) {
        if (self[n] == '\\') slash = n;
        dir[n] = self[n]; n++;
    }
    dir[slash] = 0;

    u8 ft[8]; GetSystemTimeAsFileTime(ft);
    SYSTEMTIME_LOCAL st; mem_zero(&st, sizeof(st));
    FileTimeToSystemTime(ft, &st);
    u32 tp = 0;
    u16_4(ts, &tp, st.wYear); u16_4(ts, &tp, st.wMonth); u16_4(ts, &tp, st.wDay);
    ts[tp++] = '_';
    u16_4(ts, &tp, st.wHour); u16_4(ts, &tp, st.wMinute); u16_4(ts, &tp, st.wSecond);
    ts[tp] = 0;

    u32 pp = 0;
    for (u32 i = 0; i < n && dir[i]; i++) path[pp++] = dir[i];
    path[pp++] = '\\';
    const char *pre = "reglog_";
    while (*pre) path[pp++] = *pre++;
    while (*tag) path[pp++] = *tag++;
    path[pp++] = '_';
    for (u32 i = 0; i < tp; i++) path[pp++] = ts[i];
    const char *ext = ".txt";
    while (*ext) path[pp++] = *ext++;
    path[pp] = 0;

    CreateDirectoryA(dir, NULL);
    HANDLE h = CreateFileA(path, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS,
                           FILE_ATTRIBUTE_NORMAL, NULL);
    if (h == (HANDLE)-1) return;
    DWORD w = 0;
    if (g_loglen) WriteFile(h, g_log, g_loglen, &w, NULL);
    CloseHandle(h);
}

static int relaunch_as_admin(const char *tail) {
    static char self[520], dir[520], full[1024];
    self[0] = 0; dir[0] = 0; full[0] = 0;
    GetModuleFileNameA(NULL, self, sizeof(self));
    u32 n = 0, slash = 0;
    while (self[n] && n < sizeof(dir) - 1) {
        if (self[n] == '\\') slash = n;
        dir[n] = self[n]; n++;
    }
    dir[slash] = 0;

    u32 pp = 0;
    if (tail) while (*tail && pp < sizeof(full) - 32) full[pp++] = *tail++;
    const char *mark = " --elevated";
    while (*mark) full[pp++] = *mark++;
    full[pp] = 0;

    SHELLEXECUTEINFOA si; mem_zero(&si, sizeof(si));
    si.cbSize = sizeof(si);
    si.fMask = SEE_MASK_NOCLOSEPROCESS;
    si.lpVerb = "runas";
    si.lpFile = self;
    si.lpParameters = full;
    si.lpDirectory = dir;
    si.nShow = SW_SHOWNORMAL;
    if (!ShellExecuteExA(&si)) {
        out_str("ERROR: self-elevation failed (code="); out_dec(GetLastError());
        out_str("). Please right-click the EXE and choose 'Run as administrator'.\r\n");
        out_flush();
        return 1;
    }
    if (si.hProcess) CloseHandle(si.hProcess);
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
    const char *tail = p;            /* original trailing args, for elevation relaunch */
    a1[0] = 0; a2[0] = 0;
    next_arg(&p, a1, sizeof(a1));
    next_arg(&p, a2, sizeof(a2));

    detect_context();

    int do_install = 1;
    const char *gendir = NULL;

    if (str_eq(a1, "--elevated")) { g_elevated = 1; a1[0] = 0; }
    else if (str_eq(a1, "--install") && str_eq(a2, "--elevated")) { g_elevated = 1; a2[0] = 0; }

    if (str_eq(a1, "--help") || str_eq(a1, "-h") || str_eq(a1, "/?")) {
        out_str("PrimoCache Server 4.4.1 RegGen (x86, XP compatible)\r\n");
        out_str("Usage:\r\n");
        out_str("  PrimoCache_Srv_4.4.1_RegGen.exe                 full auto: disable/stop FancyCcV, write license, restore/start, query info, prompt reboot\r\n");
        out_str("  PrimoCache_Srv_4.4.1_RegGen.exe --install       same as above\r\n");
        out_str("  PrimoCache_Srv_4.4.1_RegGen.exe --gen [DIR]     only write scode.bin/data3.bin/data3_raw.bin/lic.txt\r\n");
        out_str("Registry: HKLM\\SYSTEM\\CurrentControlSet\\Services\\FancyCcV\\Parameters (Data3, Scode; delete Info)\r\n");
        out_str("Automatic install flow handles FancyCcV service; reboot Windows when prompted.\r\n");
        out_flush();
        write_log_file("pcs");
        finish_pause(0);
        return 0;
    }
    if (str_eq(a1, "--gen")) {
        do_install = 0;
        gendir = a2[0] ? a2 : ".";
    } else if (str_eq(a1, "--install")) {
        do_install = 1;
    } else if (a1[0]) {
        out_str("Unknown option: "); out_str(a1); out_str("\r\n"); out_flush();
        write_log_file("pcs");
        finish_pause(1);
        return 1;
    }

    if (do_install) {
        if (!g_is_admin) {
            if (!g_elevated) {
                out_str("Administrator rights are required to modify the service and registry.\r\n");
                out_str("Requesting elevation ...\r\n");
                out_flush();
                if (!relaunch_as_admin(tail)) {
                    ExitProcess(0);   /* elevated copy takes over; this window closes */
                }
                write_log_file("pcs");
                finish_pause(4);
                return 4;
            }
            out_str("WARN: not running as Administrator; later steps may fail.\r\n");
            out_flush();
        }
        check_single_instance();
        banner("PrimoCache Server 4.4.1 Registration Tool",
               "This tool will: temporarily disable service FancyCcV -> stop it ->\r\n"
               "write the license -> restore startup type -> reload driver -> verify status.\r\n"
               "Do not close this window while it is running.\r\n\r\n");
        wait_key("Press any key to continue ...\r\n");
    } else {
        check_single_instance();
        out_str("Generating license files only (no service/registry change).\r\n");
        out_flush();
    }

    seed_rng();
    mont_init();
    out_str("Generating PrimoCache Server 4.4.1 license ...\r\n");
    if (!generate_license()) {
        out_str("ERROR: no candidate found\r\n"); out_flush();
        write_log_file("pcs");
        finish_pause(2);
        return 2;
    }
    out_str("License generated: iterations="); out_dec(g_iters);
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
            write_log_file("pcs");
            finish_pause(3);
            return 3;
        }
        out_str("Files written to: "); out_str(gendir); out_str("\r\n");
        out_flush();
        write_log_file("pcs");
        finish_pause(0);
        return 0;
    }

    u32 rc = install_full_flow();
    write_log_file("pcs");
    finish_pause(rc);
    return rc;
}

void __stdcall entry(void) {
    u32 code = run();
    ExitProcess(code);
}