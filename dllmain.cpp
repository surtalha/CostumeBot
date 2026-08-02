#include <windows.h>
#include <d3d9.h>
#include "CostumeBot.h"
#include "imgui.h"
#include "imgui_impl_win32.h"
#include "imgui_impl_dx9.h"

#pragma comment(lib, "d3d9.lib")

#ifdef BUILD_DLL

// ==============================================================================
//  DLL GİRİŞ NOKTASI — HARİCİ STANDALONE PENCERE (SADE VE ÇÖKMESİZ)
//  - Grafik kancaları (Hook) ve şeffaflık (Overlay) işlemleri İÇERMEZ.
//  - Sadece bağımsız, normal bir Win32 penceresi oluşturur (430x490 başlangıç boyutu).
//  - Dynamic resize desteğiyle, sekmeler arası geçişte boyutunu otomatik ayarlar.
//  - Oyuna "Owner" olarak bağlandığı için arka plana kaçmaz, oyunla minimize olur.
// ==============================================================================

bool g_needResize = false;
int  g_desiredH   = 370;
bool g_DllRunning = true;

static LPDIRECT3D9           g_pD3D       = NULL;
static LPDIRECT3DDEVICE9     g_pd3dDevice = NULL;
static D3DPRESENT_PARAMETERS g_d3dpp      = {};
static HWND                  g_hDllWnd    = NULL;
static HWND                  g_GameHWND   = NULL;

bool CreateDeviceD3D(HWND hWnd);
void CleanupDeviceD3D();
void ResetDevice();
LRESULT WINAPI DllWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

// ── Dinamik Oyun Penceresi Tespit Edici ────────────────────────────────────────
struct EnumWindowsData {
    DWORD processId;
    HWND hwnd;
};

BOOL CALLBACK EnumWindowsCallback(HWND hwnd, LPARAM lParam) {
    EnumWindowsData& data = *(EnumWindowsData*)lParam;
    DWORD processId = 0;
    GetWindowThreadProcessId(hwnd, &processId);
    // IsWindowVisible kontrolü kaldırıldı (oyun minimize iken de tespit edebilmek için)
    if (processId == data.processId && GetWindow(hwnd, GW_OWNER) == NULL) {
        data.hwnd = hwnd;
        return FALSE; 
    }
    return TRUE;
}

HWND GetProcessWindow() {
    EnumWindowsData data = { GetCurrentProcessId(), NULL };
    EnumWindows(EnumWindowsCallback, (LPARAM)&data);
    return data.hwnd;
}

static const ImWchar s_TurkishRanges[] =
{
    0x0020, 0x00FF,
    0x011E, 0x011F,
    0x0130, 0x0131,
    0x015E, 0x015F,
    0x2010, 0x2015,
    0x2018, 0x201E,
    0x2020, 0x2022,
    0x2026, 0x2026,
    0x2030, 0x2030,
    0x25A0, 0x25FF,
    0x2600, 0x26FF,
    0x2700, 0x27BF,
    0,
};

bool CreateDeviceD3D(HWND hWnd) {
    if ((g_pD3D = Direct3DCreate9(D3D_SDK_VERSION)) == NULL)
        return false;

    ZeroMemory(&g_d3dpp, sizeof(g_d3dpp));
    g_d3dpp.Windowed = TRUE;
    g_d3dpp.SwapEffect = D3DSWAPEFFECT_DISCARD;
    g_d3dpp.BackBufferFormat = D3DFMT_UNKNOWN;
    g_d3dpp.EnableAutoDepthStencil = TRUE;
    g_d3dpp.AutoDepthStencilFormat = D3DFMT_D16;
    g_d3dpp.PresentationInterval = D3DPRESENT_INTERVAL_ONE;

    if (g_pD3D->CreateDevice(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, hWnd,
        D3DCREATE_SOFTWARE_VERTEXPROCESSING, &g_d3dpp, &g_pd3dDevice) < 0)
        return false;

    return true;
}

void CleanupDeviceD3D() {
    if (g_pd3dDevice) { g_pd3dDevice->Release(); g_pd3dDevice = NULL; }
    if (g_pD3D) { g_pD3D->Release(); g_pD3D = NULL; }
}

void ResetDevice() {
    ImGui_ImplDX9_InvalidateDeviceObjects();
    HRESULT hr = g_pd3dDevice->Reset(&g_d3dpp);
    if (hr == D3D_OK) {
        ImGui_ImplDX9_CreateDeviceObjects();
    }
}

