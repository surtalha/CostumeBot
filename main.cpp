#ifndef BUILD_DLL

#if defined(_MSC_VER) && (_MSC_VER >= 1600)
#pragma execution_character_set("utf-8")
#endif

#include "CostumeBot.h"
#include "imgui.h"
#include "imgui_impl_win32.h"
#include "imgui_impl_dx9.h"
#include <d3d9.h>
#include <tchar.h>

// ============================================================
// Direct3D 9 Global State
// ============================================================
static LPDIRECT3D9           g_pD3D       = NULL;
static LPDIRECT3DDEVICE9     g_pd3dDevice = NULL;
static D3DPRESENT_PARAMETERS g_d3dpp      = {};

bool   CreateDeviceD3D(HWND hWnd);
void   CleanupDeviceD3D();
void   ResetDevice();
LRESULT WINAPI WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

// ============================================================
// Türkçe Glyph Range Tanımı (TR: Ş ş Ğ ğ İ ı Ç ç Ö ö Ü ü)
// ============================================================
// Pencere auto-resize (frame araları)
bool g_needResize = false;
int  g_desiredH   = 370;
// ============================================================
static ImWchar GetTurkishGlyphRanges()
{
    return 0; // Sadece header tanımı; aşağıda tablo kullanılır
}

static const ImWchar s_TurkishRanges[] =
{
    0x0020, 0x00FF, // Basic Latin + Latin-1 Supplement (C c O o U u)
    0x011E, 0x011F, // G g (Turkce)
    0x0130, 0x0131, // I i (Turkce)
    0x015E, 0x015F, // S s (Turkce)
    // Noktalama ve semboller
    0x2010, 0x2015, // - tire cesitleri (en dash, em dash --)
    0x2018, 0x201E, // tırnak isaretleri
    0x2020, 0x2022, // dagger, bullet (•)
    0x2026, 0x2026, // ... (ellipsis)
    0x2030, 0x2030, // permille
    // Geometrik sekiller ve kutucuklar
    0x25A0, 0x25FF, // Geometric Shapes (kare, ucgen, daire vs)
    0x2600, 0x26FF, // Misc Symbols (yildiz, ok vs)
    0x2700, 0x27BF, // Dingbats
    0,
};

