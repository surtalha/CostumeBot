#pragma once
#include "Settings.h"
#include <vector>
#include <mutex>
#include <cstdio>

// ==============================================================
//  Memory.h – CostumeEnchantBot
//  Tüm fonksiyonlar Turkmmo projesindeki Memory.h'dan alınmıştır.
//  Kaynak: C:\Users\TALHA\OneDrive\Masaüstü\Dosyalar\Turkmmo\Memory.h
// ==============================================================

namespace Memory {

    // ==========================================================
    // ENVANTER OKUMA
    // Kaynak implementasyon: Turkmmo\Memory.h Line 670
    //
    // CPythonPlayer singleton → +0x7C = inventory array başlangıcı
    // Her item: 0x78 (120) byte
    //   +0x04 = DWORD vnum
    //   +0x0C = BYTE count
    //   +0x31 = TPlayerItemAttribute[7] (5 byte * 7 = 35 byte)
    // ==========================================================
    inline bool ReadInventory(std::vector<InventoryItem>& outItems) {
        outItems.clear();

        uintptr_t clientBase = (uintptr_t)GetModuleHandleA("metin2client.exe");
        if (!clientBase)
            return false;

        // CPythonPlayer singleton pointer
        DWORD playerInstance = 0;
        if (!ReadPtr<DWORD>(clientBase, Addresses::C_PythonPlayerBase, playerInstance)
            || !playerInstance)
            return false;

        const DWORD INVENTORY_BASE_OFF = 0x80;  // m_akInventory[0]
        const DWORD ITEM_SIZE          = 0x85;  // sizeof(TItemData) = 133 byte
        const DWORD VNUM_OFF           = 0x04;  // TItemData.vnum
        const DWORD COUNT_OFF          = 0x0C;  // TItemData.count
        const DWORD ATTRIBUTE_OFF      = 0x31;  // TItemData.aAttr[0]
        const int   TOTAL_SLOTS        = 180;   // 4 sayfa x 45 slot

        for (int slot = 0; slot < TOTAL_SLOTS; ++slot) {
            DWORD itemAddr = playerInstance + INVENTORY_BASE_OFF
                             + (DWORD)(slot * ITEM_SIZE);

            if (IsBadReadPtr((void*)(uintptr_t)itemAddr, ITEM_SIZE))
                continue;

            DWORD vnum = *(DWORD*)(uintptr_t)(itemAddr + VNUM_OFF);
            if (vnum == 0)
                continue;

            BYTE count = *(BYTE*)(uintptr_t)(itemAddr + COUNT_OFF);

            InventoryItem item{};
            item.slot  = slot;
            item.vnum  = vnum;
            item.count = count;
            snprintf(item.name, sizeof(item.name), "VNUM:%lu", (unsigned long)vnum);

            // 7 efsun satırını oku
            for (int a = 0; a < 7; ++a) {
                DWORD attrAddr = itemAddr + ATTRIBUTE_OFF
                                 + (DWORD)(a * sizeof(TPlayerItemAttribute));
                if (!IsBadReadPtr((void*)(uintptr_t)attrAddr,
                                  sizeof(TPlayerItemAttribute))) {
                    item.attributes[a] =
                        *(TPlayerItemAttribute*)(uintptr_t)attrAddr;
                } else {
                    item.attributes[a] = {0, 0, 0};
                }
            }

            outItems.push_back(item);
        }

        return !outItems.empty();
    }

    // ==========================================================
    // ENVANTERDEKİ VNUM ADEDINI SAY (Dönüştürücü / Efsun stok okuma)
    // ==========================================================
    inline int CountItemInInventory(DWORD targetVnum) {
        std::vector<InventoryItem> items;
        int total = 0;
        if (ReadInventory(items)) {
            for (const auto& item : items) {
                if (item.vnum == targetVnum)
                    total += (item.count > 0 ? item.count : 1);
            }
        }
        return total;
    }

    // ==========================================================
    // BELİRLİ BİR VNUM'UN İLK SLOT'UNU BUL
    // ==========================================================
    inline int FindFirstSlotByVnum(DWORD targetVnum) {
        std::vector<InventoryItem> items;
        if (ReadInventory(items)) {
            for (const auto& item : items) {
                if (item.vnum == targetVnum)
                    return item.slot;
            }
        }
        return -1; // Bulunamadı
    }

    // ==========================================================
    // BELİRLİ SLOT'TAKİ EŞYAYI OKU
    // ==========================================================
    inline bool ReadItemAtSlot(int slot, InventoryItem& outItem) {
        std::vector<InventoryItem> items;
        if (ReadInventory(items)) {
            for (const auto& item : items) {
                if (item.slot == slot) {
                    outItem = item;
                    return true;
                }
            }
        }
        return false;
    }

    // ==========================================================
    // NetworkStream Instance Helper
    // ==========================================================
    inline void* GetNetworkStream() {
        uintptr_t clientBase = (uintptr_t)GetModuleHandleA("metin2client.exe");
        if (!clientBase) return nullptr;

        uintptr_t netInstance = 0;
        if (!ReadPtr<uintptr_t>(clientBase, Addresses::C_NetworkStreamBase, netInstance)
            || !netInstance)
            return nullptr;

        return (void*)netInstance;
    }

