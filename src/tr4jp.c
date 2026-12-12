/*
 * Tomb Raider: The Last Revelation (GOG 版 tomb4.exe) 日本語化 DLL
 * dinput.dll の代わりに読み込まれ、本物の dinput.dll へ中継しつつ次を行う。
 *   1. ENGLISH.DAT を読むとき TR4JP\JAPANESE.DAT（CP932、XOR なし）を開く
 *   2. PrintString を置き換え、文字列を Windows のフォントで描く（GDI でバックバッファへ）
 *   3. 設定ダイアログの文字列を Unicode で設定し、日本語フォントにする
 *   4. 音声トラック（S_CDPlay）と FMV（Bink）の再生に合わせて TR4JP\SUBTITLE.TXT の字幕を描く
 *   5. XInput コントローラーの入力をキー入力として足す（Controller=0 で止める）
 * tr4jp.ini の Enable=0 で英語に戻る（コントローラーは Enable と別に動く）。
 * ビルド: tools\build_dll.py（clang -c ＋ tools\minilink.py）
 */
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef int BOOL;
typedef void *HANDLE, *HMODULE, *HDC, *HFONT, *HGDIOBJ, *HWND, *HINSTANCE;
typedef long LRESULT;
typedef unsigned int WPARAM;
typedef long LPARAM;
typedef unsigned short WCHAR;
typedef u32 COLORREF;
typedef struct { long cx, cy; } SIZE;
typedef struct {
    long tmHeight, tmAscent, tmDescent, tmInternalLeading, tmExternalLeading, tmAveCharWidth, tmMaxCharWidth,
        tmWeight, tmOverhang, tmDigitizedAspectX, tmDigitizedAspectY;
    WCHAR tmFirstChar, tmLastChar, tmDefaultChar, tmBreakChar;
    u8 tmItalic, tmUnderlined, tmStruckOut, tmPitchAndFamily, tmCharSet;
} TEXTMETRICW;
typedef struct {
    long lfHeight, lfWidth, lfEscapement, lfOrientation, lfWeight;
    u8 lfItalic, lfUnderline, lfStrikeOut, lfCharSet, lfOutPrecision, lfClipPrecision, lfQuality, lfPitchAndFamily;
    WCHAR lfFaceName[32];
} LOGFONTW;
typedef LRESULT(__stdcall *WNDPROC_T)(HWND, u32, WPARAM, LPARAM);
typedef BOOL(__stdcall *ENUMCHILD_T)(HWND, LPARAM);
typedef int(__stdcall *FONTENUM_T)(const LOGFONTW *, const void *, u32, LPARAM);

#define IMP __declspec(dllimport) __stdcall
/* kernel32 */
IMP HMODULE LoadLibraryA(const char *);
IMP void *GetProcAddress(HMODULE, const char *);
IMP u32 GetSystemDirectoryA(char *, u32);
IMP BOOL VirtualProtect(void *, u32, u32, u32 *);
IMP void *VirtualAlloc(void *, u32, u32, u32);
IMP BOOL FlushInstructionCache(HANDLE, const void *, u32);
IMP HANDLE GetCurrentProcess(void);
IMP u32 GetModuleFileNameW(HMODULE, WCHAR *, u32);
IMP HMODULE GetModuleHandleW(const WCHAR *);
IMP u32 GetModuleFileNameA(HMODULE, char *, u32);
IMP u32 GetPrivateProfileIntW(const WCHAR *, const WCHAR *, int, const WCHAR *);
IMP u32 GetPrivateProfileStringW(const WCHAR *, const WCHAR *, const WCHAR *, WCHAR *, u32, const WCHAR *);
IMP u32 GetFileAttributesA(const char *);
IMP int MultiByteToWideChar(u32, u32, const char *, int, WCHAR *, int);
IMP void OutputDebugStringA(const char *);
IMP BOOL DisableThreadLibraryCalls(HMODULE);
IMP HANDLE CreateFileA(const char *, u32, u32, void *, u32, u32, HANDLE);
IMP BOOL ReadFile(HANDLE, void *, u32, u32 *, void *);
IMP BOOL CloseHandle(HANDLE);
IMP u32 GetFileSize(HANDLE, u32 *);
IMP u32 GetTickCount(void);
/* user32 */
IMP LRESULT SendMessageW(HWND, u32, WPARAM, LPARAM);
IMP BOOL EnumChildWindows(HWND, ENUMCHILD_T, LPARAM);
/* gdi32 */
IMP HDC CreateCompatibleDC(HDC);
IMP HFONT CreateFontW(int, int, int, int, int, u32, u32, u32, u32, u32, u32, u32, u32, const WCHAR *);
IMP HGDIOBJ SelectObject(HDC, HGDIOBJ);
IMP BOOL DeleteObject(HGDIOBJ);
IMP BOOL GetTextExtentExPointW(HDC, const WCHAR *, int, int, int *, int *, SIZE *);
IMP BOOL GetTextMetricsW(HDC, TEXTMETRICW *);
IMP int SetBkMode(HDC, int);
IMP COLORREF SetTextColor(HDC, COLORREF);
IMP u32 SetTextAlign(HDC, u32);
IMP BOOL TextOutW(HDC, int, int, const WCHAR *, int);
IMP int SaveDC(HDC);
IMP BOOL RestoreDC(HDC, int);
IMP int IntersectClipRect(HDC, int, int, int, int);
IMP int EnumFontFamiliesExW(HDC, LOGFONTW *, FONTENUM_T, LPARAM, u32);

int _fltused = 1;

void *memset(void *d, int c, unsigned n) { u8 *p = d; while (n--) *p++ = (u8)c; return d; }
void *memcpy(void *d, const void *s, unsigned n) { u8 *p = d; const u8 *q = s; while (n--) *p++ = *q++; return d; }

/* ---- tomb4.exe（GOG 版）のアドレス ---- */
#define A_FILEOPEN      0x473ce0  /* FILE* FileOpen(const char*) */
#define A_FOPEN         0x4a0b4c  /* CRT fopen */
#define A_XORLOOP       0x451661  /* 言語ファイルの XOR 復号ループ */
#define A_XORLOOP_END   0x4516a0
#define A_PRINTSTRING   0x463b50  /* PrintString(x, y, colour, str, flags) */
#define A_SHOWFRAME     0x493f60  /* DXShowFrame() */
#define A_IAT_SENDMSG   0x4a91e0
#define A_IAT_DLGBOX    0x4a91d0
#define A_CDPLAY        0x46e180  /* S_CDPlay(track, mode) cdecl */
#define A_PLAYFMV       0x49c3e0  /* PlayFMV(n) cdecl */
#define A_FMVFRAME_CALL 0x49c62a  /* call FMV の 1 フレーム表示（0x49c350） */
#define A_FMVFRAME      0x49c350
#define G_TRACKNAMES    0x4b06c0  /* char[][64] 音声トラックのファイル名 */
#define G_CDHANDLE      0x4bfe68  /* 再生中の音声ファイル（0 なら停止） */
#define G_CDBUFFER      0x4bfe54  /* IDirectSoundBuffer* */
#define G_FMVSURF       0x7e6e04  /* FMV を写すサーフェス */
#ifndef TR4JP_TEST
#define G_APP           0x7544f4  /* +0x14: バックバッファ */
#define G_WINXMAX       0x753c84  /* short */
#define G_WINYMAX       0x753ca8  /* short */
#define G_WINXMIN       0x753c9c  /* short */
#define G_WINYMIN       0x753c54  /* short */
#define G_SCALE75       0x7f5054  /* 0 以外なら座標と大きさを 0.75 倍 */
#define G_BLINK         0x7e71dc
#define G_FONTCOLOURS   0x4bf704  /* [colour*16+shade] 8 バイトずつ、先頭 dword が D3DCOLOR */
#else
/* テスト用: ゲームの変数の代わり */
static u8 t_app[0x20];
static short t_xmax = 639, t_ymax = 479, t_xmin, t_ymin;
static int t_scale75;
static u8 t_blink;
static u32 t_colours[16 * 16 * 2];
#define G_APP           ((u32)&t_app_ptr)
#define G_WINXMAX       ((u32)&t_xmax)
#define G_WINYMAX       ((u32)&t_ymax)
#define G_WINXMIN       ((u32)&t_xmin)
#define G_WINYMIN       ((u32)&t_ymin)
#define G_SCALE75       ((u32)&t_scale75)
#define G_BLINK         ((u32)&t_blink)
#define G_FONTCOLOURS   ((u32)t_colours)
static u8 *t_app_ptr = t_app;
#endif