// ============================================================
// WinMain - 32-bit EXE Entry Point
// ============================================================
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow)
{
    // ── Frameless & boyutlandırılabilir pencere (430x490) ──────────────
    WNDCLASSEXW wc = {};
    wc.cbSize        = sizeof(WNDCLASSEXW);
    wc.style         = CS_CLASSDC;
    wc.lpfnWndProc   = WndProc;
    wc.hInstance     = GetModuleHandle(NULL);
    wc.lpszClassName = L"CostumeBotCls";
    ::RegisterClassExW(&wc);

    const int WIN_W = 430;
    const int WIN_H = 490;

    // Ekran ortasına yerleştir
    int screenW = GetSystemMetrics(SM_CXSCREEN);
    int screenH = GetSystemMetrics(SM_CYSCREEN);
    int posX    = (screenW - WIN_W) / 2;
    int posY    = (screenH - WIN_H) / 2;

    HWND hwnd = ::CreateWindowExW(
        WS_EX_TOOLWINDOW | WS_EX_APPWINDOW,
        wc.lpszClassName,
        L"CostumeEnchantBot",
        WS_POPUP | WS_VISIBLE | WS_THICKFRAME | WS_SYSMENU,
        posX, posY, WIN_W, WIN_H,
        NULL, NULL, wc.hInstance, NULL);

    // WM_NCCALCSIZE ile native title bar kaldirilir (beyaz cubuk yok)
    // SetWindowPos ile non-client area yeniden hesaplanir
    ::SetWindowPos(hwnd, NULL, 0, 0, 0, 0,
        SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED);

    if (!CreateDeviceD3D(hwnd))
    {
        CleanupDeviceD3D();
        ::UnregisterClassW(wc.lpszClassName, wc.hInstance);
        return 1;
    }

    ::ShowWindow(hwnd, SW_SHOWDEFAULT);
    ::UpdateWindow(hwnd);

    // ── ImGui ──────────────────────────────────────────────────────────
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    io.IniFilename  = NULL; // ini dosyası oluşturma

    // FONT: Calibri Bold (modern, profesyonel) - TR glyph range ile
    // Fallback: Segoe UI Bold -> Segoe UI -> ImGui default
    ImFontConfig fontCfg;
    fontCfg.OversampleH = 3;
    fontCfg.OversampleV = 2;
    fontCfg.PixelSnapH  = false;
    fontCfg.GlyphExtraSpacing.x = 0.3f;

    ImFont* fontLoaded =
        io.Fonts->AddFontFromFileTTF("C:\\Windows\\Fonts\\calibrib.ttf",  11.0f, &fontCfg, s_TurkishRanges);
    if (!fontLoaded)
        fontLoaded = io.Fonts->AddFontFromFileTTF("C:\\Windows\\Fonts\\segoeuib.ttf", 10.0f, &fontCfg, s_TurkishRanges);
    if (!fontLoaded)
        fontLoaded = io.Fonts->AddFontFromFileTTF("C:\\Windows\\Fonts\\segoeui.ttf",  10.0f, &fontCfg, s_TurkishRanges);
    if (!fontLoaded)
        io.Fonts->AddFontDefault();

    // ── Global ImGui Stili ─────────────────────────────────────────────
    ImGuiStyle& style = ImGui::GetStyle();
    style.WindowRounding    = 0.0f;
    style.FrameRounding     = 4.0f;
    style.TabRounding       = 4.0f;
    style.GrabRounding      = 3.0f;
    style.ScrollbarRounding = 3.0f;
    style.FramePadding      = ImVec2(8, 5);
    style.ItemSpacing       = ImVec2(8, 6);
    style.WindowPadding     = ImVec2(10, 10);
    style.WindowBorderSize  = 0.0f;
    style.ChildBorderSize   = 1.0f;
    style.TabBorderSize     = 0.0f;
    style.ScrollbarSize     = 10.0f;

    // Renk paleti: derin lacivert + elektrik cyan + altın vurgu
    ImVec4* c = style.Colors;
    c[ImGuiCol_WindowBg]          = ImVec4(0.07f, 0.08f, 0.12f, 1.00f);
    c[ImGuiCol_ChildBg]           = ImVec4(0.10f, 0.11f, 0.16f, 1.00f);
    c[ImGuiCol_PopupBg]           = ImVec4(0.09f, 0.10f, 0.14f, 0.98f);
    c[ImGuiCol_Border]            = ImVec4(0.18f, 0.22f, 0.32f, 1.00f);
    c[ImGuiCol_FrameBg]           = ImVec4(0.12f, 0.14f, 0.20f, 1.00f);
    c[ImGuiCol_FrameBgHovered]    = ImVec4(0.17f, 0.20f, 0.28f, 1.00f);
    c[ImGuiCol_FrameBgActive]     = ImVec4(0.20f, 0.24f, 0.34f, 1.00f);
    c[ImGuiCol_TitleBg]           = ImVec4(0.05f, 0.06f, 0.09f, 1.00f);
    c[ImGuiCol_TitleBgActive]     = ImVec4(0.08f, 0.10f, 0.15f, 1.00f);
    c[ImGuiCol_MenuBarBg]         = ImVec4(0.07f, 0.08f, 0.12f, 1.00f);
    c[ImGuiCol_ScrollbarBg]       = ImVec4(0.07f, 0.08f, 0.12f, 1.00f);
    c[ImGuiCol_ScrollbarGrab]     = ImVec4(0.20f, 0.50f, 0.60f, 0.80f);
    c[ImGuiCol_CheckMark]         = ImVec4(0.25f, 0.85f, 0.65f, 1.00f);
    c[ImGuiCol_SliderGrab]        = ImVec4(0.20f, 0.60f, 0.80f, 1.00f);
    c[ImGuiCol_SliderGrabActive]  = ImVec4(0.25f, 0.72f, 0.95f, 1.00f);
    c[ImGuiCol_Button]            = ImVec4(0.12f, 0.40f, 0.55f, 1.00f);
    c[ImGuiCol_ButtonHovered]     = ImVec4(0.16f, 0.52f, 0.70f, 1.00f);
    c[ImGuiCol_ButtonActive]      = ImVec4(0.20f, 0.62f, 0.82f, 1.00f);
    c[ImGuiCol_Header]            = ImVec4(0.12f, 0.32f, 0.48f, 0.70f);
    c[ImGuiCol_HeaderHovered]     = ImVec4(0.16f, 0.42f, 0.60f, 0.90f);
    c[ImGuiCol_HeaderActive]      = ImVec4(0.20f, 0.50f, 0.70f, 1.00f);
    c[ImGuiCol_Separator]         = ImVec4(0.18f, 0.22f, 0.32f, 1.00f);
    c[ImGuiCol_Tab]               = ImVec4(0.10f, 0.14f, 0.20f, 1.00f);
    c[ImGuiCol_TabHovered]        = ImVec4(0.16f, 0.42f, 0.58f, 1.00f);
    c[ImGuiCol_TabActive]         = ImVec4(0.14f, 0.36f, 0.52f, 1.00f);
    c[ImGuiCol_TabUnfocused]      = ImVec4(0.08f, 0.11f, 0.16f, 1.00f);
    c[ImGuiCol_TabUnfocusedActive]= ImVec4(0.12f, 0.28f, 0.40f, 1.00f);
    c[ImGuiCol_Text]              = ImVec4(0.88f, 0.90f, 0.95f, 1.00f);
    c[ImGuiCol_TextDisabled]      = ImVec4(0.40f, 0.44f, 0.52f, 1.00f);
    c[ImGuiCol_PlotLines]         = ImVec4(0.20f, 0.72f, 0.85f, 1.00f);
    c[ImGuiCol_PlotHistogram]     = ImVec4(0.20f, 0.72f, 0.85f, 1.00f);

    ImGui_ImplWin32_Init(hwnd);
    ImGui_ImplDX9_Init(g_pd3dDevice);

    bool done          = false;
    bool showBotWindow = true;

    while (!done)
    {
        MSG msg;
        while (::PeekMessage(&msg, NULL, 0U, 0U, PM_REMOVE))
        {
            ::TranslateMessage(&msg);
            ::DispatchMessage(&msg);
            if (msg.message == WM_QUIT) done = true;
        }
        if (done) break;

        ImGui_ImplDX9_NewFrame();
        ImGui_ImplWin32_NewFrame();
        ImGui::NewFrame();

        // ImGui penceresini tam ekrana kilitle (pencere-içinde-pencere yok)
        ImGui::SetNextWindowPos(ImVec2(0, 0));
        ImGui::SetNextWindowSize(io.DisplaySize);

        CostumeBot::RenderUI(&showBotWindow);

        if (!showBotWindow) done = true;

        ImGui::EndFrame();

        g_pd3dDevice->SetRenderState(D3DRS_ZENABLE, FALSE);
        g_pd3dDevice->SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
        g_pd3dDevice->SetRenderState(D3DRS_SCISSORTESTENABLE, FALSE);
        g_pd3dDevice->Clear(0, NULL, D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER,
                            D3DCOLOR_RGBA(18, 20, 30, 255), 1.0f, 0);

        if (g_pd3dDevice->BeginScene() >= 0)
        {
            ImGui::Render();
            ImGui_ImplDX9_RenderDrawData(ImGui::GetDrawData());
            g_pd3dDevice->EndScene();
        }
        HRESULT hr = g_pd3dDevice->Present(NULL, NULL, NULL, NULL);
        if (hr == D3DERR_DEVICELOST &&
            g_pd3dDevice->TestCooperativeLevel() == D3DERR_DEVICENOTRESET)
            ResetDevice();

        // Auto-resize: Present sonrasi, bir sonraki frame oncesi
        if (g_needResize) {
            g_needResize = false;
            RECT wr;
            GetWindowRect(hwnd, &wr);
            int curW = wr.right - wr.left;
            SetWindowPos(hwnd, NULL, wr.left, wr.top,
                         curW, g_desiredH,
                         SWP_NOZORDER | SWP_NOACTIVATE);
        }
    }

    ImGui_ImplDX9_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();
    CleanupDeviceD3D();
    ::DestroyWindow(hwnd);
    ::UnregisterClassW(wc.lpszClassName, wc.hInstance);
    return 0;
}

