// UOPlus_skin.dll — лесной вид окон UO+ внутри игры. Подгружается потоком интерфейса UOPlus.dll; нет файла — окна прежние.
// Выключить: uoplus.ini, [ui] skin=0
#include <vector>
#include "skin.h"
static const skin::Root ROOTS[] = {{L"UOPlusKeys", true}, {L"UOPlusKeyEdit", true}, {L"UOPlusAmount", true}, {L"UOPlusInfo", true}, {L"UOPlusKeyCap", false}, {L"UOPlusGrid", false, true}, {L"UOPlusMap", false, true}};
static HINSTANCE g_self;
static decltype(&TrackPopupMenu) g_track;
static BOOL WINAPI my_track(HMENU m, UINT f, int x, int y, int r, HWND h, const RECT *rc) { skin::menu_look(m); return g_track(m, f, x, y, r, h, rc); }
static int WINAPI my_fill(HDC d, const RECT *r, HBRUSH b) { return skin::own_fill(d, *r, b) ? 1 : FillRect(d, r, b); }
static int WINAPI my_frame(HDC d, const RECT *r, HBRUSH b) { return skin::own_frame(d, *r, b) ? 1 : FrameRect(d, r, b); }
static BOOL WINAPI my_adjust(LPRECT r, DWORD st, BOOL menu, DWORD ex) {   // сетка считает по ней свой размер — отвечаем нашей рамой
    if (st == 0x80c80000 && ex == WS_EX_TOOLWINDOW && skin::ready()) { r->left -= skin::FT2; r->right += skin::FT2; r->bottom += skin::FT2; r->top -= skin::FT2 + skin::CAPH2; return TRUE; }
    return AdjustWindowRectEx(r, st, menu, ex);
}
static void swap(HMODULE m, const char *name, void *to, void **was) {   // подменить функцию user32 в импорте UOPlus.dll
    BYTE *b = (BYTE *)m; auto *nt = (IMAGE_NT_HEADERS *)(b + ((IMAGE_DOS_HEADER *)b)->e_lfanew);
    DWORD rva = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT].VirtualAddress; if (!rva) return;
    void *want = (void *)GetProcAddress(GetModuleHandleW(L"user32.dll"), name); if (!want) return;
    for (auto *d = (IMAGE_IMPORT_DESCRIPTOR *)(b + rva); d->Name; d++) for (void **t = (void **)(b + d->FirstThunk); *t; t++) if (*t == want) {
        DWORD o; if (!VirtualProtect(t, 4, PAGE_READWRITE, &o)) return; if (was) *was = *t; *t = to; VirtualProtect(t, 4, o, &o); return; }
}
// Зовёт поток интерфейса UOPlus.dll сразу после загрузки (см. tools/patch_skin_loader.py), №1 в экспорте
extern "C" void WINAPI skin_start() {
    static bool once; if (once) return; once = true;
    wchar_t p[MAX_PATH]; GetModuleFileNameW(g_self, p, MAX_PATH); if (wchar_t *s = wcsrchr(p, L'\\')) lstrcpyW(s + 1, L"uoplus.ini");
    if (GetPrivateProfileIntW(L"ui", L"skin", 1, p)) {
        skin::install(g_self, ROOTS, 7);
        HMODULE uo = nullptr;   // меню UO+ открывает без оповещений — подменяем ему TrackPopupMenu, чтобы успеть задать фон
        if (GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, (LPCWSTR)__builtin_return_address(0), &uo) && uo) {
            swap(uo, "TrackPopupMenu", (void *)my_track, (void **)&g_track);
            swap(uo, "FillRect", (void *)my_fill, nullptr); swap(uo, "FrameRect", (void *)my_frame, nullptr); swap(uo, "AdjustWindowRectEx", (void *)my_adjust, nullptr);
        }
    }
}
BOOL WINAPI DllMain(HINSTANCE h, DWORD why, LPVOID) {   // здесь ничего не делать: держится замок загрузчика
    if (why == DLL_PROCESS_ATTACH) { g_self = h; DisableThreadLibraryCalls(h); }
    return TRUE;
}