static const u8 SIG_FILEOPEN[] = {0x83, 0xec, 0x50, 0x53, 0x56, 0x57, 0xb9, 0x14};
static const u8 SIG_XOR[] = {0x33, 0xf6, 0x8b, 0x0d, 0x74, 0xd2, 0x7f, 0x00};
static const u8 SIG_PRINT[] = {0x83, 0xec, 0x1c, 0x55, 0x8b, 0x6c, 0x24, 0x34};
static const u8 SIG_SHOW[] = {0xa1, 0xf4, 0x44, 0x75, 0x00, 0x8b, 0x40, 0x10};
static const u8 SIG_CDPLAY[] = {0x55, 0x8b, 0xec, 0x6a, 0xff, 0x68, 0x08, 0x93};
static const u8 SIG_PLAYFMV[] = {0x81, 0xec, 0xa0, 0x00, 0x00, 0x00, 0x56, 0xa1};
static const u8 SIG_FMVCALL[] = {0xe8, 0x21, 0xfd, 0xff, 0xff, 0x8b, 0x0d, 0x08};

/* ---- 本物の dinput.dll への中継 ---- */
void *g_real[7];
static const char *const g_realnames[7] = {"DirectInputCreateA", "DirectInputCreateEx", "DirectInputCreateW",
                                           "DllCanUnloadNow", "DllGetClassObject", "DllRegisterServer",
                                           "DllUnregisterServer"};
__asm__(".text\n"
        ".globl _P_DirectInputCreateA\n_P_DirectInputCreateA: jmp *_g_real+0\n"
        ".globl _P_DirectInputCreateEx\n_P_DirectInputCreateEx: jmp *_g_real+4\n"
        ".globl _P_DirectInputCreateW\n_P_DirectInputCreateW: jmp *_g_real+8\n"
        ".globl _P_DllCanUnloadNow\n_P_DllCanUnloadNow: jmp *_g_real+12\n"
        ".globl _P_DllGetClassObject\n_P_DllGetClassObject: jmp *_g_real+16\n"
        ".globl _P_DllRegisterServer\n_P_DllRegisterServer: jmp *_g_real+20\n"
        ".globl _P_DllUnregisterServer\n_P_DllUnregisterServer: jmp *_g_real+24\n");

static void load_real(void)
{
    char path[300];
    u32 n = GetSystemDirectoryA(path, 260);
    const char *t = "\\dinput.dll";
    int i;
    HMODULE h;
    if (n == 0 || n > 260) return;
    for (i = 0; t[i]; i++) path[n + i] = t[i];
    path[n + i] = 0;
    h = LoadLibraryA(path);
    if (!h) return;
    for (i = 0; i < 7; i++) g_real[i] = GetProcAddress(h, g_realnames[i]);
}

/* ---- 小物 ---- */
static int wlen(const WCHAR *s) { int n = 0; while (s[n]) n++; return n; }
static void wcopy(WCHAR *d, const WCHAR *s, int max) { int i = 0; while (s[i] && i < max - 1) { d[i] = s[i]; i++; } d[i] = 0; }
static int weq(const WCHAR *a, const WCHAR *b)
{
    while (*a && *b) {
        WCHAR x = *a++, y = *b++;
        if (x >= 'a' && x <= 'z') x -= 32;
        if (y >= 'a' && y <= 'z') y -= 32;
        if (x != y) return 0;
    }
    return *a == *b;
}
static int streqi(const char *a, const char *b)
{
    while (*a && *b) {
        char x = *a++, y = *b++;
        if (x >= 'a' && x <= 'z') x -= 32;
        if (y >= 'a' && y <= 'z') y -= 32;
        if (x != y) return 0;
    }
    return *a == *b;
}
static int same(const void *a, const void *b, int n) { const u8 *p = a, *q = b; while (n--) if (*p++ != *q++) return 0; return 1; }

static u8 *g_tramp; /* 実行可能な小領域 */
static int g_tramp_used;

static void write_jmp(u32 at, const void *to)
{
    u32 old;
    VirtualProtect((void *)at, 5, 0x40, &old);
    *(u8 *)at = 0xe9;
    *(int *)(at + 1) = (int)((u32)to - (at + 5));
    VirtualProtect((void *)at, 5, old, &old);
    FlushInstructionCache(GetCurrentProcess(), (void *)at, 5);
}
static void write_call_rel(u32 at, const void *to) /* call rel32 の行き先だけ書き換える */
{
    u32 old;
    VirtualProtect((void *)(at + 1), 4, 0x40, &old);
    *(int *)(at + 1) = (int)((u32)to - (at + 5));
    VirtualProtect((void *)(at + 1), 4, old, &old);
    FlushInstructionCache(GetCurrentProcess(), (void *)at, 5);
}
/* 先頭 n バイトを写して元へ戻る踏み台を作る（相対命令を含まないこと） */
static void *make_tramp(u32 at, int n)
{
    u8 *t = g_tramp + g_tramp_used;
    memcpy(t, (void *)at, n);
    t[n] = 0xe9;
    *(int *)(t + n + 1) = (int)((at + n) - ((u32)t + n + 5));
    g_tramp_used += (n + 5 + 15) & ~15;
    return t;
}

/* ---- 設定 ---- */
static int g_enabled;
static WCHAR g_ini[300];
static WCHAR g_face[32];
static int g_scale = 100;  /* 文字の大きさ（%） */
static int g_outline = 1;
static int g_weight = 500;
static int g_subs = 1;        /* 字幕を出す */
static int g_subscale = 100;  /* 字幕の大きさ（%） */
static char g_datpath[300] = "TR4JP\\JAPANESE.DAT";

/* ---- ファイル差し替え ---- */
typedef void *(__cdecl *FOPEN_T)(const char *, const char *);
static void *__cdecl my_fileopen(const char *name)
{
    const char *base = name, *p;
    for (p = name; *p; p++)
        if (*p == '\\' || *p == '/' || *p == ':') base = p + 1;
    if (streqi(base, "ENGLISH.DAT")) name = g_datpath;
    return ((FOPEN_T)A_FOPEN)(name, "rb");
}

/* ---- フォント ---- */
static HDC g_mdc;
typedef struct { int em; HFONT font; int ascent, height; } FONTSLOT;
static FONTSLOT g_fonts[8];
static int g_nfonts;

