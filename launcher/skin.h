// UO+ «лесной» вид окон: рама из корней, доска, деревянные кнопки, пергамент.
// Один и тот же код в лаунчере (встроен) и в игре (UOPlus_skin.dll). Логику окон не трогает: только рисует.
// Как работает: хук потока ловит создание окон из списка SKIN_ROOTS и подменяет рисование им и их элементам.
#pragma once
#include <windows.h>
#include <commctrl.h>
#include <windowsx.h>
#include <gdiplus.h>
#include <map>
#include <string>
#include <vector>
#include <algorithm>
#include "resource_ids.h"

namespace skin {
using std::min; using std::max;
// Подмена процедур окон. В игре старая comctl32 (5.82, без манифеста): там эти функции есть только по номерам, по имени
// DLL не загрузится («Entry Point Not Found», 2026-12-22). Номера 410–413 одинаковы в версиях 5.82 и 6.
static BOOL (WINAPI *p_set)(HWND, SUBCLASSPROC, UINT_PTR, DWORD_PTR);
static BOOL (WINAPI *p_get)(HWND, SUBCLASSPROC, UINT_PTR, DWORD_PTR *);
static BOOL (WINAPI *p_rem)(HWND, SUBCLASSPROC, UINT_PTR);
static LRESULT (WINAPI *p_def)(HWND, UINT, WPARAM, LPARAM);
#define SetWindowSubclass skin::p_set
#define GetWindowSubclass skin::p_get
#define RemoveWindowSubclass skin::p_rem
#define DefSubclassProc skin::p_def
static bool load_subclass() {
    HMODULE m = LoadLibraryW(L"comctl32.dll"); if (!m) return false;
    p_set = (decltype(p_set))(void *)GetProcAddress(m, (LPCSTR)410); p_get = (decltype(p_get))(void *)GetProcAddress(m, (LPCSTR)411);
    p_rem = (decltype(p_rem))(void *)GetProcAddress(m, (LPCSTR)412); p_def = (decltype(p_def))(void *)GetProcAddress(m, (LPCSTR)413);
    return p_set && p_get && p_rem && p_def;
}
enum { T_WOOD, T_DARK, T_PAPER, T_FRAME, T_BTN, T_TAB, T_CHECK, T_CAP, T_TITLE, T_BANNER, T_LOGO, T_N, T_FRAME2 = T_N, T_SLOT, T_ALL };   // FRAME2 и SLOT делаются из FRAME и DARK при запуске
struct Tex { HBITMAP bmp = nullptr; HDC dc = nullptr; int w = 0, h = 0; BYTE *px = nullptr; };
static Tex g_t[T_ALL];
static HINSTANCE g_res;
static bool g_ready, g_failed;
static HFONT g_ftitle;
static HBRUSH g_br_paper;
static const COLORREF INK = RGB(58, 30, 12), CREAM = RGB(250, 240, 214), GREYTXT = RGB(118, 92, 66), PAPER = RGB(218, 196, 149);
static const int CORNER = 72, MID = 480, FT = 17, CAPH = 30;   // углы и повтор рамы; толщина рамы; высота строки заголовка
struct Root { const wchar_t *cls; bool body; bool lite = false; };                 // body=false — окно рисует себя само, берём только раму
static const Root *g_roots; static int g_nroots;

static bool load_tex(Tex &t, int id) {
    HRSRC r = FindResourceW(g_res, MAKEINTRESOURCEW(id), MAKEINTRESOURCEW(10)); if (!r) return false;
    HGLOBAL hg = LoadResource(g_res, r); DWORD n = SizeofResource(g_res, r);
    HGLOBAL m = GlobalAlloc(GMEM_MOVEABLE, n); if (!m) return false;
    memcpy(GlobalLock(m), LockResource(hg), n); GlobalUnlock(m);
    IStream *st = nullptr; if (CreateStreamOnHGlobal(m, TRUE, &st) != S_OK) return false;
    Gdiplus::Bitmap *b = Gdiplus::Bitmap::FromStream(st);
    bool ok = b && b->GetLastStatus() == Gdiplus::Ok;
    if (ok) {
        t.w = b->GetWidth(); t.h = b->GetHeight();
        BITMAPINFO bi = {}; bi.bmiHeader = {sizeof(BITMAPINFOHEADER), t.w, -t.h, 1, 32, BI_RGB};
        t.bmp = CreateDIBSection(nullptr, &bi, DIB_RGB_COLORS, (void **)&t.px, nullptr, 0);
        Gdiplus::BitmapData bd; Gdiplus::Rect rc(0, 0, t.w, t.h);
        ok = t.bmp && b->LockBits(&rc, Gdiplus::ImageLockModeRead, PixelFormat32bppPARGB, &bd) == Gdiplus::Ok;
        if (ok) { for (int y = 0; y < t.h; y++) memcpy(t.px + y * t.w * 4, (BYTE *)bd.Scan0 + y * bd.Stride, t.w * 4); b->UnlockBits(&bd);
                  t.dc = CreateCompatibleDC(nullptr); SelectObject(t.dc, t.bmp); }
    }
    delete b; st->Release();
    return ok;
}
static bool blank(Tex &t, int w, int h) {
    BITMAPINFO bi = {}; bi.bmiHeader = {sizeof(BITMAPINFOHEADER), w, -h, 1, 32, BI_RGB}; t.w = w; t.h = h;
    t.bmp = CreateDIBSection(nullptr, &bi, DIB_RGB_COLORS, (void **)&t.px, nullptr, 0); if (!t.bmp) return false; t.dc = CreateCompatibleDC(nullptr); SelectObject(t.dc, t.bmp); return true;
}
static bool make_small() {   // рама вдвое тоньше (карта, сетка) и тёмная ячейка
    Tex &f = g_t[T_FRAME], &g = g_t[T_FRAME2], &k = g_t[T_DARK], &c = g_t[T_SLOT]; if (!blank(g, f.w / 2, f.h / 2) || !blank(c, k.w, k.h)) return false;
    for (int y = 0; y < g.h; y++) for (int x = 0; x < g.w; x++) for (int i = 0; i < 4; i++) { BYTE *p = f.px + (y * 2 * f.w + x * 2) * 4 + i; g.px[(y * g.w + x) * 4 + i] = (p[0] + p[4] + p[f.w * 4] + p[f.w * 4 + 4] + 2) / 4; }
    for (int i = 0; i < c.w * c.h * 4; i++) c.px[i] = k.px[i] * 52 / 100; 
    return true;
}
static bool ready() {
    if (g_ready) return true;
    if (g_failed) return false;
    g_failed = true;
    if (!load_subclass()) return false;
    ULONG_PTR tok; Gdiplus::GdiplusStartupInput in;
    if (Gdiplus::GdiplusStartup(&tok, &in, nullptr) != Gdiplus::Ok) return false;
    for (int i = 0; i < T_N; i++) if (!load_tex(g_t[i], IDR_SKIN0 + i) && i < T_BANNER) return false;
    if (!make_small()) return false;
    g_ftitle = CreateFontW(-14, 0, 0, 0, FW_BOLD, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Georgia");
    g_br_paper = CreatePatternBrush(g_t[T_PAPER].bmp);
    g_failed = false; return g_ready = true;
}
static void ablend(HDC d, int x, int y, int w, int h, int t, int sx, int sy, int sw = -1, int sh = -1) {
    if (w <= 0 || h <= 0) return;
    BLENDFUNCTION bf = {AC_SRC_OVER, 0, 255, AC_SRC_ALPHA};
    AlphaBlend(d, x, y, w, h, g_t[t].dc, sx, sy, sw < 0 ? w : sw, sh < 0 ? h : sh, bf);
}
static void tile(HDC d, const RECT &r, int t, int ox, int oy) {   // ox,oy — где на экране начало узора
    int w = g_t[t].w, h = g_t[t].h;
    for (int y = r.top; y < r.bottom;) {
        int sy = ((y - oy) % h + h) % h, ch = min(h - sy, (int)r.bottom - y);
        for (int x = r.left; x < r.right;) {
            int sx = ((x - ox) % w + w) % w, cw = min(w - sx, (int)r.right - x);
            BitBlt(d, x, y, cw, ch, g_t[t].dc, sx, sy, SRCCOPY); x += cw;
        }
        y += ch;
    }
}
static void plate(HDC d, const RECT &r, int t, int sy, int sh) {   // дощечка нужного размера из четырёх углов большой
    int w = r.right - r.left, h = r.bottom - r.top, W = g_t[t].w;
    int wl = min(w / 2, W / 2), wr = min(w - wl, W / 2), hm = w - wl - wr, ht = min(h / 2, sh / 2), hb = min(h - ht, sh - ht), vm = h - ht - hb;
    ablend(d, r.left, r.top, wl, ht, t, 0, sy); ablend(d, r.right - wr, r.top, wr, ht, t, W - wr, sy);
    ablend(d, r.left, r.bottom - hb, wl, hb, t, 0, sy + sh - hb); ablend(d, r.right - wr, r.bottom - hb, wr, hb, t, W - wr, sy + sh - hb);
    if (hm > 0) { ablend(d, r.left + wl, r.top, hm, ht, t, W / 2, sy, 1, ht); ablend(d, r.left + wl, r.bottom - hb, hm, hb, t, W / 2, sy + sh - hb, 1, hb); }
    if (vm > 0) { ablend(d, r.left, r.top + ht, wl, vm, t, 0, sy + sh / 2, wl, 1); ablend(d, r.right - wr, r.top + ht, wr, vm, t, W - wr, sy + sh / 2, wr, 1);
                  if (hm > 0) ablend(d, r.left + wl, r.top + ht, hm, vm, t, W / 2, sy + sh / 2, 1, 1); }
}
static void text(HDC d, const wchar_t *s, RECT r, COLORREF c, COLORREF sh, UINT f, bool shadow) {
    SetBkMode(d, TRANSPARENT);
    if (shadow) { RECT q = r; OffsetRect(&q, 1, 1); SetTextColor(d, sh); DrawTextW(d, s, -1, &q, f); }
    SetTextColor(d, c); DrawTextW(d, s, -1, &r, f);
}
static std::wstring wtext(HWND h) { int n = GetWindowTextLengthW(h); std::wstring s(n + 1, 0); GetWindowTextW(h, &s[0], n + 1); s.resize(n); return s; }
static const Root *root_of(HWND h) {
    wchar_t c[64]; if (!GetClassNameW(h, c, 64)) return nullptr;
    for (int i = 0; i < g_nroots; i++) if (!lstrcmpiW(c, g_roots[i].cls)) return &g_roots[i];
    return nullptr;
}
static void wood_under(HDC d, HWND h, const RECT &r) {   // доска под элементом: узор общий для всего окна
    POINT p = {0, 0}; MapWindowPoints(h, GetAncestor(h, GA_ROOT), &p, 1); tile(d, r, T_WOOD, -p.x, -p.y);
}
struct Buf {   // рисование без мерцания
    HDC to, dc; HBITMAP b; HGDIOBJ o; RECT r;
    Buf(HDC t, const RECT &rc) : to(t), r(rc) { dc = CreateCompatibleDC(t); b = CreateCompatibleBitmap(t, max(1L, rc.right - rc.left), max(1L, rc.bottom - rc.top)); o = SelectObject(dc, b); SetViewportOrgEx(dc, -rc.left, -rc.top, nullptr); }
    ~Buf() { BitBlt(to, r.left, r.top, r.right - r.left, r.bottom - r.top, dc, r.left, r.top, SRCCOPY); SelectObject(dc, o); DeleteObject(b); DeleteDC(dc); }
};
static HFONT fit_font(HDC d, const std::wstring &s, int w, int h0) {   // жирный шрифт с засечками, ужатый под ширину
    static std::map<int, HFONT> c;
    for (int h = h0; h >= 10; h--) {
        HFONT &f = c[h]; if (!f) f = CreateFontW(-h, 0, 0, 0, FW_BOLD, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Georgia");
        SelectObject(d, f); SIZE z; GetTextExtentPoint32W(d, s.c_str(), (int)s.size(), &z); if (z.cx <= w || h == 10) return f;
    }
    return nullptr;
}
static HFONT ctl_font(HWND h) { HFONT f = (HFONT)SendMessageW(h, WM_GETFONT, 0, 0); return f ? f : (HFONT)GetStockObject(DEFAULT_GUI_FONT); }

// ---------------------------------------------------------------- кнопки, галочки
static LRESULT CALLBACK btn_proc(HWND h, UINT m, WPARAM wp, LPARAM lp, UINT_PTR, DWORD_PTR) {
    bool hot = GetPropW(h, L"uosk_hot") != nullptr;
    switch (m) {
    case WM_MOUSEMOVE: if (!hot) { SetPropW(h, L"uosk_hot", (HANDLE)1); TRACKMOUSEEVENT t = {sizeof t, TME_LEAVE, h, 0}; TrackMouseEvent(&t); InvalidateRect(h, nullptr, FALSE); } break;
    case WM_MOUSELEAVE: RemovePropW(h, L"uosk_hot"); InvalidateRect(h, nullptr, FALSE); break;
    case WM_ERASEBKGND: return 1;
    case WM_NCDESTROY: RemovePropW(h, L"uosk_hot"); RemoveWindowSubclass(h, btn_proc, 1); break;
    case BM_SETSTATE: case BM_SETCHECK: case WM_ENABLE: case WM_SETTEXT: case WM_SETFOCUS: case WM_KILLFOCUS: case BM_SETSTYLE:
    case WM_LBUTTONDOWN: case WM_LBUTTONDBLCLK: case WM_CAPTURECHANGED: {
        bool vis = IsWindowVisible(h);   // сама кнопка рисует себя сразу при нажатии — не даём, рисуем мы
        if (vis) SendMessageW(h, WM_SETREDRAW, FALSE, 0);
        LRESULT r = DefSubclassProc(h, m, wp, lp);
        if (!IsWindow(h)) return r;
        if (vis) { SendMessageW(h, WM_SETREDRAW, TRUE, 0); InvalidateRect(h, nullptr, FALSE); UpdateWindow(h); }
        return r;
    }
    case WM_LBUTTONUP: {   // щелчок: сначала дорисовать отпущенную кнопку, потом сообщить окну — оно может открыть другое окно или закрыться
        LONG ty = GetWindowLongW(h, GWL_STYLE) & BS_TYPEMASK; if (ty == BS_AUTORADIOBUTTON || GetCapture() != h) break;
        RECT r; GetClientRect(h, &r); POINT p = {GET_X_LPARAM(lp), GET_Y_LPARAM(lp)}; bool in = PtInRect(&r, p);
        ReleaseCapture(); SendMessageW(h, BM_SETSTATE, FALSE, 0);
        if (in && ty == BS_AUTOCHECKBOX) SendMessageW(h, BM_SETCHECK, SendMessageW(h, BM_GETCHECK, 0, 0) == BST_CHECKED ? BST_UNCHECKED : BST_CHECKED, 0);
        if (in) SendMessageW(GetParent(h), WM_COMMAND, MAKEWPARAM(GetDlgCtrlID(h), BN_CLICKED), (LPARAM)h);
        return 0;
    }
    case WM_KEYDOWN: case WM_KEYUP: { LRESULT r = DefSubclassProc(h, m, wp, lp); if (IsWindow(h)) InvalidateRect(h, nullptr, FALSE); return r; }
    case WM_PAINT: case WM_PRINTCLIENT: {
        PAINTSTRUCT ps; HDC dc = m == WM_PAINT ? BeginPaint(h, &ps) : (HDC)wp; RECT r; GetClientRect(h, &r);
        {
            Buf b(dc, r); LONG st = GetWindowLongW(h, GWL_STYLE), ty = st & BS_TYPEMASK; bool en = !(st & WS_DISABLED); std::wstring s = wtext(h);
            LRESULT bs = SendMessageW(h, BM_GETSTATE, 0, 0); bool down = bs & BST_PUSHED, foc = GetFocus() == h;
            wood_under(b.dc, h, r);
            if (ty == BS_AUTOCHECKBOX || ty == BS_CHECKBOX || ty == BS_AUTORADIOBUTTON || ty == BS_RADIOBUTTON || ty == BS_AUTO3STATE) {
                bool on = (bs & 3) == BST_CHECKED; int y = (r.bottom - 18) / 2;
                BLENDFUNCTION bf = {AC_SRC_OVER, 0, (BYTE)(en ? 255 : 110), AC_SRC_ALPHA};
                AlphaBlend(b.dc, 0, y, 18, 18, g_t[T_CHECK].dc, (on ? 36 : 0) + (hot && en ? 18 : 0), 0, 18, 18, bf);
                SelectObject(b.dc, ctl_font(h)); RECT q = {25, 0, r.right, r.bottom}, z = q;
                UINT f = DT_LEFT | ((st & BS_MULTILINE) ? DT_WORDBREAK : DT_SINGLELINE | DT_VCENTER);
                if (st & BS_MULTILINE) { DrawTextW(b.dc, s.c_str(), -1, &z, f | DT_CALCRECT); q.top = max(0L, (r.bottom - (z.bottom - z.top)) / 2); }
                text(b.dc, s.c_str(), q, en ? (foc ? RGB(110, 40, 8) : INK) : GREYTXT, 0, f, false);
            } else {
                int row = GetPropW(h, L"uosk_tone") ? (int)(INT_PTR)GetPropW(h, L"uosk_tone") : 0;
                int k = !en ? 3 : down ? 1 : hot ? 2 : 0; plate(b.dc, r, T_BTN, (row * 4 + k) * 48, 48);
                SelectObject(b.dc, fit_font(b.dc, s, r.right - 12, r.bottom >= 38 && row == 1 ? 19 : 13)); RECT q = r; if (down) OffsetRect(&q, 1, 1);
                text(b.dc, s.c_str(), q, en ? (down ? RGB(150, 240, 226) : RGB(255, 250, 232)) : RGB(176, 162, 148), RGB(28, 14, 4), DT_CENTER | DT_VCENTER | DT_SINGLELINE, en);
                if (foc && en && !down) { HBRUSH br = CreateSolidBrush(RGB(255, 226, 140)); RECT q2 = {4, 4, r.right - 4, r.bottom - 4}; FrameRect(b.dc, &q2, br); DeleteObject(br); }
            }
        }
        if (m == WM_PAINT) EndPaint(h, &ps); return 0;
    }
    }
    return DefSubclassProc(h, m, wp, lp);
}
// ---------------------------------------------------------------- подписи
static LRESULT CALLBACK static_proc(HWND h, UINT m, WPARAM wp, LPARAM lp, UINT_PTR, DWORD_PTR) {
    switch (m) {
    case WM_ERASEBKGND: return 1;
    case WM_NCDESTROY: RemoveWindowSubclass(h, static_proc, 1); break;
    case WM_SETTEXT: case WM_ENABLE: { SendMessageW(h, WM_SETREDRAW, FALSE, 0); LRESULT r = DefSubclassProc(h, m, wp, lp); SendMessageW(h, WM_SETREDRAW, TRUE, 0); InvalidateRect(h, nullptr, FALSE); return r; }
    case WM_PAINT: {
        PAINTSTRUCT ps; HDC dc = BeginPaint(h, &ps); RECT r; GetClientRect(h, &r);
        if (int pic = (int)(INT_PTR)GetPropW(h, L"uosk_pic")) {   // картинка (шапка лаунчера)
            Buf b(dc, r); BitBlt(b.dc, 0, 0, r.right, r.bottom, g_t[pic].dc, 0, 0, SRCCOPY);
            if (g_t[T_LOGO].dc) ablend(b.dc, (r.right - g_t[T_LOGO].w) / 2, 8, g_t[T_LOGO].w, g_t[T_LOGO].h, T_LOGO, 0, 0);
            HBRUSH e = CreateSolidBrush(RGB(40, 24, 10)); FrameRect(b.dc, &r, e); DeleteObject(e);
        } else {
            Buf b(dc, r); LONG st = GetWindowLongW(h, GWL_STYLE), a = st & SS_TYPEMASK; wood_under(b.dc, h, r); SelectObject(b.dc, ctl_font(h));
            text(b.dc, wtext(h).c_str(), r, (st & WS_DISABLED) ? GREYTXT : INK, 0, (a == SS_CENTER ? DT_CENTER : a == SS_RIGHT ? DT_RIGHT : DT_LEFT) | ((st & SS_CENTERIMAGE) ? DT_VCENTER | DT_SINGLELINE : DT_WORDBREAK) | DT_EXPANDTABS, false);
        }
        EndPaint(h, &ps); return 0;
    }
    }
    return DefSubclassProc(h, m, wp, lp);
}
// ---------------------------------------------------------------- вкладки
static LRESULT CALLBACK tab_proc(HWND h, UINT m, WPARAM wp, LPARAM lp, UINT_PTR, DWORD_PTR) {
    switch (m) {
    case WM_ERASEBKGND: return 1;
    case WM_NCDESTROY: RemoveWindowSubclass(h, tab_proc, 1); break;
    case WM_MOUSEMOVE: case WM_MOUSELEAVE: { LRESULT r = DefSubclassProc(h, m, wp, lp);
        TCHITTESTINFO ht = {{GET_X_LPARAM(lp), GET_Y_LPARAM(lp)}}; int i = m == WM_MOUSEMOVE ? (int)SendMessageW(h, TCM_HITTEST, 0, (LPARAM)&ht) : -1;
        if (i + 1 != (int)(INT_PTR)GetPropW(h, L"uosk_hot")) { if (i >= 0) SetPropW(h, L"uosk_hot", (HANDLE)(INT_PTR)(i + 1)); else RemovePropW(h, L"uosk_hot"); InvalidateRect(h, nullptr, FALSE);
            TRACKMOUSEEVENT t = {sizeof t, TME_LEAVE, h, 0}; TrackMouseEvent(&t); }
        return r; }
    case WM_LBUTTONDOWN: case TCM_SETCURSEL: case WM_KEYDOWN: { LRESULT r = DefSubclassProc(h, m, wp, lp); if (IsWindow(h)) InvalidateRect(h, nullptr, FALSE); return r; }
    case WM_PAINT: {
        PAINTSTRUCT ps; HDC dc = BeginPaint(h, &ps); RECT r; GetClientRect(h, &r);
        for (HWND c = GetWindow(GetParent(h), GW_CHILD); c; c = GetWindow(c, GW_HWNDNEXT)) if (c != h && IsWindowVisible(c)) {   // элементы на странице вкладки не закрашивать
            RECT q; GetWindowRect(c, &q); MapWindowPoints(nullptr, h, (POINT *)&q, 2); ExcludeClipRect(dc, q.left, q.top, q.right, q.bottom); }
        {
            Buf b(dc, r); wood_under(b.dc, h, r); int n = (int)SendMessageW(h, TCM_GETITEMCOUNT, 0, 0), cur = (int)SendMessageW(h, TCM_GETCURSEL, 0, 0), hot = (int)(INT_PTR)GetPropW(h, L"uosk_hot") - 1;
            RECT t0 = {0, 0, 0, 24}; if (n) SendMessageW(h, TCM_GETITEMRECT, 0, (LPARAM)&t0);
            if (r.bottom > t0.bottom + 12) {   // страница вкладки: рамка-выемка
                RECT p = {0, t0.bottom - 1, r.right, r.bottom}; HBRUSH a = CreateSolidBrush(RGB(66, 38, 18)), c = CreateSolidBrush(RGB(226, 178, 130)); FrameRect(b.dc, &p, a); InflateRect(&p, -1, -1); FrameRect(b.dc, &p, c); DeleteObject(a); DeleteObject(c);
            }
            for (int pass = 0; pass < 2; pass++) for (int i = 0; i < n; i++) {
                if ((i == cur) != (pass == 1)) continue;
                wchar_t s[128] = L""; TCITEMW it = {TCIF_TEXT}; it.pszText = s; it.cchTextMax = 128; SendMessageW(h, TCM_GETITEMW, i, (LPARAM)&it);
                RECT q; SendMessageW(h, TCM_GETITEMRECT, i, (LPARAM)&q); InflateRect(&q, i == cur ? 1 : -1, 0); q.bottom = i == cur ? t0.bottom + 1 : t0.bottom - 1; if (i != cur) q.top += 2;
                plate(b.dc, q, T_TAB, i == cur ? 32 : i == hot ? 0 : 64, 32); SelectObject(b.dc, fit_font(b.dc, s, q.right - q.left - 8, 13));
                text(b.dc, s, q, i == cur ? RGB(60, 28, 8) : CREAM, i == cur ? RGB(255, 222, 176) : RGB(24, 12, 4), DT_CENTER | DT_VCENTER | DT_SINGLELINE, true);
            }
        }
        EndPaint(h, &ps); return 0;
    }
    }
    return DefSubclassProc(h, m, wp, lp);
}
// ---------------------------------------------------------------- выпадающий список
static LRESULT CALLBACK combo_proc(HWND h, UINT m, WPARAM wp, LPARAM lp, UINT_PTR, DWORD_PTR) {
    if (m == WM_NCDESTROY) RemoveWindowSubclass(h, combo_proc, 1);
    if (m == WM_ERASEBKGND) return 1;
    if (m == WM_CTLCOLORLISTBOX) { SetTextColor((HDC)wp, INK); SetBkMode((HDC)wp, TRANSPARENT); SetBkColor((HDC)wp, PAPER); return (LRESULT)g_br_paper; }
    if (m == WM_PAINT) {
        PAINTSTRUCT ps; HDC dc = BeginPaint(h, &ps); RECT r; GetClientRect(h, &r);
        {
            Buf b(dc, r); bool en = IsWindowEnabled(h); tile(b.dc, r, T_PAPER, 0, 0);
            HBRUSH a = CreateSolidBrush(RGB(66, 38, 18)); FrameRect(b.dc, &r, a); DeleteObject(a);
            int i = (int)SendMessageW(h, CB_GETCURSEL, 0, 0); std::wstring s;
            if (i >= 0) { int n = (int)SendMessageW(h, CB_GETLBTEXTLEN, i, 0); s.resize(n + 1); SendMessageW(h, CB_GETLBTEXT, i, (LPARAM)&s[0]); s.resize(n); }
            RECT q = {8, 0, r.right - 28, r.bottom}; SelectObject(b.dc, ctl_font(h)); text(b.dc, s.c_str(), q, en ? (GetFocus() == h ? RGB(130, 50, 10) : INK) : RGB(150, 126, 92), 0, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS, false);
            RECT z = {r.right - 26, 2, r.right - 2, r.bottom - 2}; plate(b.dc, z, T_BTN, (en ? 0 : 3) * 48, 48);
            int cx = (z.left + z.right) / 2, cy = (z.top + z.bottom) / 2; POINT t[3] = {{cx - 5, cy - 2}, {cx + 5, cy - 2}, {cx, cy + 4}}; HBRUSH w = CreateSolidBrush(en ? CREAM : RGB(170, 156, 140)); HGDIOBJ ob = SelectObject(b.dc, w), op = SelectObject(b.dc, GetStockObject(NULL_PEN)); Polygon(b.dc, t, 3); SelectObject(b.dc, ob); SelectObject(b.dc, op); DeleteObject(w);
        }
        EndPaint(h, &ps); return 0;
    }
    LRESULT r = DefSubclassProc(h, m, wp, lp);
    if (m == WM_ENABLE || m == CB_SETCURSEL || m == WM_SETFOCUS || m == WM_KILLFOCUS || m == WM_KEYDOWN || m == WM_MOUSEWHEEL || m == WM_LBUTTONDOWN || m == WM_COMMAND || m == WM_MOUSEMOVE || m == WM_MOUSELEAVE) if (IsWindow(h)) InvalidateRect(h, nullptr, FALSE);
    return r;
}
// ---------------------------------------------------------------- полоса загрузки
static LRESULT CALLBACK prog_proc(HWND h, UINT m, WPARAM wp, LPARAM lp, UINT_PTR, DWORD_PTR) {
    if (m == WM_NCDESTROY) RemoveWindowSubclass(h, prog_proc, 1);
    if (m == WM_ERASEBKGND) return 1;
    if (m == WM_PAINT) {
        PAINTSTRUCT ps; HDC dc = BeginPaint(h, &ps); RECT r; GetClientRect(h, &r);
        {
            Buf b(dc, r); PBRANGE g; SendMessageW(h, PBM_GETRANGE, TRUE, (LPARAM)&g); int p = (int)SendMessageW(h, PBM_GETPOS, 0, 0); tile(b.dc, r, T_DARK, 0, 0);
            HBRUSH a = CreateSolidBrush(RGB(24, 14, 6)); FrameRect(b.dc, &r, a); DeleteObject(a);
            RECT f = {1, 1, 1 + (g.iHigh > g.iLow ? MulDiv(r.right - 2, p - g.iLow, g.iHigh - g.iLow) : 0), r.bottom - 1}; if (f.right - f.left > 8) plate(b.dc, f, T_BTN, 4 * 48, 48);
        }
        EndPaint(h, &ps); return 0;
    }
    LRESULT r = DefSubclassProc(h, m, wp, lp); if (m == PBM_SETPOS) InvalidateRect(h, nullptr, FALSE); return r;
}
// ---------------------------------------------------------------- своя полоса прокрутки поверх системной
struct Sb { HWND own; int grab = -1; bool hot = false; SCROLLINFO last = {}; };
static bool sb_info(HWND o, SCROLLINFO &s) { s = {sizeof s, SIF_ALL}; return GetScrollInfo(o, SB_VERT, &s) && (int)s.nPage > 0 && s.nMax - s.nMin + 1 > (int)s.nPage; }
static void sb_thumb(HWND h, const SCROLLINFO &s, int &a, int &b) {
    RECT r; GetClientRect(h, &r); int bw = r.right, len = r.bottom - 2 * bw, n = s.nMax - s.nMin + 1, t = max(24, MulDiv(len, s.nPage, n)); a = bw + (n > (int)s.nPage ? MulDiv(len - t, s.nPos - s.nMin, n - (int)s.nPage) : 0); b = a + t;
}
static void sb_to(HWND o, int pos) {   // прокрутить владельца к строке pos
    SCROLLINFO s; if (!sb_info(o, s)) return; int d = pos - s.nPos; if (!d) return; wchar_t c[32]; GetClassNameW(o, c, 32);
    if (!lstrcmpiW(c, WC_LISTVIEWW)) { RECT q = {}; q.left = LVIR_BOUNDS; int hh = SendMessageW(o, LVM_GETITEMRECT, 0, (LPARAM)&q) ? q.bottom - q.top : 16; SendMessageW(o, LVM_SCROLL, 0, d * hh); }
    else if (!lstrcmpiW(c, L"EDIT")) SendMessageW(o, EM_LINESCROLL, 0, d);
    else SendMessageW(o, WM_VSCROLL, MAKEWPARAM(SB_THUMBPOSITION, pos), 0);
}
static LRESULT CALLBACK sb_wnd(HWND h, UINT m, WPARAM wp, LPARAM lp) {
    Sb *q = (Sb *)GetWindowLongPtrW(h, GWLP_USERDATA);
    switch (m) {
    case WM_NCDESTROY: SetWindowLongPtrW(h, GWLP_USERDATA, 0); delete q; return 0;
    case WM_ERASEBKGND: return 1;
    case WM_LBUTTONDOWN: case WM_LBUTTONDBLCLK: { SCROLLINFO s; if (!q || !sb_info(q->own, s)) return 0; RECT r; GetClientRect(h, &r); int y = GET_Y_LPARAM(lp), a, b; sb_thumb(h, s, a, b);
        if (y < r.right) sb_to(q->own, s.nPos - 1); else if (y >= r.bottom - r.right) sb_to(q->own, s.nPos + 1); else if (y < a) sb_to(q->own, s.nPos - s.nPage + 1); else if (y >= b) sb_to(q->own, s.nPos + s.nPage - 1);
        else { q->grab = y - a; } SetCapture(h); if (q->grab < 0) SetTimer(h, 2, 220, nullptr); InvalidateRect(h, nullptr, FALSE); return 0; }
    case WM_MOUSEMOVE: if (q && q->grab >= 0) { SCROLLINFO s; if (!sb_info(q->own, s)) return 0; int a, b; sb_thumb(h, s, a, b); RECT r; GetClientRect(h, &r); int len = r.bottom - 2 * r.right - (b - a), n = s.nMax - s.nMin + 1 - s.nPage; if (len > 0) sb_to(q->own, s.nMin + max(0, min(n, MulDiv(GET_Y_LPARAM(lp) - q->grab - r.right, n, len)))); InvalidateRect(h, nullptr, FALSE); } return 0;
    case WM_LBUTTONUP: case WM_CAPTURECHANGED: if (q) q->grab = -1; KillTimer(h, 2); if (m == WM_LBUTTONUP) ReleaseCapture(); InvalidateRect(h, nullptr, FALSE); return 0;
    case WM_MOUSEWHEEL: if (q) SendMessageW(q->own, m, wp, lp); return 0;
    case WM_TIMER: if (!q) return 0;
        if (wp == 2) { POINT p; GetCursorPos(&p); ScreenToClient(h, &p); SCROLLINFO s; if (!sb_info(q->own, s)) return 0; RECT r; GetClientRect(h, &r); int a, b; sb_thumb(h, s, a, b); SetTimer(h, 2, 45, nullptr);
            if (p.y < r.right) sb_to(q->own, s.nPos - 1); else if (p.y >= r.bottom - r.right) sb_to(q->own, s.nPos + 1); else if (p.y < a) sb_to(q->own, s.nPos - s.nPage + 1); else if (p.y >= b) sb_to(q->own, s.nPos + s.nPage - 1); InvalidateRect(h, nullptr, FALSE); return 0; }
        { SCROLLINFO s; sb_info(q->own, s); if (s.nPos != q->last.nPos || s.nMax != q->last.nMax || s.nPage != q->last.nPage) { q->last = s; InvalidateRect(h, nullptr, FALSE); }
          RECT o, c; GetWindowRect(q->own, &o); GetWindowRect(h, &c); bool on = IsWindowVisible(q->own) && (GetWindowLongW(q->own, GWL_STYLE) & WS_VSCROLL); int w = GetSystemMetrics(SM_CXVSCROLL); RECT oc; GetClientRect(q->own, &oc); POINT p = {0, 0}; ClientToScreen(q->own, &p);
          RECT want = {p.x + oc.right, p.y - 0, p.x + oc.right + w, p.y + oc.bottom}; if (on != !!IsWindowVisible(h) || (on && !EqualRect(&want, &c))) { MapWindowPoints(nullptr, GetParent(h), (POINT *)&want, 2); SetWindowPos(h, HWND_TOP, want.left, want.top, want.right - want.left, want.bottom - want.top, SWP_NOACTIVATE | (on ? SWP_SHOWWINDOW : SWP_HIDEWINDOW)); } }
        return 0;
    case WM_PAINT: { PAINTSTRUCT ps; HDC dc = BeginPaint(h, &ps); RECT r; GetClientRect(h, &r);
        { Buf b(dc, r); tile(b.dc, r, T_DARK, 0, 0); SCROLLINFO s; int w = r.right;
          for (int k = 0; k < 2; k++) { RECT z = {0, k ? r.bottom - w : 0, w, k ? r.bottom : w}; plate(b.dc, z, T_BTN, 0, 48); int cx = w / 2, cy = (z.top + z.bottom) / 2, d = k ? 1 : -1; POINT t[3] = {{cx - 4, cy - 2 * d}, {cx + 4, cy - 2 * d}, {cx, cy + 3 * d}}; HGDIOBJ op = SelectObject(b.dc, GetStockObject(NULL_PEN)), ob = SelectObject(b.dc, GetStockObject(DC_BRUSH)); SetDCBrushColor(b.dc, CREAM); Polygon(b.dc, t, 3); SelectObject(b.dc, op); SelectObject(b.dc, ob); }
          if (q && sb_info(q->own, s)) { int a, e; sb_thumb(h, s, a, e); RECT z = {1, a, w - 1, e}; plate(b.dc, z, T_BTN, (q->grab >= 0 ? 2 : 0) * 48, 48); } }
        EndPaint(h, &ps); return 0; }
    }
    return DefWindowProcW(h, m, wp, lp);
}
static void sb_attach(HWND own) {
    static bool reg; if (!reg) { WNDCLASSW c = {}; c.style = CS_DBLCLKS; c.lpfnWndProc = sb_wnd; c.hInstance = g_res; c.lpszClassName = L"UOSkinScroll"; c.hCursor = LoadCursor(nullptr, IDC_ARROW); RegisterClassW(&c); reg = true; }
    SetWindowLongW(own, GWL_STYLE, GetWindowLongW(own, GWL_STYLE) | WS_CLIPSIBLINGS);
    HWND h = CreateWindowExW(WS_EX_NOPARENTNOTIFY, L"UOSkinScroll", L"", WS_CHILD | WS_CLIPSIBLINGS, 0, 0, 1, 1, GetParent(own), nullptr, g_res, nullptr); if (!h) return;
    Sb *q = new Sb; q->own = own; SetWindowLongPtrW(h, GWLP_USERDATA, (LONG_PTR)q); SetTimer(h, 1, 40, nullptr);
}
// ---------------------------------------------------------------- список и его шапка
static LRESULT CALLBACK header_proc(HWND h, UINT m, WPARAM wp, LPARAM lp, UINT_PTR, DWORD_PTR) {
    if (m == WM_NCDESTROY) RemoveWindowSubclass(h, header_proc, 1);
    if (m == WM_ERASEBKGND) return 1;
    if (m == WM_PAINT) {
        PAINTSTRUCT ps; HDC dc = BeginPaint(h, &ps); RECT r; GetClientRect(h, &r);
        { Buf b(dc, r); tile(b.dc, r, T_DARK, 0, 0); int n = (int)SendMessageW(h, HDM_GETITEMCOUNT, 0, 0);
          for (int i = 0; i < n; i++) { RECT q; SendMessageW(h, HDM_GETITEMRECT, i, (LPARAM)&q); wchar_t s[128] = L""; HDITEMW it = {HDI_TEXT}; it.pszText = s; it.cchTextMax = 128; SendMessageW(h, HDM_GETITEMW, i, (LPARAM)&it);
            RECT z = q; z.right--; plate(b.dc, z, T_TAB, 64, 32); z.left += 8; SelectObject(b.dc, fit_font(b.dc, s, z.right - z.left - 4, 13)); text(b.dc, s, z, CREAM, RGB(24, 12, 4), DT_LEFT | DT_VCENTER | DT_SINGLELINE, true); } }
        EndPaint(h, &ps); return 0;
    }
    return DefSubclassProc(h, m, wp, lp);
}
static LRESULT list_draw(HWND lv, NMLVCUSTOMDRAW *c) {   // строки списка: пергамент, выбранная — мох
    if (c->nmcd.dwDrawStage == CDDS_PREPAINT) return CDRF_NOTIFYITEMDRAW;
    if (c->nmcd.dwDrawStage != CDDS_ITEMPREPAINT) return CDRF_DODEFAULT;
    int i = (int)c->nmcd.dwItemSpec; HDC d = c->nmcd.hdc; RECT r = {}; r.left = LVIR_BOUNDS; SendMessageW(lv, LVM_GETITEMRECT, i, (LPARAM)&r); RECT cl; GetClientRect(lv, &cl); r.left = 0; r.right = max(r.right, cl.right);
    bool sel = SendMessageW(lv, LVM_GETITEMSTATE, i, LVIS_SELECTED) & LVIS_SELECTED;
    if (sel) { tile(d, r, T_PAPER, 0, 0); RECT q = {1, r.top, cl.right - 1, r.bottom}; BLENDFUNCTION bf = {AC_SRC_OVER, 0, 255, AC_SRC_ALPHA}; AlphaBlend(d, q.left, q.top, q.right - q.left, q.bottom - q.top, g_t[T_BTN].dc, 60, 4 * 48 + 14, 200, 18, bf); }
    else { tile(d, r, T_PAPER, 0, 0); if (i & 1) { static HDC dk; static HBITMAP bm; if (!dk) { dk = CreateCompatibleDC(d); bm = CreateCompatibleBitmap(d, 1, 1); SelectObject(dk, bm); SetPixel(dk, 0, 0, RGB(120, 78, 30)); } BLENDFUNCTION bf = {AC_SRC_OVER, 0, 30, 0}; AlphaBlend(d, r.left, r.top, r.right - r.left, r.bottom - r.top, dk, 0, 0, 1, 1, bf); } }
    HWND hd = (HWND)SendMessageW(lv, LVM_GETHEADER, 0, 0); int n = hd ? (int)SendMessageW(hd, HDM_GETITEMCOUNT, 0, 0) : 1; SelectObject(d, ctl_font(lv));
    for (int k = 0; k < n; k++) { wchar_t s[512] = L""; LVITEMW it = {}; it.iSubItem = k; it.pszText = s; it.cchTextMax = 512; SendMessageW(lv, LVM_GETITEMTEXTW, i, (LPARAM)&it); RECT q = {}; q.top = k; q.left = LVIR_LABEL; SendMessageW(lv, LVM_GETSUBITEMRECT, i, (LPARAM)&q); if (k == 0) { RECT hr; if (hd && SendMessageW(hd, HDM_GETITEMRECT, 0, (LPARAM)&hr)) q.right = q.left + (hr.right - hr.left) - 4; }
        q.left += 5; q.right -= 3; text(d, s, q, sel ? RGB(255, 252, 230) : k == 1 ? RGB(122, 34, 10) : INK, RGB(30, 40, 6), DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX, sel); }
    return CDRF_SKIPDEFAULT;
}
static LRESULT CALLBACK list_proc(HWND h, UINT m, WPARAM wp, LPARAM lp, UINT_PTR, DWORD_PTR) {
    if (m == WM_NCDESTROY) RemoveWindowSubclass(h, list_proc, 1);
    if (m == LVM_SETBKCOLOR || m == LVM_SETTEXTBKCOLOR) lp = PAPER;
    if (m == LVM_SETTEXTCOLOR) lp = INK;
    if (m == LVM_SETEXTENDEDLISTVIEWSTYLE) { DWORD x = (DWORD)lp; x &= ~LVS_EX_GRIDLINES; x |= LVS_EX_DOUBLEBUFFER; lp = x; if (wp) wp |= LVS_EX_GRIDLINES | LVS_EX_DOUBLEBUFFER; }
    return DefSubclassProc(h, m, wp, lp);
}
// ---------------------------------------------------------------- окно целиком
struct Win { bool body, act = true, minbox = false, lite = false; int hot = 0, down = 0; };
static const int FT2 = 9, CAPH2 = 25;   // тонкая рама: карта и сетка
static bool is_lite(HWND h) { const Root *r = root_of(h); return r && r->lite; }
static bool has_cap(HWND h) { return (GetWindowLongW(h, GWL_STYLE) & WS_CAPTION) == WS_CAPTION; }
static void nc_sizes(HWND h, RECT &m) { if (is_lite(h)) m = {FT2, FT2 + (has_cap(h) ? CAPH2 : 0), FT2, FT2}; else m = {FT, FT + CAPH, FT, FT}; }
static RECT cap_btn(HWND h, int i) { RECT w; GetWindowRect(h, &w); bool l = is_lite(h); if (l && !has_cap(h)) return {-1, -1, -1, -1}; int f = l ? FT2 : FT, c = l ? CAPH2 : CAPH, x = w.right - w.left - f - (l ? 3 : 6) - 21 * (i + 1) - 4 * i, y = f + (c - 21) / 2; return {x, y, x + 21, y + 21}; }
static int cap_hit(HWND h, Win *q, POINT p) { RECT w; GetWindowRect(h, &w); p.x -= w.left; p.y -= w.top; for (int i = 0; i < (q->minbox ? 2 : 1); i++) { RECT r = cap_btn(h, i); if (PtInRect(&r, p)) return i + 1; } return 0; }
static void frame_paint(HDC d, int w, int h, bool lite = false) {   // рама поверх: углы и повторяющиеся стороны
    const int dv = lite ? 2 : 1, T = lite ? T_FRAME2 : T_FRAME, CN = CORNER / dv, MD = MID / dv, F = CN * 2 + MD, TK = 34 / dv; int cx = min(CN, w / 2), cy = min(CN, h / 2);
    auto H = [&](int sy, int y) { for (int x = cx; x < w - cx;) { int n = min(MD, w - cx - x); ablend(d, x, y, n, TK, T, CN, sy); x += n; } };
    auto V = [&](int sx, int x) { for (int y = cy; y < h - cy;) { int n = min(MD, h - cy - y); ablend(d, x, y, TK, n, T, sx, CN); y += n; } };
    H(0, 0); H(F - TK, h - TK); V(0, 0); V(F - TK, w - TK);
    ablend(d, 0, 0, cx, cy, T, 0, 0); ablend(d, w - cx, 0, cx, cy, T, F - cx, 0); ablend(d, 0, h - cy, cx, cy, T, 0, F - cy); ablend(d, w - cx, h - cy, cx, cy, T, F - cx, F - cy);
}
static void nc_paint(HWND h, Win *q) {
    HDC dc = GetWindowDC(h); if (!dc) return; RECT w; GetWindowRect(h, &w); OffsetRect(&w, -w.left, -w.top); RECT m; nc_sizes(h, m);
    ExcludeClipRect(dc, m.left, m.top, w.right - m.right, w.bottom - m.bottom);
    if (q->lite) {
        HDC mem = CreateCompatibleDC(dc); HBITMAP bm = CreateCompatibleBitmap(dc, w.right, w.bottom); HGDIOBJ o = SelectObject(mem, bm); tile(mem, w, T_DARK, 0, 0);
        if (has_cap(h)) {
            RECT b = cap_btn(h, 0), t = {FT2 + 12, FT2, b.left - 4, FT2 + CAPH2 - 1}; SelectObject(mem, g_ftitle); text(mem, wtext(h).c_str(), t, RGB(250, 232, 190), RGB(14, 7, 2), DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS, true);
            ablend(mem, b.left, b.top, 21, 21, T_CAP, (q->down == 1 && q->hot == 1 ? 1 : q->hot == 1 ? 2 : 0) * 21, 0);
        }
        RECT e = {m.left - 1, m.top - 1, w.right - m.right + 1, w.bottom - m.bottom + 1}; HBRUSH br = CreateSolidBrush(RGB(120, 82, 46)); FrameRect(mem, &e, br); DeleteObject(br);
        frame_paint(mem, w.right, w.bottom, true); BitBlt(dc, 0, 0, w.right, w.bottom, mem, 0, 0, SRCCOPY); SelectObject(mem, o); DeleteObject(bm); DeleteDC(mem);
    } else {
        HDC mem = CreateCompatibleDC(dc); HBITMAP bm = CreateCompatibleBitmap(dc, w.right, w.bottom); HGDIOBJ o = SelectObject(mem, bm);
        tile(mem, w, T_WOOD, m.left, m.top); RECT c = {FT - 4, FT - 4, w.right - FT + 4, FT + CAPH}; tile(mem, c, T_DARK, 0, 0);
        RECT ln = {FT - 4, FT + CAPH - 2, w.right - FT + 4, FT + CAPH - 1}; HBRUSH b1 = CreateSolidBrush(RGB(20, 12, 6)), b2 = CreateSolidBrush(RGB(214, 164, 116)); FillRect(mem, &ln, b1); OffsetRect(&ln, 0, 1); FillRect(mem, &ln, b2); DeleteObject(b1); DeleteObject(b2);
        // заголовок на дощечке в корнях
        std::wstring s = wtext(h); if (s.empty()) s = L"Назначить клавишу"; int nb = q->minbox ? 2 : 1, room = w.right - 2 * FT - 2 * (nb * 25 + 14); SelectObject(mem, g_ftitle); SIZE z; GetTextExtentPoint32W(mem, s.c_str(), (int)s.size(), &z);
        int tw = min(room, (int)z.cx + 56), W = g_t[T_TITLE].w; tw = max(tw, 60); int tx = (w.right - tw) / 2, ty = FT + (CAPH - 28) / 2 - 1, half = min(tw / 2, W / 2);
        ablend(mem, tx, ty, half, 28, T_TITLE, 0, 0); ablend(mem, tx + tw - half, ty, half, 28, T_TITLE, W - half, 0); for (int x = tx + half; x < tx + tw - half;) { int n = min(200, tx + tw - half - x); ablend(mem, x, ty, n, 28, T_TITLE, 100, 0); x += n; }
        RECT tr = {tx + 12, ty, tx + tw - 12, ty + 27}; text(mem, s.c_str(), tr, q->act ? RGB(255, 246, 216) : RGB(196, 176, 146), RGB(24, 10, 2), DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS, true);
        for (int i = 0; i < nb; i++) { RECT r = cap_btn(h, i); int st = q->down == i + 1 && q->hot == i + 1 ? 1 : q->hot == i + 1 ? 2 : 0; ablend(mem, r.left, r.top, 21, 21, T_CAP, (i * 3 + st) * 21, 0); }
        frame_paint(mem, w.right, w.bottom);
        BitBlt(dc, 0, 0, w.right, w.bottom, mem, 0, 0, SRCCOPY); SelectObject(mem, o); DeleteObject(bm); DeleteDC(mem);
    }
    ReleaseDC(h, dc);
}
static void shape(HWND h) {   // форма окна по раме: рваный край, листья
    RECT w; GetWindowRect(h, &w); int W = w.right - w.left, H = w.bottom - w.top; bool lite = is_lite(h); if (W < 80 || H < 80) return;
    BITMAPINFO bi = {}; bi.bmiHeader = {sizeof(BITMAPINFOHEADER), W, -H, 1, 32, BI_RGB}; BYTE *px; HDC d = CreateCompatibleDC(nullptr); HBITMAP b = CreateDIBSection(d, &bi, DIB_RGB_COLORS, (void **)&px, nullptr, 0); if (!b) { DeleteDC(d); return; }
    HGDIOBJ o = SelectObject(d, b); frame_paint(d, W, H, lite); GdiFlush(); const int INS = lite ? 4 : 8;
    HRGN rg = CreateRectRgn(INS, INS, W - INS, H - INS); std::vector<RECT> rs;
    auto on = [&](int x, int y) { return px[(y * W + x) * 4 + 3] > 127; };
    for (int y = 0; y < H; y++) { bool mid = y >= INS && y < H - INS; for (int x = 0; x < W;) { if (mid && x == INS) { x = W - INS; continue; } if (!on(x, y)) { x++; continue; } int s = x; while (x < W && !(mid && x == INS) && on(x, y)) x++; rs.push_back({s, y, x, y + 1}); } }
    for (size_t i = 0; i < rs.size(); i += 1500) { size_t n = min<size_t>(1500, rs.size() - i); std::vector<BYTE> buf(sizeof(RGNDATAHEADER) + n * sizeof(RECT)); RGNDATA *rd = (RGNDATA *)buf.data(); rd->rdh = {sizeof(RGNDATAHEADER), RDH_RECTANGLES, (DWORD)n, (DWORD)(n * sizeof(RECT)), {0, 0, W, H}}; memcpy(rd->Buffer, &rs[i], n * sizeof(RECT)); if (HRGN r2 = ExtCreateRegion(nullptr, (DWORD)buf.size(), rd)) { CombineRgn(rg, rg, r2, RGN_OR); DeleteObject(r2); } }
    SelectObject(d, o); DeleteObject(b); DeleteDC(d); SetWindowRgn(h, rg, TRUE);
}
static void box_child(HWND h, HWND c, HDC d) {   // рамка-выемка вокруг полей и списков
    wchar_t n[32]; GetClassNameW(c, n, 32); if (!IsWindowVisible(c) || (lstrcmpiW(n, L"EDIT") && lstrcmpiW(n, WC_LISTVIEWW))) return;
    RECT r; GetWindowRect(c, &r); MapWindowPoints(nullptr, h, (POINT *)&r, 2); InflateRect(&r, 1, 1); HBRUSH a = CreateSolidBrush(RGB(48, 28, 12)), b = CreateSolidBrush(RGB(220, 172, 124)); FrameRect(d, &r, a); InflateRect(&r, 1, 1); FrameRect(d, &r, b); DeleteObject(a); DeleteObject(b);
}
static LRESULT CALLBACK win_proc(HWND h, UINT m, WPARAM wp, LPARAM lp, UINT_PTR, DWORD_PTR ref) {
    Win *q = (Win *)ref;
    switch (m) {
    case WM_NCDESTROY: { RemoveWindowSubclass(h, win_proc, 1); LRESULT r = DefSubclassProc(h, m, wp, lp); delete q; return r; }
    case WM_NCCALCSIZE: if (IsIconic(h)) break; { RECT *r = wp ? &((NCCALCSIZE_PARAMS *)lp)->rgrc[0] : (RECT *)lp, k; nc_sizes(h, k); r->left += k.left; r->top += k.top; r->right -= k.right; r->bottom -= k.bottom; return 0; }
    case WM_NCPAINT: if (IsIconic(h)) break; nc_paint(h, q); return 0;
    case WM_NCACTIVATE: q->act = wp; if (IsIconic(h)) break; nc_paint(h, q); return TRUE;
    case 0xAE: case 0xAF: return 0;   // WM_NCUAHDRAWCAPTION / DRAWFRAME: темы Windows рисуют заголовок в обход
    case WM_SETTEXT: { LONG s = GetWindowLongW(h, GWL_STYLE); SetWindowLongW(h, GWL_STYLE, s & ~WS_VISIBLE); LRESULT r = DefSubclassProc(h, m, wp, lp); SetWindowLongW(h, GWL_STYLE, s); nc_paint(h, q); return r; }
    case WM_NCHITTEST: { POINT p = {GET_X_LPARAM(lp), GET_Y_LPARAM(lp)}; if (q->lite) { RECT c; GetClientRect(h, &c); MapWindowPoints(h, nullptr, (POINT *)&c, 2); if (PtInRect(&c, p)) return DefSubclassProc(h, m, wp, lp); } if (int c = cap_hit(h, q, p)) return c == 1 ? HTCLOSE : HTMINBUTTON; RECT w; GetWindowRect(h, &w); bool sz = GetWindowLongW(h, GWL_STYLE) & WS_THICKFRAME;
        if (sz) { bool l = p.x < w.left + 10, r = p.x >= w.right - 10, t = p.y < w.top + 8, b = p.y >= w.bottom - 10; if (t) return l ? HTTOPLEFT : r ? HTTOPRIGHT : HTTOP; if (b) return l ? HTBOTTOMLEFT : r ? HTBOTTOMRIGHT : HTBOTTOM; if (l) return HTLEFT; if (r) return HTRIGHT; }
        { RECT k; nc_sizes(h, k); if (p.y < w.top + k.top) return HTCAPTION; } RECT c; GetClientRect(h, &c); MapWindowPoints(h, nullptr, (POINT *)&c, 2); return PtInRect(&c, p) ? HTCLIENT : HTBORDER; }
    case WM_NCMOUSEMOVE: { POINT p = {GET_X_LPARAM(lp), GET_Y_LPARAM(lp)}; int c = cap_hit(h, q, p); if (c != q->hot) { q->hot = c; nc_paint(h, q); TRACKMOUSEEVENT t = {sizeof t, TME_LEAVE | TME_NONCLIENT, h, 0}; TrackMouseEvent(&t); } if (c) return 0; break; }
    case WM_NCMOUSELEAVE: if (q->hot) { q->hot = 0; nc_paint(h, q); } break;
    case WM_NCLBUTTONDOWN: if (wp == HTCLOSE || wp == HTMINBUTTON) { q->down = wp == HTCLOSE ? 1 : 2; q->hot = q->down; nc_paint(h, q); SetCapture(h); return 0; } break;
    case WM_MOUSEMOVE: if (q->down) { POINT p; GetCursorPos(&p); int c = cap_hit(h, q, p); if (c != q->hot) { q->hot = c; nc_paint(h, q); } return 0; } break;
    case WM_CAPTURECHANGED: if (q->down) { q->down = 0; nc_paint(h, q); } break;
    case WM_NCLBUTTONUP: case WM_LBUTTONUP: if (q->down) {   // быстрый щелчок: отпускание приходит ещё как NC
         POINT p; GetCursorPos(&p); int d = q->down; bool ok = cap_hit(h, q, p) == d; q->down = 0; q->hot = 0; ReleaseCapture(); nc_paint(h, q); if (ok) PostMessageW(h, WM_SYSCOMMAND, d == 1 ? SC_CLOSE : SC_MINIMIZE, 0); return 0; } break;
    case WM_SIZE: { LRESULT r = DefSubclassProc(h, m, wp, lp); if (wp != SIZE_MINIMIZED) { shape(h); InvalidateRect(h, nullptr, TRUE); } return r; }
    case WM_GETMINMAXINFO: { LRESULT r = DefSubclassProc(h, m, wp, lp); return r; }
    case WM_ERASEBKGND: if (!q->body) break; { HDC d = (HDC)wp; RECT r; GetClientRect(h, &r); tile(d, r, T_WOOD, 0, 0); for (HWND c = GetWindow(h, GW_CHILD); c; c = GetWindow(c, GW_HWNDNEXT)) box_child(h, c, d); return 1; }
    case WM_CTLCOLORSTATIC: case WM_CTLCOLOREDIT: case WM_CTLCOLORBTN: case WM_CTLCOLORLISTBOX: if (!q->body) break; { wchar_t n[32]; GetClassNameW((HWND)lp, n, 32); HDC d = (HDC)wp; SetTextColor(d, IsWindowEnabled((HWND)lp) ? INK : GREYTXT);
        if (!lstrcmpiW(n, L"EDIT") || m == WM_CTLCOLORLISTBOX) { SetBkMode(d, OPAQUE); SetBkColor(d, PAPER); static HBRUSH s = CreateSolidBrush(PAPER); return (LRESULT)s; }
        POINT p = {0, 0}; MapWindowPoints((HWND)lp, h, &p, 1); static HBRUSH wb = CreatePatternBrush(g_t[T_WOOD].bmp); SetBrushOrgEx(d, -p.x, -p.y, nullptr); SetBkMode(d, TRANSPARENT); return (LRESULT)wb; }
    case WM_NOTIFY: if (q->body) { NMHDR *n = (NMHDR *)lp; if (n->code == NM_CUSTOMDRAW) { wchar_t c[32]; GetClassNameW(n->hwndFrom, c, 32); if (!lstrcmpiW(c, WC_LISTVIEWW)) return list_draw(n->hwndFrom, (NMLVCUSTOMDRAW *)lp); } } break;
    }
    return DefSubclassProc(h, m, wp, lp);
}
static void skin_child(HWND h) {
    wchar_t c[64]; GetClassNameW(h, c, 64); DWORD_PTR x; if (GetWindowSubclass(h, btn_proc, 1, &x) || GetPropW(h, L"uosk")) return;
    auto flat = [&] { SetWindowLongW(h, GWL_STYLE, GetWindowLongW(h, GWL_STYLE) & ~WS_BORDER); SetWindowLongW(h, GWL_EXSTYLE, GetWindowLongW(h, GWL_EXSTYLE) & ~WS_EX_CLIENTEDGE); SetWindowPos(h, nullptr, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED); };
    if (!lstrcmpiW(c, L"BUTTON")) { if ((GetWindowLongW(h, GWL_STYLE) & BS_TYPEMASK) == BS_GROUPBOX) return; SetWindowSubclass(h, btn_proc, 1, 0); }
    else if (!lstrcmpiW(c, L"STATIC")) { LONG t = GetWindowLongW(h, GWL_STYLE) & SS_TYPEMASK; if (t <= SS_RIGHT || t == SS_LEFTNOWORDWRAP) SetWindowSubclass(h, static_proc, 1, 0); }
    else if (!lstrcmpiW(c, WC_TABCONTROLW)) SetWindowSubclass(h, tab_proc, 1, 0);
    else if (!lstrcmpiW(c, WC_COMBOBOXW)) SetWindowSubclass(h, combo_proc, 1, 0);
    else if (!lstrcmpiW(c, PROGRESS_CLASSW)) SetWindowSubclass(h, prog_proc, 1, 0);
    else if (!lstrcmpiW(c, WC_HEADERW)) SetWindowSubclass(h, header_proc, 1, 0);
    else if (!lstrcmpiW(c, L"EDIT")) { flat(); if (GetWindowLongW(h, GWL_STYLE) & WS_VSCROLL) sb_attach(h); }
    else if (!lstrcmpiW(c, WC_LISTVIEWW)) { SetWindowSubclass(h, list_proc, 1, 0); flat(); SendMessageW(h, LVM_SETEXTENDEDLISTVIEWSTYLE, LVS_EX_GRIDLINES, 0); SendMessageW(h, LVM_SETBKCOLOR, 0, PAPER); SendMessageW(h, LVM_SETTEXTBKCOLOR, 0, PAPER); SendMessageW(h, LVM_SETTEXTCOLOR, 0, INK); sb_attach(h); }
    else return;
    SetPropW(h, L"uosk", (HANDLE)1); InvalidateRect(h, nullptr, TRUE);
}
static BOOL CALLBACK each_child(HWND h, LPARAM) { skin_child(h); return TRUE; }
static void lite_window(HWND h) {   // окно со своим рисованием: снаружи тот же размер, внутри место под тонкую раму
    Win *q = new Win; q->body = false; q->lite = true; SetWindowSubclass(h, win_proc, 1, (DWORD_PTR)q);
    SetWindowPos(h, nullptr, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED); shape(h); RedrawWindow(h, nullptr, nullptr, RDW_INVALIDATE | RDW_FRAME);
}
static void skin_window(HWND h, const Root *r) {
    if (GetPropW(h, L"uosk") || !ready()) return;
    SetPropW(h, L"uosk", (HANDLE)1);
    if (HMODULE u = LoadLibraryW(L"uxtheme.dll")) { typedef HRESULT(WINAPI * F)(HWND, LPCWSTR, LPCWSTR); if (F f = (F)(void *)GetProcAddress(u, "SetWindowTheme")) f(h, L"", L""); }
    if (HMODULE u = LoadLibraryW(L"dwmapi.dll")) { typedef HRESULT(WINAPI * F)(HWND, DWORD, LPCVOID, DWORD); if (F f = (F)(void *)GetProcAddress(u, "DwmSetWindowAttribute")) { int p = 1; f(h, 2, &p, sizeof p); p = 1; f(h, 33, &p, sizeof p); } }   // рамку рисуем сами, без скруглений Windows 11
    if (r->lite) { lite_window(h); return; }
    RECT c, w, k; GetClientRect(h, &c); GetWindowRect(h, &w); nc_sizes(h, k); Win *q = new Win; q->body = r->body; q->minbox = GetWindowLongW(h, GWL_STYLE) & WS_MINIMIZEBOX;
    SetWindowSubclass(h, win_proc, 1, (DWORD_PTR)q);
    int W = c.right + k.left + k.right, H = c.bottom + k.top + k.bottom, x = w.left - (W - (w.right - w.left)) / 2, y = w.top;   // внутри столько же места, сколько было
    MONITORINFO mi = {sizeof mi}; if (GetMonitorInfoW(MonitorFromWindow(h, MONITOR_DEFAULTTONEAREST), &mi)) { x = max((int)mi.rcWork.left, min(x, (int)mi.rcWork.right - W)); y = max((int)mi.rcWork.top, min(y, (int)mi.rcWork.bottom - H)); }
    SetWindowPos(h, nullptr, x, y, W, H, SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED); shape(h);
    if (r->body) EnumChildWindows(h, each_child, 0);
    RedrawWindow(h, nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_FRAME | RDW_ALLCHILDREN);
}
static void menu_look(HMENU m) { if (!ready()) return; MENUINFO mi = {sizeof mi, MIM_BACKGROUND | MIM_APPLYTOSUBMENUS}; mi.hbrBack = g_br_paper; SetMenuInfo(m, &mi); }
// Сетка, лут, панель запасов, таймеры и карта рисуют себя сами заливками известных цветов: по цвету понятно, что это, и вместо заливки ставится дерево.
static COLORREF br_color(HBRUSH b) { LOGBRUSH l; return GetObjectW(b, sizeof l, &l) == sizeof l && l.lbStyle == BS_SOLID ? l.lbColor : CLR_INVALID; }
static void solid(HDC d, const RECT &r, COLORREF c) { HBRUSH b = CreateSolidBrush(c); FillRect(d, &r, b); DeleteObject(b); }
static void edge(HDC d, const RECT &r, COLORREF lt, COLORREF rb) { RECT a = {r.left, r.top, r.right, r.top + 1}; solid(d, a, lt); a = {r.left, r.top, r.left + 1, r.bottom}; solid(d, a, lt); a = {r.left, r.bottom - 1, r.right, r.bottom}; solid(d, a, rb); a = {r.right - 1, r.top, r.right, r.bottom}; solid(d, a, rb); }
static bool own_fill(HDC d, const RECT &r, HBRUSH b) {
    COLORREF c = br_color(b); int w = r.right - r.left, h = r.bottom - r.top; if (w <= 0 || h <= 0) return false;
    switch (c) {
    case 0x141618: case 0x151515: case 0x161a1c: if (!ready()) return false; tile(d, r, T_DARK, 0, 0); return true;                // фон панели и таймеров; сетки; строка карты
    case 0x222222: if (!ready()) return false; if (w > h * 3 / 2) plate(d, r, T_BTN, 192, 48); else tile(d, r, T_SLOT, 0, 0); return true;   // кнопка; ячейка
    case 0x18242a: if (!ready()) return false; { tile(d, r, T_DARK, 37, 19); RECT a = {r.left, r.top, r.right, r.top + 1}; solid(d, a, RGB(132, 92, 52)); a = {r.left, r.bottom - 1, r.right, r.bottom}; solid(d, a, RGB(24, 13, 6)); } return true;   // заголовок трупа
    case 0x4a4a4a: if (!ready()) return false; solid(d, r, RGB(176, 122, 72)); return true;   // полоса прокрутки
    }
    return false;
}
static bool own_frame(HDC d, const RECT &r, HBRUSH b) {
    COLORREF c = br_color(b); int w = r.right - r.left, h = r.bottom - r.top;
    switch (c) {
    case 0x4a4a4a: if (!ready()) return false; if (w <= h * 3 / 2) edge(d, r, RGB(24, 13, 6), RGB(146, 100, 56)); return true;   // ячейка — выемка; у кнопки край уже свой
    case 0x2a2a2a: if (!ready()) return false; edge(d, r, RGB(30, 17, 9), RGB(72, 46, 26)); return true;
    case 0x3c5a6e: if (!ready()) return false; {   // панель, таймеры: бронзовая кромка и плющ по углам
        edge(d, r, RGB(20, 11, 5), RGB(20, 11, 5)); RECT q = {r.left + 1, r.top + 1, r.right - 1, r.bottom - 1}; edge(d, q, RGB(190, 134, 80), RGB(110, 72, 40)); int z = min(22, h * 2 / 3), F = g_t[T_FRAME2].w; ablend(d, r.left, r.top, z, z, T_FRAME2, 0, 0, 30, 30); ablend(d, r.right - z, r.top, z, z, T_FRAME2, F - 30, 0, 30, 30); ablend(d, r.left, r.bottom - z, z, z, T_FRAME2, 0, F - 30, 30, 30); ablend(d, r.right - z, r.bottom - z, z, z, T_FRAME2, F - 30, F - 30, 30, 30); } return true;
    }
    return false;
}
static HHOOK g_hook;
static LRESULT CALLBACK hook(int code, WPARAM wp, LPARAM lp) {
    if (code == HC_ACTION) {
        CWPRETSTRUCT *m = (CWPRETSTRUCT *)lp;
        if (m->message == WM_CREATE && m->lResult != -1) {
            HWND p = GetAncestor(m->hwnd, GA_ROOT);
            if (p && p != m->hwnd && GetPropW(p, L"uosk")) { const Root *r = root_of(p); if (r && r->body) skin_child(m->hwnd); }
        } else if (m->message == WM_WINDOWPOSCHANGED && (((WINDOWPOS *)m->lParam)->flags & SWP_SHOWWINDOW) && !GetPropW(m->hwnd, L"uosk")) {
            if (const Root *r = root_of(m->hwnd)) skin_window(m->hwnd, r);
        } else if (m->message == WM_INITMENUPOPUP && !HIWORD(m->lParam) && ready()) {   // меню: пергамент под пунктами
            menu_look((HMENU)m->wParam);
        }
    }
    return CallNextHookEx(g_hook, code, wp, lp);
}
static void install(HINSTANCE res, const Root *roots, int n) { g_res = res; g_roots = roots; g_nroots = n; g_hook = SetWindowsHookExW(WH_CALLWNDPROCRET, hook, nullptr, GetCurrentThreadId()); }
}  // namespace skin