LRESULT WINAPI DllWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (ImGui_ImplWin32_WndProcHandler(hWnd, msg, wParam, lParam))
        return true;

    switch (msg) {
    case WM_NCHITTEST:
    {
        POINT pt = { (LONG)(short)LOWORD(lParam), (LONG)(short)HIWORD(lParam) };
        ScreenToClient(hWnd, &pt);
        RECT rc;
        GetClientRect(hWnd, &rc);
        // Sadece sürükleme desteği (Genişlik sabit 430 kalır)
        // Başlık çubuğu alanı (sürükle) – X kapatma ve Dil butonu hariç
        if (pt.y >= 0 && pt.y <= 32 && pt.x < rc.right - 90)
            return HTCAPTION;
        break;
    }
    case WM_NCCALCSIZE:
        // Pencerenin çerçevelerini ve başlık çubuğunu tamamen kaldırır
        if (wParam == TRUE)
            return 0;
        break;
    case WM_SIZE:
        if (g_pd3dDevice != NULL && wParam != SIZE_MINIMIZED) {
            g_d3dpp.BackBufferWidth = LOWORD(lParam);
            g_d3dpp.BackBufferHeight = HIWORD(lParam);
            ResetDevice();
        }
        return 0;
    case WM_SYSCOMMAND:
        if ((wParam & 0xFFF0) == SC_KEYMENU) return 0;
        break;
    case WM_DESTROY:
        g_DllRunning = false;
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcA(hWnd, msg, wParam, lParam);
}

