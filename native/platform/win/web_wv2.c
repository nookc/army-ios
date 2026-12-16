/*
 * web_wv2.c - v8h-88g: "The gioi 3D" tren Windows bang WebView2 (Edge Chromium co san tren Win10/11).
 * Duoc #include vao main.c (dung chung gWnd, gDataDir, gCanvasRc, gPadRc, wu8/u8w, plat_log).
 *
 *  - WebView2Loader.dll (Microsoft, ky so, giay phep BSD-3) + web3d/index.html + web3d/the_gioi.js nam trong exe
 *    (RCDATA 201..203), giai nen ra %LOCALAPPDATA%\Army250 khi can.
 *  - JS -> game: window.chrome.webview.postMessage(s)  => j2n_web_day(s)
 *  - game -> JS: ExecuteScript("window.TG&&TG.nhan(json)") tren luong giao dien
 *  - may khong co WebView2 Runtime: plat_web_co() = 0 -> game dung ban 3D du phong nhu cu
 * Giao dien COM khai bao tay (thu tu ham theo WebView2.h ban 1.0.992).
 */
#include <objbase.h>

#define WM_APP_WEB (WM_APP + 9)

typedef struct WvUnk WvUnk;
typedef struct WvUnkVtbl {
    HRESULT(STDMETHODCALLTYPE *QueryInterface)(void *, REFIID, void **);
    ULONG(STDMETHODCALLTYPE *AddRef)(void *);
    ULONG(STDMETHODCALLTYPE *Release)(void *);
} WvUnkVtbl;
struct WvUnk { const WvUnkVtbl *v; };

/* ICoreWebView2Environment */
typedef struct WvEnv { struct {
    WvUnkVtbl u;
    HRESULT(STDMETHODCALLTYPE *CreateCoreWebView2Controller)(void *, HWND, void *handler);
} *v; } WvEnv;

/* ICoreWebView2Controller */
typedef struct WvCtl { struct {
    WvUnkVtbl u;
    void *get_IsVisible;
    HRESULT(STDMETHODCALLTYPE *put_IsVisible)(void *, BOOL);
    void *get_Bounds;
    HRESULT(STDMETHODCALLTYPE *put_Bounds)(void *, RECT);
    void *get_ZoomFactor, *put_ZoomFactor, *add_ZoomFactorChanged, *remove_ZoomFactorChanged, *SetBoundsAndZoomFactor;
    HRESULT(STDMETHODCALLTYPE *MoveFocus)(void *, int reason);
    void *add_MoveFocusRequested, *remove_MoveFocusRequested, *add_GotFocus, *remove_GotFocus, *add_LostFocus,
        *remove_LostFocus, *add_AcceleratorKeyPressed, *remove_AcceleratorKeyPressed, *get_ParentWindow, *put_ParentWindow;
    HRESULT(STDMETHODCALLTYPE *NotifyParentWindowPositionChanged)(void *);
    HRESULT(STDMETHODCALLTYPE *Close)(void *);
    HRESULT(STDMETHODCALLTYPE *get_CoreWebView2)(void *, void **);
} *v; } WvCtl;

/* ICoreWebView2 (chi phan dau) */
typedef struct WvView { struct {
    WvUnkVtbl u;
    HRESULT(STDMETHODCALLTYPE *get_Settings)(void *, void **);
    void *get_Source;
    HRESULT(STDMETHODCALLTYPE *Navigate)(void *, LPCWSTR);
    void *NavigateToString;
    void *ev[22];               /* add/remove NavigationStarting .. ScriptToExecuteOnDocumentCreated (11 cap) */
    HRESULT(STDMETHODCALLTYPE *ExecuteScript)(void *, LPCWSTR, void *handler);
    void *CapturePreview, *Reload, *PostWebMessageAsJson, *PostWebMessageAsString;
    HRESULT(STDMETHODCALLTYPE *add_WebMessageReceived)(void *, void *handler, int64_t *token);
} *v; } WvView;