// ============================================================
// D3D Yardımcı Fonksiyonlar
// ============================================================
bool CreateDeviceD3D(HWND hWnd)
{
    if ((g_pD3D = Direct3DCreate9(D3D_SDK_VERSION)) == NULL)
        return false;

    ZeroMemory(&g_d3dpp, sizeof(g_d3dpp));
    g_d3dpp.Windowed               = TRUE;
    g_d3dpp.SwapEffect             = D3DSWAPEFFECT_DISCARD;
    g_d3dpp.BackBufferFormat       = D3DFMT_UNKNOWN;
    g_d3dpp.EnableAutoDepthStencil = TRUE;
    g_d3dpp.AutoDepthStencilFormat = D3DFMT_D16;
    g_d3dpp.PresentationInterval   = D3DPRESENT_INTERVAL_ONE;

    if (g_pD3D->CreateDevice(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, hWnd,
                              D3DCREATE_HARDWARE_VERTEXPROCESSING,
                              &g_d3dpp, &g_pd3dDevice) < 0)
        return false;
    return true;
}

void CleanupDeviceD3D()
{
    if (g_pd3dDevice) { g_pd3dDevice->Release(); g_pd3dDevice = NULL; }
    if (g_pD3D)       { g_pD3D->Release();       g_pD3D       = NULL; }
}