static int __stdcall font_found(const LOGFONTW *lf, const void *tm, u32 type, LPARAM lp)
{
    (void)lf; (void)tm; (void)type;
    *(int *)lp = 1;
    return 0;
}
static int font_exists(const WCHAR *face)
{
    LOGFONTW lf;
    int found = 0;
    if (!face[0]) return 0;
    memset(&lf, 0, sizeof lf);
    lf.lfCharSet = 1; /* DEFAULT_CHARSET */
    wcopy(lf.lfFaceName, face, 32);
    EnumFontFamiliesExW(g_mdc, &lf, font_found, (LPARAM)&found, 0);
    return found;
}
static void choose_face(void)
{
    static const WCHAR *const cands[] = {
        L"BIZ UDPゴシック", L"BIZ UDPGothic", L"游ゴシック", L"Yu Gothic", L"Yu Gothic UI",
        L"ＭＳ ゴシック", L"MS Gothic", 0};
    int i;
    if (font_exists(g_face)) return;
    for (i = 0; cands[i]; i++)
        if (font_exists(cands[i])) { wcopy(g_face, cands[i], 32); return; }
    wcopy(g_face, L"MS Gothic", 32);
}
static FONTSLOT *get_font(int em)
{
    int i;
    TEXTMETRICW tm;
    FONTSLOT *f;
    if (em < 6) em = 6;
    for (i = 0; i < g_nfonts; i++)
        if (g_fonts[i].em == em) return &g_fonts[i];
    if (g_nfonts == 8) { /* 古いものを捨てる */
        DeleteObject(g_fonts[0].font);
        for (i = 1; i < 8; i++) g_fonts[i - 1] = g_fonts[i];
        g_nfonts = 7;
    }
    f = &g_fonts[g_nfonts++];
    f->em = em;
    f->font = CreateFontW(-em, 0, 0, 0, g_weight, 0, 0, 0, 1, 0, 0, 4 /* ANTIALIASED_QUALITY */, 0, g_face);
    SelectObject(g_mdc, f->font);
    GetTextMetricsW(g_mdc, &tm);
    f->ascent = tm.tmAscent;
    f->height = tm.tmHeight;
    return f;
}

/* ---- 描画待ちの文字列 ---- */
typedef struct { short x, y, w, colour; short em, off, len, pad; } ENTRY;
#define MAXENT 512
#define POOL 16384
static ENTRY g_ent[MAXENT];
static int g_nent;
static WCHAR g_pool[POOL];
static int g_npool;