/* ICoreWebView2Settings */
typedef struct WvSet { struct {
    WvUnkVtbl u;
    void *g1, *p1, *g2, *p2, *g3;
    HRESULT(STDMETHODCALLTYPE *put_AreDefaultScriptDialogsEnabled)(void *, BOOL);
    void *g4;
    HRESULT(STDMETHODCALLTYPE *put_IsStatusBarEnabled)(void *, BOOL);
    void *g5;
    HRESULT(STDMETHODCALLTYPE *put_AreDevToolsEnabled)(void *, BOOL);
    void *g6;
    HRESULT(STDMETHODCALLTYPE *put_AreDefaultContextMenusEnabled)(void *, BOOL);
    void *g7, *p7, *g8;
    HRESULT(STDMETHODCALLTYPE *put_IsZoomControlEnabled)(void *, BOOL);
} *v; } WvSet;

/* ICoreWebView2WebMessageReceivedEventArgs */
typedef struct WvMsg { struct {
    WvUnkVtbl u;
    void *get_Source, *get_WebMessageAsJson;
    HRESULT(STDMETHODCALLTYPE *TryGetWebMessageAsString)(void *, LPWSTR *);
} *v; } WvMsg;

/* --- 3 doi tuong xu ly (handler) tu viet: IUnknown + Invoke */
typedef struct WvHandler {
    const void *v;
    LONG ref;
} WvHandler;
static HRESULT STDMETHODCALLTYPE wvh_qi(void *s, REFIID r, void **o) {
    (void)r;
    *o = s;
    InterlockedIncrement(&((WvHandler *)s)->ref);
    return S_OK;
}
static ULONG STDMETHODCALLTYPE wvh_add(void *s) { return (ULONG)InterlockedIncrement(&((WvHandler *)s)->ref); }
static ULONG STDMETHODCALLTYPE wvh_rel(void *s) { return (ULONG)InterlockedDecrement(&((WvHandler *)s)->ref); } /* tinh, khong giai phong */

typedef HRESULT(WINAPI *pfCreateEnv)(LPCWSTR, LPCWSTR, void *, void *);
typedef HRESULT(WINAPI *pfVer)(LPCWSTR, LPWSTR *);

static HMODULE gWvDll;
static int gWvCo = -1;               /* -1 chua kiem, 0 khong co runtime, 1 co */
static int gWvTrangThai;             /* 0 chua tao, 1 dang tao, 2 san sang, -1 loi */
static volatile LONG gWvMuon;        /* game muon mo trang 3D */
static int gWvDangHien;
static WvCtl *gWvCtl;
static WvView *gWvView;
static CRITICAL_SECTION gWvCs;
static int gWvCsInit;
typedef struct wv_tin { struct wv_tin *sau; wchar_t s[1]; } wv_tin;
static wv_tin *gWvDau, *gWvCuoi;

static void wv_cs(void) {
    if (!gWvCsInit) {
        InitializeCriticalSection(&gWvCs);
        gWvCsInit = 1;
    }
}

/* ghi tai nguyen RCDATA id ra tep (chi ghi lai khi kich thuoc khac) */
static int wv_giai_nen(int id, const wchar_t *duong) {
    HRSRC r = FindResourceW(0, MAKEINTRESOURCEW(id), (LPCWSTR)RT_RCDATA);
    if (!r) return 0;
    HGLOBAL g = LoadResource(0, r);
    const void *p = g ? LockResource(g) : 0;
    DWORD n = SizeofResource(0, r);
    if (!p || !n) return 0;
    WIN32_FILE_ATTRIBUTE_DATA fa;
    if (GetFileAttributesExW(duong, GetFileExInfoStandard, &fa) && fa.nFileSizeHigh == 0 && fa.nFileSizeLow == n) {
        /* cung kich thuoc: so noi dung de chac (tep JS co the cung co nhung khac ban) */
        HANDLE f = CreateFileW(duong, GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING, 0, 0);
        if (f != INVALID_HANDLE_VALUE) {
            void *b = malloc(n);
            DWORD rd = 0;
            int giong = b && ReadFile(f, b, n, &rd, 0) && rd == n && !memcmp(b, p, n);
            free(b);
            CloseHandle(f);
            if (giong) return 1;
        }
    }
    HANDLE f = CreateFileW(duong, GENERIC_WRITE, 0, 0, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0);
    if (f == INVALID_HANDLE_VALUE) return 0;
    DWORD w = 0;
    int ok = WriteFile(f, p, n, &w, 0) && w == n;
    CloseHandle(f);
    return ok;
}