    // ==========================================================
    // CPythonPlayer Instance Helper
    // ==========================================================
    inline void* GetPlayerInstance() {
        uintptr_t clientBase = (uintptr_t)GetModuleHandleA("metin2client.exe");
        if (!clientBase) return nullptr;

        DWORD playerInstance = 0;
        if (!ReadPtr<DWORD>(clientBase, Addresses::C_PythonPlayerBase, playerInstance)
            || !playerInstance)
            return nullptr;

        return (void*)(uintptr_t)playerInstance;
    }

    // ==========================================================
    // SEH YARDIMCISI: C2712 – __try ve C++ destructor aynı scope'da olamaz.
    // Bu yedenüyle tüm __try bloğları ayrı extern "C" veya __cdecl
    // fonksiyonlara alındı. lock_guard bu fonksiyonlardan önce yapılır.
    // ==========================================================
    namespace SEH_Helpers {

        // SendItemUsePacket SEH sarıcısı
        inline bool CallItemUse(void* net, uintptr_t funcAddr, TItemPos pos) {
            typedef bool(__thiscall* tFn)(void*, TItemPos);
            tFn pFunc = (tFn)funcAddr;
            bool result = false;
            __try  { result = pFunc(net, pos); }
            __except (EXCEPTION_EXECUTE_HANDLER) { result = false; }
            return result;
        }

        // Value ile çağırma (struct by value)
        inline bool CallItemUseToItemVal(void* thisPtr, uintptr_t funcAddr,
                                         TItemPos src, TItemPos dst) {
            typedef bool(__thiscall* tFn)(void*, TItemPos, TItemPos);
            tFn pFunc = (tFn)funcAddr;
            bool result = false;
            __try  { result = pFunc(thisPtr, src, dst); }
            __except (EXCEPTION_EXECUTE_HANDLER) { result = false; }
            return result;
        }

        // Pointer/Reference ile çağırma (struct by const ref/pointer)
        inline bool CallItemUseToItemRef(void* thisPtr, uintptr_t funcAddr,
                                         const TItemPos* src, const TItemPos* dst) {
            typedef bool(__thiscall* tFn)(void*, const TItemPos*, const TItemPos*);
            tFn pFunc = (tFn)funcAddr;
            bool result = false;
            __try  { result = pFunc(thisPtr, src, dst); }
            __except (EXCEPTION_EXECUTE_HANDLER) { result = false; }
            return result;
        }

    } // namespace SEH_Helpers

    // ==========================================================
    // SendItemUsePacket – Eşya Aktive Et
    // ==========================================================
    inline bool SendUseItemPacket(TItemPos itemPos) {
        uintptr_t clientBase = (uintptr_t)GetModuleHandleA("metin2client.exe");
        if (!clientBase) return false;

        void* netInst = GetNetworkStream();
        if (!netInst) return false;

        uintptr_t callAddr = clientBase + Addresses::C_SendItemUseCall;
        return SEH_Helpers::CallItemUse(netInst, callAddr, itemPos);
    }

    // ==========================================================
    // SendItemUseToItemPacket – Eşyâ Eşyaya Sürükle / Uygula
    // ==========================================================
    inline bool SendItemUseToItemPacket(TItemPos srcPos, TItemPos dstPos) {
        uintptr_t clientBase = (uintptr_t)GetModuleHandleA("metin2client.exe");
        if (!clientBase) {
            snprintf(g_DebugLog, sizeof(g_DebugLog), "[Hata] metin2client.exe adresi bulunamadi!");
            return false;
        }

        void* netInst = GetNetworkStream();
        if (!netInst) {
            snprintf(g_DebugLog, sizeof(g_DebugLog), "[Hata] NetworkStream Pointer NULL!");
            return false;
        }

        uintptr_t callAddr = clientBase + Addresses::C_SendItemUseToItemCall;
        if (IsBadReadPtr((void*)callAddr, 4)) {
            snprintf(g_DebugLog, sizeof(g_DebugLog), "[Hata] CallAddr Gecersiz! Addr: 0x%X", (unsigned int)callAddr);
            return false;
        }

        TItemPos src = srcPos;
        TItemPos dst = dstPos;
        src.byType = 1; // Envanter penceresi enum ID = 1 (INVENTORY)
        dst.byType = 1;

        return SEH_Helpers::CallItemUseToItemVal(netInst, callAddr, src, dst);
    }

    // ==========================================================
    // SEÇILI NPC / HEDEF OKUMA
    // Kaynak: Turkmmo\Settings.h → C_Target_Offset = 0x34A88
    // ==========================================================
    inline bool ReadSelectedNPC(TargetNPCInfo& outNPC) {
        uintptr_t clientBase = (uintptr_t)GetModuleHandleA("metin2client.exe");
        if (!clientBase) return false;

        DWORD playerInstance = 0;
        if (!ReadPtr<DWORD>(clientBase, Addresses::C_PythonPlayerBase, playerInstance)
            || !playerInstance)
            return false;

        DWORD targetVID = 0;
        if (!ReadPtr<DWORD>(playerInstance, Addresses::C_GetTargetVIDOff, targetVID)
            || !targetVID)
            return false;

        outNPC.vid        = targetVID;
        outNPC.isSelected = true;
        // Hedef VNUM ve adı entity listesinden okunabilir (şimdilik VID yeterli)
        snprintf(outNPC.name, sizeof(outNPC.name), "VID:%lu", (unsigned long)targetVID);

        return true;
    }

} // namespace Memory