void ResetDevice()
{
    ImGui_ImplDX9_InvalidateDeviceObjects();
    if (g_pd3dDevice->Reset(&g_d3dpp) == D3DERR_INVALIDCALL)
        IM_ASSERT(0);
    ImGui_ImplDX9_CreateDeviceObjects();
}

// ============================================================
// WndProc – Frameless sürüklenebilir pencere + boyutlandırma
// ============================================================
extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(
    HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

LRESULT WINAPI WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    if (ImGui_ImplWin32_WndProcHandler(hWnd, msg, wParam, lParam))
        return true;

    switch (msg)
    {
    case WM_NCHITTEST:
    {
        POINT pt = { (LONG)(short)LOWORD(lParam), (LONG)(short)HIWORD(lParam) };
        ScreenToClient(hWnd, &pt);
        RECT rc;
        GetClientRect(hWnd, &rc);

        const int B = 5; // border boyutu

        // Köşeler
        if (pt.x < B && pt.y < B)                           return HTTOPLEFT;
        if (pt.x > rc.right - B && pt.y < B)                return HTTOPRIGHT;
        if (pt.x < B && pt.y > rc.bottom - B)               return HTBOTTOMLEFT;
        if (pt.x > rc.right - B && pt.y > rc.bottom - B)    return HTBOTTOMRIGHT;
        // Kenarlar
        if (pt.x < B)                return HTLEFT;
        if (pt.x > rc.right - B)     return HTRIGHT;
        if (pt.y < B)                return HTTOP;
        if (pt.y > rc.bottom - B)    return HTBOTTOM;
        // Başlık çubuğu alanı (sürükle) – X ve Dil butonu hariç
        if (pt.y >= 0 && pt.y <= 32 && pt.x < rc.right - 90)
            return HTCAPTION;
        break;
    }
    case WM_NCCALCSIZE:
        // Non-client area sifirla: title bar ve cerceve tamamen kalkar
        if (wParam == TRUE)
            return 0;
        break;
    case WM_SIZE:
        if (g_pd3dDevice != NULL && wParam != SIZE_MINIMIZED)
        {
            g_d3dpp.BackBufferWidth  = LOWORD(lParam);
            g_d3dpp.BackBufferHeight = HIWORD(lParam);
            ResetDevice();
        }
        return 0;
    case WM_SYSCOMMAND:
        if ((wParam & 0xFFF0) == SC_KEYMENU) return 0;
        break;
    case WM_DESTROY:
        ::PostQuitMessage(0);
        return 0;
    }
    return ::DefWindowProc(hWnd, msg, wParam, lParam);
}

#endif // BUILD_DLL