static void wv_duong(wchar_t *o, size_t cap, const wchar_t *duoi) {
    wchar_t *d = u8w(gDataDir);
    _snwprintf(o, cap - 1, L"%ls\\%ls", d, duoi);
    o[cap - 1] = 0;
    free(d);
}

int plat_web_co(void) {
    wv_cs();
    EnterCriticalSection(&gWvCs);
    if (gWvCo < 0) {
        gWvCo = 0;
        if (getenv("ARMY_KHONG_3D") == NULL) {
            wchar_t dll[MAX_PATH + 64];
            wv_duong(dll, MAX_PATH + 64, L"WebView2Loader.dll");
            if (wv_giai_nen(201, dll)) gWvDll = LoadLibraryW(dll);
            pfVer ver = gWvDll ? (pfVer)(void *)GetProcAddress(gWvDll, "GetAvailableCoreWebView2BrowserVersionString") : 0;
            LPWSTR v = 0;
            if (ver && SUCCEEDED(ver(0, &v)) && v) {
                char *u = wu8(v), b[200];
                snprintf(b, sizeof b, "[web] WebView2 Runtime %s", u);
                plat_log(b);
                free(u);
                CoTaskMemFree(v);
                gWvCo = 1;
            } else plat_log("[web] khong co WebView2 Runtime -> dung ban 3D du phong");
        }
    }
    int r = gWvCo;
    LeaveCriticalSection(&gWvCs);
    return r;
}

static void wv_xoa_hang(void) {
    EnterCriticalSection(&gWvCs);
    while (gWvDau) {
        wv_tin *c = gWvDau;
        gWvDau = c->sau;
        free(c);
    }
    gWvCuoi = 0;
    LeaveCriticalSection(&gWvCs);
}

int plat_web_mo(const char *trang) {
    (void)trang;
    if (!plat_web_co()) return 0;
    wv_xoa_hang();
    InterlockedExchange(&gWvMuon, 1);
    PostMessageW(gWnd, WM_APP_WEB, 0, 0);
    return 1;
}

void plat_web_dong(void) {
    InterlockedExchange(&gWvMuon, 0);
    wv_cs();
    wv_xoa_hang();
    if (gWnd) PostMessageW(gWnd, WM_APP_WEB, 0, 0);
}

void plat_web_gui(const char *json) {
    if (!gWvMuon || !json) return;
    wchar_t *w = u8w(json);
    size_t n = wcslen(w);
    static const wchar_t dau[] = L"window.TG&&TG.nhan(", cuoi[] = L")";
    wv_tin *t = (wv_tin *)malloc(sizeof(wv_tin) + (n + 32) * sizeof(wchar_t));
    if (!t) { free(w); return; }
    t->sau = 0;
    _snwprintf(t->s, n + 31, L"%ls%ls%ls", dau, w, cuoi);
    t->s[n + 30] = 0;
    free(w);
    EnterCriticalSection(&gWvCs);
    if (gWvCuoi) gWvCuoi->sau = t; else gWvDau = t;
    gWvCuoi = t;
    LeaveCriticalSection(&gWvCs);
    PostMessageW(gWnd, WM_APP_WEB, 0, 0);
}