// ── DLL Arka Plan Ana İş Parçacığı ────────────────────────────────────────────
DWORD WINAPI CostumeBotDllThread(LPVOID lpParam) {
    HMODULE hModule = (HMODULE)lpParam;

    // 1. Oyunun ana penceresini tespit et
    g_GameHWND = GetProcessWindow();
    if (!g_GameHWND) {
        g_GameHWND = GetActiveWindow();
    }

    // 2. Pencere Sınıfını Kaydet
    WNDCLASSEXA wc = {};
    wc.cbSize = sizeof(WNDCLASSEXA);
    wc.style = CS_CLASSDC;
    wc.lpfnWndProc = DllWndProc;
    wc.hInstance = hModule;
    wc.lpszClassName = "CostumeBotStandaloneClass";
    RegisterClassExA(&wc);

    const int WIN_W = 430;
    const int WIN_H = 490;
    
    // Açılış pozisyonu (Oyunun sol üst alanına yakın)
    int posX = 100;
    int posY = 100;
    bool startsMinimized = false;
    
    if (g_GameHWND) {
        if (IsIconic(g_GameHWND)) {
            startsMinimized = true;
        } else {
            RECT rect;
            if (GetWindowRect(g_GameHWND, &rect)) {
                posX = rect.left + 50;
                posY = rect.top + 50;
            }
        }
    }

    // 3. Pencereyi TAMAMEN BAĞIMSIZ çerçevesiz pop-up pencere olarak oluştur (Deadlock önlemek için NULL)
    // Eğer oyun simge durumundaysa başlangıçta görünmez (WS_POPUP) yapıyoruz.
    DWORD winStyle = WS_POPUP;
    if (!startsMinimized) {
        winStyle |= WS_VISIBLE;
    }

    g_hDllWnd = CreateWindowExA(
        0, 
        "CostumeBotStandaloneClass", "Costume Enchant Bot",
        winStyle,
        posX, posY, WIN_W, WIN_H,
        NULL, // Oyuna bağlamıyoruz! (Deadlock/Kilitlenme kesinlikle önlendi!)
        NULL, wc.hInstance, NULL);

    if (!g_hDllWnd) {
        UnregisterClassA("CostumeBotStandaloneClass", wc.hInstance);
        FreeLibraryAndExitThread(hModule, 0);
        return 0;
    }

    // D3D9 Başlat
    if (!CreateDeviceD3D(g_hDllWnd)) {
        CleanupDeviceD3D();
        DestroyWindow(g_hDllWnd);
        UnregisterClassA("CostumeBotStandaloneClass", wc.hInstance);
        FreeLibraryAndExitThread(hModule, 0);
        return 0;
    }

    // ImGui Başlat ve Türkçe Calibri Fontu Yükle
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = NULL;

    ImFontConfig fontCfg;
    fontCfg.OversampleH = 3;
    fontCfg.OversampleV = 2;
    fontCfg.PixelSnapH  = false;
    fontCfg.GlyphExtraSpacing.x = 0.3f;

    ImFont* fontLoaded = io.Fonts->AddFontFromFileTTF("C:\\Windows\\Fonts\\calibrib.ttf", 11.0f, &fontCfg, s_TurkishRanges);
    if (!fontLoaded)
        fontLoaded = io.Fonts->AddFontFromFileTTF("C:\\Windows\\Fonts\\segoeuib.ttf", 10.0f, &fontCfg, s_TurkishRanges);
    if (!fontLoaded)
        io.Fonts->AddFontDefault();

    // Premium Derin Lacivert Stil Ayarları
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

    ImGui_ImplWin32_Init(g_hDllWnd);
    ImGui_ImplDX9_Init(g_pd3dDevice);

    // Pencereyi Göster (Eğer oyun minimize başlamadıysa göster, yoksa gizli tut)
    if (!startsMinimized) {
        ShowWindow(g_hDllWnd, SW_SHOWDEFAULT);
        UpdateWindow(g_hDllWnd);
    } else {
        ShowWindow(g_hDllWnd, SW_HIDE);
    }

    MSG msg;
    ZeroMemory(&msg, sizeof(msg));
    
    // Geçmiş klavye durumu
    bool lastInsertState = false;

    while (msg.message != WM_QUIT && g_DllRunning) {
        if (PeekMessage(&msg, NULL, 0U, 0U, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
            continue;
        }

        // Oyun penceresinin durumunu takip et ve simge durumuna alındığında gizle
        if (g_GameHWND) {
            if (!IsWindow(g_GameHWND)) {
                g_DllRunning = false;
                break;
            }

            // Oyunun simge durumunu (minimize) takip et
            if (IsIconic(g_GameHWND)) {
                if (IsWindowVisible(g_hDllWnd)) {
                    ShowWindow(g_hDllWnd, SW_HIDE);
                }
            } else {
                if (CostumeBot::g_BotState.windowOpen && !IsWindowVisible(g_hDllWnd)) {
                    ShowWindow(g_hDllWnd, SW_SHOWNOACTIVATE);
                }
            }

            // Oyun penceresinin sadece konumunu takip et (Sadece konum veya yükseklik değiştiğinde)
            static int lastGameX = -99999;
            static int lastGameY = -99999;
            static int lastDesiredH = -99999;
            RECT gRect;
            if (GetWindowRect(g_GameHWND, &gRect)) {
                int targetX = gRect.left + 15;
                int targetY = gRect.top + 35;
                if (targetX != lastGameX || targetY != lastGameY || g_desiredH != lastDesiredH) {
                    SetWindowPos(g_hDllWnd, HWND_TOP, targetX, targetY, WIN_W, g_desiredH, SWP_NOACTIVATE);
                    lastGameX = targetX;
                    lastGameY = targetY;
                    lastDesiredH = g_desiredH;
                }
            }
        }

        // INSERT Tuşunu dinle (Göster/Gizle)
        bool currentInsertState = (GetAsyncKeyState(VK_INSERT) & 0x8000) != 0;
        if (currentInsertState && !lastInsertState) {
            CostumeBot::g_BotState.windowOpen = !CostumeBot::g_BotState.windowOpen;
            ShowWindow(g_hDllWnd, CostumeBot::g_BotState.windowOpen ? SW_SHOW : SW_HIDE);
        }
        lastInsertState = currentInsertState;

        // Dinamik Pencere Boyutlandırma (Sekmeler arası geçişte boyutu ayarlar, konumu korur)
        if (g_needResize) {
            RECT wr;
            GetWindowRect(g_hDllWnd, &wr);
            RECT rect = { wr.left, wr.top, wr.left + 430, wr.top + g_desiredH };
            AdjustWindowRectEx(&rect, WS_POPUP, FALSE, 0);
            SetWindowPos(g_hDllWnd, NULL, wr.left, wr.top, rect.right - rect.left, rect.bottom - rect.top, SWP_NOZORDER | SWP_NOACTIVATE);
            g_needResize = false;
        }

        // Arka plan bot mantığını çalıştır
        CostumeBot::UpdateLogic();

        // Çizim Aşaması
        ImGui_ImplDX9_NewFrame();
        ImGui_ImplWin32_NewFrame();
        ImGui::NewFrame();

        // ImGui Çizimi (Bize gönderdiğin kod CostumeBot.cpp içindeki kurallara göre çizim yapar)
        CostumeBot::RenderUI(&CostumeBot::g_BotState.windowOpen);
        if (!CostumeBot::g_BotState.windowOpen) {
            g_DllRunning = false; // Arayüz kapatıldıysa döngüyü kır
        }

        ImGui::EndFrame();

        g_pd3dDevice->Clear(0, NULL, D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER, D3DCOLOR_RGBA(7, 8, 12, 255), 1.0f, 0);
        if (g_pd3dDevice->BeginScene() >= 0) {
            ImGui::Render();
            ImGui_ImplDX9_RenderDrawData(ImGui::GetDrawData());
            g_pd3dDevice->EndScene();
        }
        
        HRESULT hr = g_pd3dDevice->Present(NULL, NULL, NULL, NULL);
        if (hr == D3DERR_DEVICELOST && g_pd3dDevice->TestCooperativeLevel() == D3DERR_DEVICENOTRESET) {
            ResetDevice();
        }

        Sleep(10);
    }

    ImGui_ImplDX9_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();

    CleanupDeviceD3D();
    DestroyWindow(g_hDllWnd);
    UnregisterClassA("CostumeBotStandaloneClass", wc.hInstance);

    FreeLibraryAndExitThread(hModule, 0);
    return 0;
}

BOOL APIENTRY DllMain(HMODULE hModule, DWORD ul_reason_for_call, LPVOID lpReserved) {
    switch (ul_reason_for_call) {
    case DLL_PROCESS_ATTACH:
        DisableThreadLibraryCalls(hModule);
        CreateThread(NULL, 0, CostumeBotDllThread, hModule, 0, NULL);
        break;
    case DLL_THREAD_ATTACH:
    case DLL_THREAD_DETACH:
    case DLL_PROCESS_DETACH:
        break;
    }
    return TRUE;
}

#endif
