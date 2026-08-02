#pragma once
#include <windows.h>
#include <vector>
#include <string>
#include <cstdint>
#include <cstdio>
#include <mutex>

// ==============================================================
//  GLOBAL HANDLES (Globals.cpp'de tanımlı)
// ==============================================================
extern HANDLE g_hProcess;
extern DWORD  GetModule;
extern bool   g_UninjectRequested;

// ==============================================================
//  BELLEK ADRESLERİ – TURKMMO PROJESİNDEN ALINMIŞTIR
//  Kaynak: C:\Users\TALHA\OneDrive\Masaüstü\Dosyalar\Turkmmo\Settings.h
// ==============================================================
namespace Addresses {

    // ── SINGLETON BASES ────────────────────────────────────────
    constexpr DWORD C_PythonPlayerBase       = 0x02EACF24; // CPythonPlayer*
    constexpr DWORD C_NetworkStreamBase      = 0x02EACCD4; // CPythonNetworkStream*
    constexpr DWORD ADDRESS_CHARACTER_MANAGER = 0x02EACEC0;
    constexpr DWORD C_PlayerInfoBase         = 0x02DBD904;
    constexpr DWORD C_EntityBase             = 0x02DC15C4;
    constexpr DWORD C_CurrentMapBase         = 0x02DFCC34;

    // ── FONKSİYON ADRESLERİ ────────────────────────────────────
    // bool CPythonNetworkStream::SendItemUsePacket(TItemPos)
    // Eşyayı aktive et (örn: dönüştürücüyü çift tıkla)
    constexpr DWORD C_SendItemUseCall        = 0x026428C0;

    // bool CPythonNetworkStream::SendItemUseToItemPacket(TItemPos src, TItemPos dst)
    // Eşyayı eşyaya sürükle → dönüştürücüyü kostüme uygula / efsun nesnesi kostüme
    constexpr DWORD C_SendItemUseToItemCall  = 0x02642AB0;

    // Diğer Paketler
    constexpr DWORD C_SendAttackCall         = 0x02631F90;
    constexpr DWORD C_SendStateCall          = 0x02632B90;
    constexpr DWORD C_SendOnClickCall        = 0x02636EB0;
    constexpr DWORD C_SendShopSellCall       = 0x02611B20;
    constexpr DWORD C_SendShopBuyCall        = 0x02611AB0;
    constexpr DWORD C_SendShopEndCall        = 0x02611B00;
    constexpr DWORD C_SendPickupCall         = 0x02642840;
    constexpr DWORD C_SendScriptAnswerCall   = 0x02639B70;

    // ── PLAYER / ENTITY OFSETLERİ ─────────────────────────────
    constexpr DWORD C_PlayerNamePtr          = 0x10;
    constexpr DWORD CHR_MAIN_PLAYER          = 0x0C;
    constexpr DWORD C_CoordPtr               = 0xC;
    constexpr DWORD C_CoordX                 = 0x2F4;
    constexpr DWORD C_CoordY                 = 0x2F8;
    constexpr DWORD C_CoordZ                 = 0x2FC;
    constexpr DWORD C_IsDead                 = 0x788;
    constexpr DWORD C_ChrVID                 = 0x8E0;
    constexpr DWORD C_EntVNum                = 0x740;
    constexpr DWORD C_EntName                = 0x18;
    constexpr DWORD C_RadarType              = 0x73C;
    constexpr DWORD C_RotationOff            = 0x314;
    constexpr DWORD C_Animation              = 0x5B0;

    constexpr DWORD C_Target_Offset          = 0x34A88;
    constexpr DWORD C_GetTargetVIDOff        = 0x34B44;
}

// ==============================================================
//  VERİ YAPILARI (metin2 istemci binary layout ile birebir uyumlu)
// ==============================================================
#pragma pack(push, 1)

// Her efsun satırı (5 byte – dump doğrulamalı)
struct TPlayerItemAttribute {
    short bType;   // Efsun tipi ID (0 = boş)
    short sValue;  // Efsun değeri
    BYTE  padding; // Stride tamamlama (toplam 5 byte)
};

// Eşya slot konumu paketi (3 byte - Metin2 istemci binary düzeni)
struct TItemPos {
    BYTE byType;   // 0 = Normal Envanter (INVENTORY)
    WORD wSlot;    // Slot numarası (0 tabanlı - Offset 1)

    TItemPos() : byType(0), wSlot(0) {}
    TItemPos(BYTE _type, WORD _slot) : byType(_type), wSlot(_slot) {}
};

#pragma pack(pop)

// Okunmuş envanter slotu
struct InventoryItem {
    int  slot;
    DWORD vnum;
    BYTE  count;
    char  name[64];
    TPlayerItemAttribute attributes[7];
};

// Seçili NPC / hedef
struct TargetNPCInfo {
    DWORD vid       = 0;
    DWORD vnum      = 0;
    char  name[64]  = "";
    bool  isSelected = false;
};

// ==============================================================
//  POINTER OKUMA / YAZMA YARDIMCILARI
// ==============================================================
template<typename T>
inline bool ReadPtr(DWORD base, DWORD offset, T& out) {
    DWORD_PTR addr = (DWORD_PTR)base + (DWORD_PTR)offset;
    if (IsBadReadPtr((void*)addr, sizeof(T)))
        return false;
    out = *(T*)addr;
    return true;
}

template<typename T>
inline bool ReadPtr(uintptr_t base, DWORD offset, T& out) {
    uintptr_t addr = base + (uintptr_t)offset;
    if (IsBadReadPtr((void*)addr, sizeof(T)))
        return false;
    out = *(T*)addr;
    return true;
}

template<typename T>
inline bool WritePtr(DWORD base, DWORD offset, const T& value) {
    DWORD_PTR addr = (DWORD_PTR)base + (DWORD_PTR)offset;
    if (IsBadWritePtr((void*)addr, sizeof(T)))
        return false;
    *(T*)addr = value;
    return true;
}

// Mutex (daha önce CostumeBot.cpp'de tanımlıydı, burada extern)
extern std::mutex g_NetworkMutex;
extern char g_DebugLog[256];