/* khung 3D: rong het chieu ngang, tren ban phim ao */
static void wv_dat_khung(void) {
    if (!gWvCtl) return;
    RECT r;
    GetClientRect(gWnd, &r);
    r.bottom = gPadRc.top > 0 ? gPadRc.top : r.bottom;
    gWvCtl->v->put_Bounds(gWvCtl, r);
}

static HRESULT STDMETHODCALLTYPE wv_nhan_tin(void *s, void *sender, void *args) {
    (void)s;
    (void)sender;
    LPWSTR w = 0;
    WvMsg *m = (WvMsg *)args;
    if (m && SUCCEEDED(m->v->TryGetWebMessageAsString(m, &w)) && w) {
        char *u = wu8(w);
        if (gWvMuon) j2n_web_day(u);
        free(u);
        CoTaskMemFree(w);
    }
    return S_OK;
}
static const struct { WvUnkVtbl u; void *inv; } kWvTinVt = {{wvh_qi, wvh_add, wvh_rel}, (void *)wv_nhan_tin};
static WvHandler gWvTinH = {&kWvTinVt, 1};

static void wv_buoc(void);

static HRESULT STDMETHODCALLTYPE wv_ctl_xong(void *s, HRESULT kq, void *ctl) {
    (void)s;
    if (FAILED(kq) || !ctl) {
        char b[80];
        snprintf(b, sizeof b, "[web] tao WebView2 loi 0x%08lx", (unsigned long)kq);
        plat_log(b);
        gWvTrangThai = -1;
        return S_OK;
    }
    gWvCtl = (WvCtl *)ctl;
    ((WvUnk *)ctl)->v->AddRef(ctl);
    gWvCtl->v->get_CoreWebView2(gWvCtl, (void **)&gWvView);
    WvSet *st = 0;
    if (gWvView && SUCCEEDED(gWvView->v->get_Settings(gWvView, (void **)&st)) && st) {
        st->v->put_AreDefaultScriptDialogsEnabled(st, FALSE);
        st->v->put_IsStatusBarEnabled(st, FALSE);
        st->v->put_AreDevToolsEnabled(st, FALSE);
        st->v->put_AreDefaultContextMenusEnabled(st, FALSE);
        st->v->put_IsZoomControlEnabled(st, FALSE);
        ((WvUnk *)st)->v->Release(st);
    }
    int64_t tk = 0;
    if (gWvView) gWvView->v->add_WebMessageReceived(gWvView, &gWvTinH, &tk);
    gWvCtl->v->put_IsVisible(gWvCtl, FALSE);
    gWvTrangThai = 2;
    plat_log("[web] WebView2 san sang");
    wv_buoc();
    return S_OK;
}
static const struct { WvUnkVtbl u; void *inv; } kWvCtlVt = {{wvh_qi, wvh_add, wvh_rel}, (void *)wv_ctl_xong};
static WvHandler gWvCtlH = {&kWvCtlVt, 1};

static HRESULT STDMETHODCALLTYPE wv_env_xong(void *s, HRESULT kq, void *env) {
    (void)s;
    if (FAILED(kq) || !env) {
        char b[80];
        snprintf(b, sizeof b, "[web] tao moi truong WebView2 loi 0x%08lx", (unsigned long)kq);
        plat_log(b);
        gWvTrangThai = -1;
        return S_OK;
    }
    WvEnv *e = (WvEnv *)env;
    if (FAILED(e->v->CreateCoreWebView2Controller(e, gWnd, &gWvCtlH))) gWvTrangThai = -1;
    return S_OK;
}
static const struct { WvUnkVtbl u; void *inv; } kWvEnvVt = {{wvh_qi, wvh_add, wvh_rel}, (void *)wv_env_xong};
static WvHandler gWvEnvH = {&kWvEnvVt, 1};