/* 行頭禁則・行末禁則 */
static int no_head(WCHAR c)
{
    static const WCHAR s[] = L"、。，．・：；？！ー－）」』】〕｝〉》…‥ぁぃぅぇぉっゃゅょゎァィゥェォッャュョヮヵヶ々ゝゞヽヾ）],.!?:;%";
    int i;
    for (i = 0; s[i]; i++) if (s[i] == c) return 1;
    return 0;
}
static int no_tail(WCHAR c)
{
    static const WCHAR s[] = L"（「『【〔｛〈《([{";
    int i;
    for (i = 0; s[i]; i++) if (s[i] == c) return 1;
    return 0;
}
static int is_kata(WCHAR c) { return (c >= 0x30a1 && c <= 0x30fa) || c == 0x30fc; } /* カタカナ語（・は除く） */
static int is_punct(WCHAR c) { return c == 0x3001 || c == 0x3002 || c == 0xff01 || c == 0xff1f || c == 0x2026; } /* 、。！？… */
static int is_word(WCHAR c) { return (c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == '\'' || c == '-'; }

static void push_entry(int x, int y, int w, int colour, int em, const WCHAR *s, int n)
{
    ENTRY *e;
    if (n <= 0 || g_nent >= MAXENT || g_npool + n > POOL) return;
    e = &g_ent[g_nent++];
    e->x = (short)x; e->y = (short)y; e->w = (short)w; e->colour = (short)colour; e->em = (short)em;
    e->off = (short)g_npool; e->len = (short)n;
    memcpy(g_pool + g_npool, s, n * 2);
    g_npool += n;
}

typedef void(__cdecl *PRINT_T)(int, int, int, const char *, int);
static PRINT_T g_orig_print;

#define MAXLINE 512
static void __cdecl my_printstring(int x, int y, int colour, const char *str, int flags)
{
    /* 1 行ぶんの文字（色・タブ付き） */
    static WCHAR wbuf[MAXLINE];
    static short wcol[MAXLINE];
    static int ext[MAXLINE];
    int W, H, s100, em, X0, Y, lineh, midofs, line = 0;
    const u8 *p = (const u8 *)str;
    FONTSLOT *f;
    int col = colour & 0xff;

    flags &= 0xffff;
    if ((flags & 0x2000) && (*(u8 *)G_BLINK & 0x10)) return;
    if (!str) return;
    { /* 特殊記号（0x14〜0x1f）を含むものは元の描画に任せる */
        const u8 *q;
        for (q = p; *q; q++)
            if (*q >= 0x14 && *q < 0x20) { g_orig_print(x, y, colour, str, flags); return; }
    }
    W = *(short *)G_WINXMAX + 1;
    H = *(short *)G_WINYMAX + 1;
    s100 = *(int *)G_SCALE75 ? 75 : 100;
    em = H * g_scale * s100 / (20 * 100 * 100); /* 基準は画面の高さの 1/20 */
    if (flags & 0x1000) em = em * 85 / 100;
    f = get_font(em);
    SelectObject(g_mdc, f->font);
    lineh = em * 125 / 100;
    X0 = ((short)x + *(short *)G_WINXMIN) * s100 / 100;
    Y = ((short)y + *(short *)G_WINYMIN) * s100 / 100;
    W = W * s100 / 100;
    /* 英字の大文字の上端（y-11）と下端（y+2）の中央 = y-4.5（240 基準） */
    midofs = H * 45 * s100 / (2400 * 100);

    while (*p) {
        int n = 0, start, avail, margin = W * 3 / 100;
        /* 1 行を取り出す */
        while (*p && *p != '\n' && n < MAXLINE - 2) {
            u8 c = *p;
            if (c < 0x14 && c != '\t') { col = c - 1; p++; continue; }
            if (c == '\t') { wbuf[n] = 0x3000; wcol[n++] = -1; p++; continue; } /* タブは全角空白相当 */
            if (((c >= 0x81 && c <= 0x9f) || (c >= 0xe0 && c <= 0xfc)) && p[1]) {
                MultiByteToWideChar(932, 0, (const char *)p, 2, &wbuf[n], 1);
                p += 2;
            } else if (c >= 0x80) {
                MultiByteToWideChar(932, 0, (const char *)p, 1, &wbuf[n], 1);
                p++;
            } else {
                wbuf[n] = c;
                p++;
            }
            wcol[n++] = (short)col;
        }
        if (*p == '\n') p++;
        if (n == 0) { line++; continue; }
        { SIZE sz; GetTextExtentExPointW(g_mdc, wbuf, n, 0, 0, ext, &sz); }
        /* 折り返しの幅 */
        if (flags & 0x8000) avail = W - margin * 2;
        else if (flags & 0x4000) avail = X0 - margin;
        else avail = W - X0 - margin;
        if (avail < em * 4) avail = em * 4;
        start = 0;
        while (start < n) {
            int end = n, base = start ? ext[start - 1] : 0, w, xs, k;
            if (ext[n - 1] - base > avail) {
                int b = start;
                while (b < n && ext[b] - base <= avail) b++;
                end = b;
                /* 禁則と英単語の途中を避ける */
                while (end > start + 1 &&
                       (no_head(wbuf[end]) || no_tail(wbuf[end - 1]) || (is_word(wbuf[end]) && is_word(wbuf[end - 1]))))
                    end--;
                if (end <= start + 1) end = b > start ? b : start + 1;
            }
            w = ext[end - 1] - base;
            xs = X0;
            if (flags & 0x8000) xs -= w / 2;
            else if (flags & 0x4000) xs -= w;
            /* 色ごとに分けて積む */
            k = start;
            while (k < end) {
                int j = k, c = wcol[k], px = xs + (k ? ext[k - 1] : 0) - base, pw;
                while (j < end && wcol[j] == c) j++;
                pw = ext[j - 1] - (k ? ext[k - 1] : 0);
                if (c >= 0) push_entry(px, Y + line * lineh - midofs, pw, c, em, wbuf + k, j - k);
                k = j;
            }
            line++;
            start = end;
            while (start < n && (wbuf[start] == ' ' || wbuf[start] == 0x3000) && wcol[start] >= 0) start++;
        }
    }
}

/* ---- 画面への描画 ---- */
static COLORREF colour_of(int colour, int shade)
{
    u32 c = *(u32 *)(G_FONTCOLOURS + ((colour & 0xff) * 16 + shade) * 8);
    if ((c & 0xffffff) == 0) return 0xe0e0e0;
    return ((c >> 16) & 0xff) | (c & 0xff00) | ((c & 0xff) << 16);
}

typedef long(__stdcall *SURF_GETDC)(void *, HDC *);
typedef long(__stdcall *SURF_RELDC)(void *, HDC);
#define COL_SUB (-2)   /* 字幕（白、太めの縁取り） */
static void *g_override_surf; /* FMV 中は FMV のサーフェスに描く */
static void draw_queue_on(void *surf)
{
    void **vt;
    HDC dc;
    int i;
    if (!g_nent) return;
    if (!surf) { g_nent = g_npool = 0; return; }
    vt = *(void ***)surf;
    if (((SURF_GETDC)vt[0x44 / 4])(surf, &dc) != 0) { g_nent = g_npool = 0; return; }
    SetBkMode(dc, 1);
    SetTextAlign(dc, 0);
    for (i = 0; i < g_nent; i++) {
        ENTRY *e = &g_ent[i];
        FONTSLOT *f = get_font(e->em);
        const WCHAR *s = g_pool + e->off;
        int top = e->y - f->height / 2; /* e->y は文字の縦の中央 */
        int b, d, t;
        SelectObject(dc, f->font);
        if (e->colour == COL_SUB) {
            t = e->em / 12;
            if (t < 1) t = 1;
            SetTextColor(dc, 0x000000);
            for (d = 0; d < 8; d++) {
                static const signed char dx[8] = {-1, 0, 1, -1, 1, -1, 0, 1}, dy[8] = {-1, -1, -1, 0, 0, 1, 1, 1};
                TextOutW(dc, e->x + dx[d] * t, top + dy[d] * t, s, e->len);
            }
            SetTextColor(dc, 0xf4f4f4);
            TextOutW(dc, e->x, top, s, e->len);
            continue;
        }
        if (g_outline) {
            t = e->em / 14;
            if (t < 1) t = 1;
            SetTextColor(dc, 0x101010);
            for (d = 0; d < 8; d++) {
                static const signed char dx[8] = {-1, 0, 1, -1, 1, -1, 0, 1}, dy[8] = {-1, -1, -1, 0, 0, 1, 1, 1};
                TextOutW(dc, e->x + dx[d] * t, top + dy[d] * t, s, e->len);
            }
        }
        /* 縦方向に 4 段のグラデーション（ゲームの色表を使う） */
        for (b = 0; b < 4; b++) {
            int sd = SaveDC(dc);
            int y0 = top + f->height * b / 4, y1 = (b == 3) ? top + f->height + 4 : top + f->height * (b + 1) / 4;
            if (b == 0) y0 = top - 4;
            IntersectClipRect(dc, e->x - 4, y0, e->x + e->w + 8, y1);
            SetTextColor(dc, colour_of(e->colour, 1 + b * 3));
            TextOutW(dc, e->x, top, s, e->len);
            RestoreDC(dc, sd);
        }
    }
    ((SURF_RELDC)vt[0x68 / 4])(surf, dc);
    g_nent = g_npool = 0;
}
static void draw_queue(void)
{
    if (g_override_surf) { draw_queue_on(g_override_surf); return; }
    draw_queue_on(*(void **)(*(u8 **)G_APP + 0x14));
}

/* ---- 字幕 ---- */
/* TR4JP\SUBTITLE.TXT（UTF-8）:
 *   @ファイル名           例: @085_intro.wav、@fmv01.bik
 *   開始秒<TAB>終了秒<TAB>本文   本文中の \n は改行
 *   # で始まる行は注釈 */
typedef struct { int s, e, off, len; } CUE;
typedef struct { char name[28]; int first, count; } SUBGRP;
#define MAXGRP 200
static SUBGRP g_grps[MAXGRP];
static int g_ngrps;
static CUE *g_cues;
static int g_ncues;
static WCHAR *g_subtext;

static int parse_ms(const WCHAR **pp)
{
    const WCHAR *p = *pp;
    int v = 0, frac = 0, div = 1;
    while (*p == ' ') p++;
    while (*p >= '0' && *p <= '9') v = v * 10 + (*p++ - '0');
    if (*p == '.') {
        p++;
        while (*p >= '0' && *p <= '9') { if (div < 1000) { frac = frac * 10 + (*p - '0'); div *= 10; } p++; }
    }
    *pp = p;
    return v * 1000 + frac * 1000 / div;
}
static void load_subtitles(const char *path)
{
    HANDLE f = CreateFileA(path, 0x80000000, 1, 0, 3, 0, 0);
    u32 size, got = 0;
    char *raw;
    WCHAR *w, *p;
    int n, maxc;
    if (f == (HANDLE)-1) return;
    size = GetFileSize(f, 0);
    if (size == 0xffffffff || size > 4 * 1024 * 1024) { CloseHandle(f); return; }
    raw = VirtualAlloc(0, size + 4, 0x3000, 0x04);
    w = VirtualAlloc(0, (size + 4) * 2, 0x3000, 0x04);
    if (!raw || !w) { CloseHandle(f); return; }
    ReadFile(f, raw, size, &got, 0);
    CloseHandle(f);
    n = MultiByteToWideChar(65001, 0, raw, (int)got, w, (int)size + 2);
    w[n] = 0;
    maxc = 1;
    for (p = w; *p; p++) if (*p == '\n') maxc++;
    g_cues = VirtualAlloc(0, maxc * sizeof(CUE), 0x3000, 0x04);
    if (!g_cues) return;
    g_subtext = w;
    p = w;
    if (*p == 0xfeff) p++;
    while (*p) {
        WCHAR *line = p, *e;
        while (*p && *p != '\n') p++;
        e = p;
        if (*p) *p++ = 0;
        if (e > line && e[-1] == '\r') *--e = 0;
        if (line[0] == '@') {
            int i;
            if (g_ngrps >= MAXGRP) continue;
            for (i = 0; i < 27 && line[1 + i]; i++) g_grps[g_ngrps].name[i] = (char)line[1 + i];
            g_grps[g_ngrps].name[i] = 0;
            g_grps[g_ngrps].first = g_ncues;
            g_grps[g_ngrps].count = 0;
            g_ngrps++;
        } else if (line[0] >= '0' && line[0] <= '9' && g_ngrps) {
            const WCHAR *q = line;
            CUE *c = &g_cues[g_ncues];
            WCHAR *t, *o;
            c->s = parse_ms(&q);
            if (*q == '\t') q++;
            c->e = parse_ms(&q);
            if (*q == '\t') q++;
            t = (WCHAR *)q;
            for (o = t; *q; q++) {
                if (q[0] == '\\' && q[1] == 'n') { *o++ = '\n'; q++; }
                else *o++ = *q;
            }
            *o = 0;
            c->off = (int)(t - w);
            c->len = (int)(o - t);
            if (c->len > 0 && c->e > c->s) { g_ncues++; g_grps[g_ngrps - 1].count++; }
        }
    }
}
static SUBGRP *find_group(const char *name)
{
    int i;
    if (!name) return 0;
    for (i = 0; i < g_ngrps; i++)
        if (streqi(g_grps[i].name, name)) return &g_grps[i];
    return 0;
}

/* 字幕 1 つを画面下に中央揃えで積む。行の長さをそろえて折り返し、句読点の後ろを優先する（禁則つき） */
static int bad_break(const WCHAR *s, int i)
{
    return no_head(s[i]) || no_tail(s[i - 1]) || (is_word(s[i]) && is_word(s[i - 1])) || (is_kata(s[i]) && is_kata(s[i - 1]));
}
static int is_hira(WCHAR c) { return c >= 0x3041 && c <= 0x3096; }
static int is_kanji(WCHAR c) { return (c >= 0x4e00 && c <= 0x9fff) || c == 0x3005; }
/* 文節の切れ目らしい位置（ひらがなの後ろに漢字・カタカナ・かっこが来る） */
static int good_break(const WCHAR *s, int i)
{
    return is_hira(s[i - 1]) && (is_kanji(s[i]) || is_kata(s[i]) || s[i] == 0x300c) && !bad_break(s, i);
}
static void push_subtitle(const WCHAR *s, int n, int W, int H, int X0, int Y0)
{
    static int ext[MAXLINE];
    int ls[12], ll[12], lw[12], nl = 0, em, lineh, maxw, i, j, a = 0;
    FONTSLOT *f;
    em = H * g_scale / 100 * g_subscale / (17 * 100);
    if (em < 10) em = 10;
    f = get_font(em);
    SelectObject(g_mdc, f->font);
    maxw = W * 86 / 100;
    lineh = em * 128 / 100;
    while (a < n && nl < 12) {
        int b = a, m, start;
        const WCHAR *p;
        while (b < n && s[b] != '\n') b++;
        m = b - a;
        if (m > MAXLINE) m = MAXLINE;
        p = s + a;
        if (m > 0) {
            SIZE sz;
            GetTextExtentExPointW(g_mdc, p, m, 0, 0, ext, &sz);
            start = 0;
            while (start < m && nl < 12) {
                int base = start ? ext[start - 1] : 0, rem = ext[m - 1] - base, end;
                if (rem <= maxw) end = m;
                else {
                    int left = (rem + maxw - 1) / maxw, target = rem / left, k, best = -1, bd = 1 << 30;
                    k = start;
                    while (k < m && ext[k] - base <= maxw) k++;
                    if (k < start + 1) k = start + 1;
                    end = start;
                    while (end < k && ext[end] - base <= target) end++;
                    for (j = start + 1; j <= k && j < m; j++)
                        if (is_punct(p[j - 1]) && !no_head(p[j])) {
                            int d = ext[j - 1] - base - target;
                            if (d < 0) d = -d;
                            if (d < bd && d <= target * 3 / 10 && rem - (ext[j - 1] - base) <= (left - 1) * maxw) { bd = d; best = j; }
                        }
                    if (best < 0)
                        for (j = start + 1; j <= k && j < m; j++)
                            if (good_break(p, j)) {
                                int d = ext[j - 1] - base - target;
                                if (d < 0) d = -d;
                                if (d < bd && d <= target / 4 && rem - (ext[j - 1] - base) <= (left - 1) * maxw) { bd = d; best = j; }
                            }
                    if (best > 0) end = best;
                    else {
                        if (end < start + 1) end = start + 1;
                        j = end;
                        while (end > start + 1 && bad_break(p, end)) end--;
                        if (end <= start + 1) {
                            end = j;
                            while (end < k && end < m && bad_break(p, end)) end++;
                        }
                    }
                }
                ls[nl] = a + start; ll[nl] = end - start; lw[nl] = ext[end - 1] - base; nl++;
                start = end;
                while (start < m && (p[start] == ' ' || p[start] == 0x3000)) start++;
            }
        }
        a = b + 1;
    }
    for (i = 0; i < nl; i++) {
        int yc = Y0 + H - H * 7 / 100 - (nl - 1 - i) * lineh - lineh / 2;
        push_entry(X0 + (W - lw[i]) / 2, yc, lw[i], COL_SUB, em, s + ls[i], ll[i]);
    }
}
static void show_cues(SUBGRP *g, int ms, int W, int H, int X0, int Y0)
{
    int i;
    if (!g || !g_subs) return;
    for (i = 0; i < g->count; i++) {
        CUE *c = &g_cues[g->first + i];
        if (ms >= c->s && ms < c->e) push_subtitle(g_subtext + c->off, c->len, W, H, X0, Y0);
    }
}

/* 音声トラック: S_CDPlay で計時を始め、バッファが再生中の間だけ時間を進める */
typedef void(__cdecl *CDPLAY_T)(int, int);
static CDPLAY_T g_orig_cdplay;
static volatile int g_cd_req = -1, g_cd_serial;
static int g_cd_seen, g_cd_ms;
static u32 g_cd_last;
static SUBGRP *g_cd_grp;
static void __cdecl my_cdplay(int track, int mode)
{
    g_cd_req = track;
    g_cd_serial++;
    g_orig_cdplay(track, mode);
}
typedef long(__stdcall *DSB_GETSTATUS)(void *, u32 *);
static void update_cd_subtitles(void)
{
    u32 now = GetTickCount(), st = 0;
    void *buf;
    if (g_cd_seen != g_cd_serial) {
        int t = g_cd_req;
        g_cd_seen = g_cd_serial;
        g_cd_ms = 0;
        g_cd_last = now;
        g_cd_grp = (t >= 0 && t < 112) ? find_group((const char *)(G_TRACKNAMES + t * 64)) : 0;
    }
    if (!g_cd_grp) return;
    if (*(int *)G_CDHANDLE == 0) { g_cd_grp = 0; return; }
    buf = *(void **)G_CDBUFFER;
    if (buf) ((DSB_GETSTATUS)(*(void ***)buf)[0x24 / 4])(buf, &st);
    if (st & 1) g_cd_ms += (int)(now - g_cd_last);
    g_cd_last = now;
    show_cues(g_cd_grp, g_cd_ms, *(short *)G_WINXMAX + 1 - *(short *)G_WINXMIN, *(short *)G_WINYMAX + 1 - *(short *)G_WINYMIN,
              *(short *)G_WINXMIN, *(short *)G_WINYMIN);
}

/* FMV: 再生関数で番号と fps を覚え、表示したフレーム数から時刻を出す */
typedef int(__cdecl *PLAYFMV_T)(int);
typedef void(__cdecl *VOIDFN_T)(void);
static PLAYFMV_T g_orig_playfmv;
static SUBGRP *g_fmv_grp;
static int g_fmv_frames, g_fmv_fn = 20, g_fmv_fd = 1;
static int __cdecl my_playfmv(int n)
{
    char name[24] = "fmv\\fmv00.bik";
    int r;
    HANDLE f;
    name[7] = (char)('0' + (n / 10) % 10);
    name[8] = (char)('0' + n % 10);
    g_fmv_grp = find_group(name + 4);
    g_fmv_frames = 0;
    g_fmv_fn = 20; g_fmv_fd = 1;
    f = CreateFileA(name, 0x80000000, 1, 0, 3, 0, 0);
    if (f != (HANDLE)-1) {
        u32 hdr[9], got = 0;
        ReadFile(f, hdr, sizeof hdr, &got, 0);
        CloseHandle(f);
        if (got == sizeof hdr && hdr[7] > 0 && hdr[7] < 1000 && hdr[8] > 0 && hdr[8] < 1000) { g_fmv_fn = hdr[7]; g_fmv_fd = hdr[8]; }
    }
    r = g_orig_playfmv(n);
    g_fmv_grp = 0;
    return r;
}
static void __cdecl my_fmvframe(void)
{
    void *surf = *(void **)G_FMVSURF;
    if (g_fmv_grp) {
        int ms = (int)((double)g_fmv_frames * 1000.0 * g_fmv_fd / g_fmv_fn);
        show_cues(g_fmv_grp, ms, 640, 480, 0, 0);
    }
    g_fmv_frames++;
    g_override_surf = surf;     /* ウィンドウ表示では元の処理の中の DXShowFrame で描かれる */
    ((VOIDFN_T)A_FMVFRAME)();
    g_override_surf = 0;
    if (g_nent) draw_queue_on(surf); /* フルスクリーンでは FMV がプライマリに直接写るので、その後に描く */
}

typedef int(__cdecl *SHOW_T)(void);
static SHOW_T g_orig_show;
static int __cdecl my_showframe(void)
{
    if (!g_override_surf) update_cd_subtitles();
    draw_queue();
    return g_orig_show();
}

/* ---- 設定ダイアログ ---- */
typedef LRESULT(__stdcall *SENDMSG_T)(HWND, u32, WPARAM, LPARAM);
typedef int(__stdcall *DLGBOX_T)(HINSTANCE, const char *, HWND, WNDPROC_T, LPARAM);
static SENDMSG_T g_orig_send;
static DLGBOX_T g_orig_dlgbox;
static WNDPROC_T g_user_dlgproc;
static HFONT g_dlgfont;

static LRESULT __stdcall my_sendmessage(HWND h, u32 msg, WPARAM wp, LPARAM lp)
{
    if ((msg == 0x0c || msg == 0x143 || msg == 0x14a || msg == 0x180 || msg == 0x181) && lp) {
        const u8 *s = (const u8 *)lp;
        int hi = 0, i;
        for (i = 0; s[i] && i < 1000; i++) if (s[i] >= 0x80) hi = 1;
        if (hi) {
            static WCHAR w[1024];
            int n = MultiByteToWideChar(932, 0, (const char *)s, -1, w, 1023);
            if (n > 0) { w[n] = 0; return SendMessageW(h, msg, wp, (LPARAM)w); }
        }
    }
    return g_orig_send(h, msg, wp, lp);
}
static BOOL __stdcall set_font_child(HWND h, LPARAM lp)
{
    SendMessageW(h, 0x30 /* WM_SETFONT */, (WPARAM)lp, 1);
    return 1;
}
static LRESULT __stdcall my_dlgproc(HWND h, u32 msg, WPARAM wp, LPARAM lp)
{
    LRESULT r = g_user_dlgproc(h, msg, wp, lp);
    if (msg == 0x110 /* WM_INITDIALOG */) {
        if (!g_dlgfont) g_dlgfont = CreateFontW(-12, 0, 0, 0, 400, 0, 0, 0, 128, 0, 0, 0, 0, L"MS UI Gothic");
        if (g_dlgfont) EnumChildWindows(h, set_font_child, (LPARAM)g_dlgfont);
    }
    return r;
}
static int __stdcall my_dialogboxparam(HINSTANCE hi, const char *tmpl, HWND parent, WNDPROC_T proc, LPARAM lp)
{
    g_user_dlgproc = proc;
    return g_orig_dlgbox(hi, tmpl, parent, proc ? my_dlgproc : 0, lp);
}

static void patch_iat(u32 at, void *fn, void **orig)
{
    u32 old;
    VirtualProtect((void *)at, 4, 0x04, &old);
    *orig = *(void **)at;
    *(void **)at = fn;
    VirtualProtect((void *)at, 4, old, &old);
}

/* ---- コントローラー（XInput）をキー入力として足す ----
 * ゲームは WinMM のジョイスティックを読むが、ボタンに既定の割り当てがなく、メニューの「戻る」は Esc しかない。
 * キーボードの状態を読んだ直後に、XInput コントローラーの入力を既定のキー（0x4b2bac の表）として足す。
 * メニュー（タイトル・インベントリ）とムービーの間は、ボタンの役割を「決定・戻る」に切り替える。 */
#define A_READKEYS_CALL 0x4778c5  /* S_UpdateInput 内の call ReadKeyboard(keymap) */
#define A_READKEYS      0x4944d0
#define A_UPDINPUT      0x4778b0  /* S_UpdateInput() */
#define A_DOTITLE_CALL  0x451c56  /* DoGameflow 内の call DoTitle(a, b) */
#define A_DOTITLE       0x451e30
#define G_DEFKEYS       0x4b2bac  /* short[18] 既定のキー割り当て（DIK コード） */
static const u32 CALLS_INV[2] = {0x43b7fc, 0x43b8ce}; /* インベントリ内の call S_UpdateInput */
static const u32 CALLS_FMV[2] = {0x49c5e0, 0x49c63d}; /* ムービー再生中の call S_UpdateInput */
typedef struct { u32 packet; u16 buttons; u8 lt, rt; short lx, ly, rx, ry; } XINPUT_STATE;
typedef u32(__stdcall *XGETSTATE_T)(u32, XINPUT_STATE *);
typedef void(__cdecl *READKEYS_T)(u8 *);
typedef int(__cdecl *UPDINPUT_T)(void);
typedef int(__cdecl *DOTITLE_T)(int, int);
static XGETSTATE_T g_xget;
static int g_pad = -1, g_padcfg, g_xtried;
static u32 g_padcheck;
static int g_in_title, g_in_inv, g_in_fmv, g_lastctx;
static u32 g_hold; /* 場面が変わったときに押されていたボタン（離すまで無視） */
enum { K_FWD, K_BACK, K_LEFT, K_RIGHT, K_DUCK, K_SPRINT, K_WALK, K_JUMP, K_ACTION, K_DRAW, K_FLARE, K_LOOK, K_ROLL,
       K_INV, K_STEPL, K_STEPR, K_PAUSE, K_SELECT };
#define XB_UP 0x1
#define XB_DOWN 0x2
#define XB_LEFT 0x4
#define XB_RIGHT 0x8
#define XB_START 0x10
#define XB_BACK 0x20
#define XB_LTHUMB 0x40
#define XB_RTHUMB 0x80
#define XB_LB 0x100
#define XB_RB 0x200
#define XB_A 0x1000
#define XB_B 0x2000
#define XB_X 0x4000
#define XB_Y 0x8000
#define XB_LT 0x10000
#define XB_RT 0x20000
static void press(u8 *km, int k)
{
    short c = ((short *)G_DEFKEYS)[k];
    if (c > 0 && c < 256) km[c] = 0x80;
}
static void pad_inject(u8 *km)
{
    XINPUT_STATE st;
    u32 b, now;
    int i, ctx;
    if (!g_xtried) { /* DllMain の中では読み込まず、最初に入力を読むときに読み込む */
        HMODULE x;
        g_xtried = 1;
        x = LoadLibraryA("xinput1_4.dll");
        if (!x) x = LoadLibraryA("xinput9_1_0.dll");
        if (x) g_xget = (XGETSTATE_T)GetProcAddress(x, "XInputGetState");
    }
    if (!g_xget) return;
    if (g_pad < 0) { /* つながっていないときは 1 秒おきに探す */
        now = GetTickCount();
        if (g_padcheck && now - g_padcheck < 1000) return;
        g_padcheck = now ? now : 1;
        for (i = 0; i < 4; i++) {
            memset(&st, 0, sizeof st);
            if (g_xget(i, &st) == 0) { g_pad = i; break; }
        }
        if (g_pad < 0) return;
    }
    memset(&st, 0, sizeof st);
    if (g_xget(g_pad, &st) != 0) { g_pad = -1; g_padcheck = GetTickCount() | 1; return; }
    b = st.buttons;
    if (st.ly > 16000) b |= XB_UP;
    if (st.ly < -16000) b |= XB_DOWN;
    if (st.lx < -16000) b |= XB_LEFT;
    if (st.lx > 16000) b |= XB_RIGHT;
    if (st.lt > 100) b |= XB_LT;
    if (st.rt > 100) b |= XB_RT;
    ctx = g_in_fmv ? 2 : (g_in_title || g_in_inv) ? 1 : 0;
    if (ctx != g_lastctx) { g_hold = b & ~(u32)(XB_UP | XB_DOWN | XB_LEFT | XB_RIGHT); g_lastctx = ctx; }
    g_hold &= b;
    b &= ~g_hold;
    if (b & XB_UP) press(km, K_FWD);
    if (b & XB_DOWN) press(km, K_BACK);
    if (b & XB_LEFT) press(km, K_LEFT);
    if (b & XB_RIGHT) press(km, K_RIGHT);
    if (ctx == 0) { /* プレイ中 */
        if (b & XB_A) press(km, K_JUMP);
        if (b & XB_X) press(km, K_ACTION);
        if (b & XB_B) press(km, K_ROLL);
        if (b & XB_Y) press(km, K_DRAW);
        if (b & XB_LB) press(km, K_LOOK);
        if (b & XB_RB) press(km, K_WALK);
        if (b & XB_LT) press(km, K_DUCK);
        if (b & XB_RT) press(km, K_SPRINT);
        if (b & (XB_LTHUMB | XB_RTHUMB)) press(km, K_FLARE);
        if (b & XB_START) press(km, K_INV);
        if (b & XB_BACK) press(km, K_PAUSE);
    } else if (ctx == 1) { /* メニュー */
        if (b & XB_A) press(km, K_SELECT);
        if (b & XB_X) press(km, K_ACTION);
        if (b & (XB_B | XB_START | XB_BACK)) km[0x01] = 0x80; /* Esc */
    } else { /* ムービー: どのボタンでも飛ばす（Esc） */
        if (b & (XB_A | XB_B | XB_X | XB_Y | XB_START | XB_BACK)) km[0x01] = 0x80;
    }
}
static void __cdecl my_readkeys(u8 *km)
{
    ((READKEYS_T)A_READKEYS)(km);
    pad_inject(km);
}
static int __cdecl my_updinput_inv(void) { int r; g_in_inv++; r = ((UPDINPUT_T)A_UPDINPUT)(); g_in_inv--; return r; }
static int __cdecl my_updinput_fmv(void) { int r; g_in_fmv++; r = ((UPDINPUT_T)A_UPDINPUT)(); g_in_fmv--; return r; }
static int __cdecl my_dotitle(int a, int b) { int r; g_in_title++; r = ((DOTITLE_T)A_DOTITLE)(a, b); g_in_title--; return r; }
static int call_to(u32 at, u32 target) { return *(u8 *)at == 0xe8 && at + 5 + *(int *)(at + 1) == target; }
static void pad_install(void)
{
    int i;
    if (!call_to(A_READKEYS_CALL, A_READKEYS) || !call_to(A_DOTITLE_CALL, A_DOTITLE)) return;
    for (i = 0; i < 2; i++)
        if (!call_to(CALLS_INV[i], A_UPDINPUT) || !call_to(CALLS_FMV[i], A_UPDINPUT)) return;
    write_call_rel(A_READKEYS_CALL, my_readkeys);
    write_call_rel(A_DOTITLE_CALL, my_dotitle);
    for (i = 0; i < 2; i++) {
        write_call_rel(CALLS_INV[i], my_updinput_inv);
        write_call_rel(CALLS_FMV[i], my_updinput_fmv);
    }
    OutputDebugStringA("TR4JP: コントローラーの入力を有効にしました\n");
}

/* ---- 初期化 ---- */
static void init(void)
{
    WCHAR dir[300];
    int n, i;
    char adir[300];
    n = (int)GetModuleFileNameW(0, dir, 260);
    while (n > 0 && dir[n - 1] != '\\') n--;
    dir[n] = 0;
    wcopy(g_ini, dir, 300);
    {
        const WCHAR *t = L"tr4jp.ini";
        int k = wlen(g_ini);
        for (i = 0; t[i]; i++) g_ini[k + i] = t[i];
        g_ini[k + i] = 0;
    }
    g_enabled = (int)GetPrivateProfileIntW(L"TR4JP", L"Enable", 1, g_ini);
    g_padcfg = (int)GetPrivateProfileIntW(L"TR4JP", L"Controller", 1, g_ini);
    /* exe の確認（GOG 版 tomb4.exe 以外では何もしない） */
    {
        u8 *b = (u8 *)GetModuleHandleW(0);
        u8 *nt;
        if ((u32)b != 0x400000) return;
        nt = b + *(u32 *)(b + 0x3c);
        if (*(u32 *)nt != 0x4550 || *(u32 *)(nt + 8) != 0x385a10af || *(u32 *)(nt + 24 + 56) != 0x413000) {
            OutputDebugStringA("TR4JP: tomb4.exe（GOG 版）ではないため日本語化しません\n");
            return;
        }
    }
    if (g_padcfg) pad_install();
    if (!g_enabled) return;
    GetPrivateProfileStringW(L"TR4JP", L"Font", L"BIZ UDPゴシック", g_face, 32, g_ini);
    g_scale = (int)GetPrivateProfileIntW(L"TR4JP", L"FontScale", 100, g_ini);
    if (g_scale < 50) g_scale = 50;
    if (g_scale > 200) g_scale = 200;
    g_outline = (int)GetPrivateProfileIntW(L"TR4JP", L"Outline", 1, g_ini);
    g_weight = (int)GetPrivateProfileIntW(L"TR4JP", L"Weight", 500, g_ini);
    g_subs = (int)GetPrivateProfileIntW(L"TR4JP", L"Subtitles", 1, g_ini);
    g_subscale = (int)GetPrivateProfileIntW(L"TR4JP", L"SubtitleScale", 100, g_ini);
    if (g_subscale < 50) g_subscale = 50;
    if (g_subscale > 200) g_subscale = 200;

    if (!same((void *)A_FILEOPEN, SIG_FILEOPEN, 8) || !same((void *)A_XORLOOP, SIG_XOR, 8) ||
        !same((void *)A_PRINTSTRING, SIG_PRINT, 8) || !same((void *)A_SHOWFRAME, SIG_SHOW, 8) ||
        *(u32 *)A_IAT_SENDMSG == 0) {
        OutputDebugStringA("TR4JP: tomb4.exe の版が違うため日本語化しません\n");
        return;
    }
    /* 日本語データの場所（ゲームと同じく作業フォルダ基準、なければ exe の場所） */
    if (GetFileAttributesA(g_datpath) == 0xffffffff) {
        int m = (int)GetModuleFileNameA(0, adir, 260);
        const char *t = "TR4JP\\JAPANESE.DAT";
        while (m > 0 && adir[m - 1] != '\\') m--;
        for (i = 0; t[i]; i++) adir[m + i] = t[i];
        adir[m + i] = 0;
        if (GetFileAttributesA(adir) == 0xffffffff) {
            OutputDebugStringA("TR4JP: TR4JP\\JAPANESE.DAT がないため日本語化しません\n");
            return;
        }
        for (i = 0; adir[i]; i++) g_datpath[i] = adir[i];
        g_datpath[i] = 0;
    }
    g_mdc = CreateCompatibleDC(0);
    if (!g_mdc) return;
    choose_face();
    g_tramp = VirtualAlloc(0, 4096, 0x3000, 0x04); /* 書き込み中は RW、書き終えたら RX にする */
    if (!g_tramp) return;
    g_orig_print = (PRINT_T)make_tramp(A_PRINTSTRING, 8);
    g_orig_show = (SHOW_T)make_tramp(A_SHOWFRAME, 8);
    /* 字幕（データがあり、関数の形が合うときだけ） */
    if (g_subs) {
        char sp[300];
        int m = 0, k;
        const char *t = "SUBTITLE.TXT";
        for (i = 0; g_datpath[i]; i++) if (g_datpath[i] == '\\') m = i + 1;
        for (i = 0; i < m; i++) sp[i] = g_datpath[i];
        for (k = 0; t[k]; k++) sp[m + k] = t[k];
        sp[m + k] = 0;
        load_subtitles(sp);
        if (g_ncues && same((void *)A_CDPLAY, SIG_CDPLAY, 8) && same((void *)A_PLAYFMV, SIG_PLAYFMV, 8) &&
            same((void *)A_FMVFRAME_CALL, SIG_FMVCALL, 8)) {
            g_orig_cdplay = (CDPLAY_T)make_tramp(A_CDPLAY, 5);
            g_orig_playfmv = (PLAYFMV_T)make_tramp(A_PLAYFMV, 6);
        } else g_ncues = 0;
    }
    { u32 old; VirtualProtect(g_tramp, 4096, 0x20, &old); }

    write_jmp(A_FILEOPEN, my_fileopen);
    write_jmp(A_XORLOOP, (void *)A_XORLOOP_END);
    write_jmp(A_PRINTSTRING, my_printstring);
    write_jmp(A_SHOWFRAME, my_showframe);
    if (g_ncues) {
        write_jmp(A_CDPLAY, my_cdplay);
        write_jmp(A_PLAYFMV, my_playfmv);
        write_call_rel(A_FMVFRAME_CALL, my_fmvframe);
    }
    patch_iat(A_IAT_SENDMSG, my_sendmessage, (void **)&g_orig_send);
    patch_iat(A_IAT_DLGBOX, my_dialogboxparam, (void **)&g_orig_dlgbox);
    OutputDebugStringA("TR4JP: 日本語化を有効にしました\n");
}

#ifdef TR4JP_TEST
/* ---- テスト用: 仕様ファイルの文字列を描いて BMP に書く（配布用ビルドには入らない） ---- */
IMP BOOL WriteFile(HANDLE, const void *, u32, u32 *, void *);
IMP void *CreateDIBSection(HDC, const void *, u32, void **, HANDLE, u32);
typedef struct { void **vt; HDC dc; } FAKESURF;
static long __stdcall f_getdc(void *self, HDC *out) { *out = ((FAKESURF *)self)->dc; return 0; }
static long __stdcall f_reldc(void *self, HDC dc) { (void)self; (void)dc; return 0; }
static void *f_vt[32];
static int atoi_(const char **pp) { int v = 0, neg = 0; const char *p = *pp; if (*p == '-') { neg = 1; p++; } while (*p >= '0' && *p <= '9') v = v * 10 + (*p++ - '0'); if (*p == ',') p++; *pp = p; return neg ? -v : v; }
__declspec(dllexport) int __stdcall TestRender(const char *spec, const char *outbmp, int w, int h, int scale75)
{
    static char buf[65536];
    static u8 bmi[40];
    FAKESURF fs;
    u32 *bits, got, i;
    HANDLE f;
    HDC dc;
    char *p, *e;
    if (!g_mdc) { g_mdc = CreateCompatibleDC(0); wcopy(g_face, L"BIZ UDPゴシック", 32); choose_face(); g_enabled = 1; }
    t_xmax = (short)(w - 1); t_ymax = (short)(h - 1); t_scale75 = scale75;
    for (i = 0; i < 16 * 16; i++) {
        u32 c = i / 16, sh = i % 16, r, g, b;
        u32 v = 255 - sh * 7;
        if (c == 1) { r = v; g = v * 80 / 100; b = v * 30 / 100; }       /* 黄 */
        else if (c == 5) { r = v * 60 / 100; g = v * 60 / 100; b = v * 60 / 100; } /* 灰 */
        else { r = g = b = v; }
        t_colours[i * 2] = 0xff000000 | (r << 16) | (g << 8) | b;
    }
    memset(bmi, 0, 40);
    *(u32 *)bmi = 40; *(int *)(bmi + 4) = w; *(int *)(bmi + 8) = -h; *(u16 *)(bmi + 12) = 1; *(u16 *)(bmi + 14) = 32;
    dc = CreateCompatibleDC(0);
    SelectObject(dc, CreateDIBSection(dc, bmi, 0, (void **)&bits, 0, 0));
    for (i = 0; i < (u32)(w * h); i++) bits[i] = 0x203040 + ((i / w) * 0x40 / h);
    f_vt[0x44 / 4] = f_getdc; f_vt[0x68 / 4] = f_reldc;
    fs.vt = f_vt; fs.dc = dc;
    *(void **)(t_app + 0x14) = &fs;
    f = CreateFileA(spec, 0x80000000, 1, 0, 3, 0, 0);
    if (f == (HANDLE)-1) return -1;
    ReadFile(f, buf, sizeof buf - 1, &got, 0);
    CloseHandle(f);
    buf[got] = 0;
    /* 1 行: x,y,colour,flags,文字列（\n は改行、\t はタブ） */
    for (p = buf; *p; p = e) {
        int x, y, c, fl;
        char *q, *o, *t;
        e = p; while (*e && *e != '\n') e++;
        if (*e) *e++ = 0;
        if (e - p > 1 && e[-2] == '\r') e[-2] = 0;
        if (*p == '#' || !*p) continue;
        /* L,字幕ファイル ／ S,ファイル名,ミリ秒（画面全体に字幕を出す） */
        if (p[0] == 'L' && p[1] == ',') { load_subtitles(p + 2); continue; }
        if (p[0] == 'S' && p[1] == ',') {
            char *nm = p + 2, *c2 = nm;
            const char *num;
            while (*c2 && *c2 != ',') c2++;
            if (*c2) *c2++ = 0;
            num = c2;
            x = atoi_(&num);
            show_cues(find_group(nm), x, w, h, 0, 0);
            continue;
        }
        q = p;
        x = atoi_((const char **)&q); y = atoi_((const char **)&q); c = atoi_((const char **)&q); fl = atoi_((const char **)&q);
        t = q;
        for (o = q; *q; q++) {
            if (q[0] == '\\' && q[1] == 'n') { *o++ = '\n'; q++; }
            else if (q[0] == '\\' && q[1] == 't') { *o++ = '\t'; q++; }
            else *o++ = *q;
        }
        *o = 0;
        my_printstring(x, y, c, t, fl);
    }
    draw_queue();
    {
        static u8 hdr[54];
        u32 sz = w * h * 4;
        memset(hdr, 0, 54);
        hdr[0] = 'B'; hdr[1] = 'M'; *(u32 *)(hdr + 2) = 54 + sz; *(u32 *)(hdr + 10) = 54;
        memcpy(hdr + 14, bmi, 40);
        f = CreateFileA(outbmp, 0x40000000, 0, 0, 2, 0, 0);
        WriteFile(f, hdr, 54, &got, 0);
        WriteFile(f, bits, sz, &got, 0);
        CloseHandle(f);
    }
    return 0;
}
#endif

BOOL __stdcall DllMain(HMODULE h, u32 reason, void *res)
{
    (void)res;
    if (reason == 1) {
        DisableThreadLibraryCalls(h);
        load_real();
        init();
    }
    return 1;
}