static void wv_tao(void) {
    gWvTrangThai = 1;
    wchar_t d[MAX_PATH + 64], ud[MAX_PATH + 64];
    wv_duong(d, MAX_PATH + 64, L"web3d");
    CreateDirectoryW(d, 0);
    wv_duong(ud, MAX_PATH + 64, L"wv2");
    CreateDirectoryW(ud, 0);
    /* WebGL ca tren card do hoa cu, am thanh khong can cham truoc */
    SetEnvironmentVariableW(L"WEBVIEW2_ADDITIONAL_BROWSER_ARGUMENTS",
                            L"--ignore-gpu-blocklist --autoplay-policy=no-user-gesture-required");
    pfCreateEnv tao = gWvDll ? (pfCreateEnv)(void *)GetProcAddress(gWvDll, "CreateCoreWebView2EnvironmentWithOptions") : 0;
    HRESULT kq = tao ? tao(0, ud, 0, &gWvEnvH) : E_FAIL;
    if (FAILED(kq)) {
        char b[80];
        snprintf(b, sizeof b, "[web] CreateCoreWebView2EnvironmentWithOptions loi 0x%08lx", (unsigned long)kq);
        plat_log(b);
        gWvTrangThai = -1;
    }
}

/* chay tren luong giao dien (WM_APP_WEB) */
static void wv_buoc(void) {
    int muon = gWvMuon != 0;
    if (muon && gWvTrangThai == 0) wv_tao();
    if (gWvTrangThai != 2) {
        if (!muon) wv_xoa_hang();
        return;
    }
    if (muon && !gWvDangHien) {
        wchar_t d[MAX_PATH + 64], f1[MAX_PATH + 96], f2[MAX_PATH + 96];
        wv_duong(d, MAX_PATH + 64, L"web3d");
        CreateDirectoryW(d, 0);
        _snwprintf(f1, MAX_PATH + 95, L"%ls\\index.html", d);
        f1[MAX_PATH + 95] = 0;
        _snwprintf(f2, MAX_PATH + 95, L"%ls\\the_gioi.js", d);
        f2[MAX_PATH + 95] = 0;
        wv_giai_nen(202, f1);
        wv_giai_nen(203, f2);
        /* file:///C:/.../web3d/index.html */
        wchar_t url[MAX_PATH + 128];
        _snwprintf(url, MAX_PATH + 127, L"file:///%ls", f1);
        url[MAX_PATH + 127] = 0;
        for (wchar_t *p = url; *p; p++)
            if (*p == L'\\') *p = L'/';
        wv_dat_khung();
        gWvCtl->v->put_IsVisible(gWvCtl, TRUE);
        gWvView->v->Navigate(gWvView, url);
        gWvCtl->v->MoveFocus(gWvCtl, 0);
        gWvDangHien = 1;
        plat_log("[web] mo The gioi 3D (WebView2)");
    } else if (!muon && gWvDangHien) {
        gWvCtl->v->put_IsVisible(gWvCtl, FALSE);
        gWvView->v->Navigate(gWvView, L"about:blank");   /* giai phong GPU */
        gWvDangHien = 0;
        wv_xoa_hang();
        SetFocus(gWnd);
        InvalidateRect(gWnd, 0, FALSE);
        plat_log("[web] dong The gioi 3D");
    }
    if (gWvDangHien) {
        for (;;) {
            EnterCriticalSection(&gWvCs);
            wv_tin *t = gWvDau;
            if (t) {
                gWvDau = t->sau;
                if (!gWvDau) gWvCuoi = 0;
            }
            LeaveCriticalSection(&gWvCs);
            if (!t) break;
            gWvView->v->ExecuteScript(gWvView, t->s, 0);
            free(t);
        }
    }
}

static void wv_doi_co(void) {
    if (gWvCtl) {
        wv_dat_khung();
        gWvCtl->v->NotifyParentWindowPositionChanged(gWvCtl);
    }
}
