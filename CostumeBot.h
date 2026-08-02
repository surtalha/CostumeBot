#pragma once

#include <vector>
#include <string>
#include <mutex>
#include <algorithm>
#include "Settings.h"
#include "Memory.h"

namespace CostumeBot {

    struct BonusDefinition {
        int id;
        std::string nameTR;
        std::string nameEN;
    };

    struct TargetRule {
        int bonusType;     // Bonus ID
        int minValue;      // Minimum required value
        std::string nameTR;
        std::string nameEN;
    };

    struct TargetGroup {
        int groupId;             // 1..10
        int requiredMatches;     // Eşleşme adedi (ör. >= 1)
        int selectedBonusComboIdx = 0;
        int inputVal = 1;
        std::vector<TargetRule> rules;
        bool isMatched = false;  // Mevcut kostüm efsunları ile eşleşiyor mu?
    };

    // Global Bot State
    struct BotState {
        bool windowOpen = true;
        int currentLanguage = 1; // 0: EN, 1: TR
        int currentTab = 0;      // 0: Kostüm, 1: Efsunlar, 2: Ayarlar
        
        // Slot & Item
        int targetSlot = 0;
        unsigned long targetVnum = 0;
        
        // VNUM Tanımları (Envanter Stok Okuması İçin)
        unsigned long transformVnum = 70063; // Kostüm Dönüştürücü VNUM
        unsigned long enchanterVnum = 70064; // Kostüm Efsun Nesnesi VNUM

        // Dynamic Stocks (Envanterden Dinamik Okunur)
        int transformStock = 0;
        int enchanterStock = 0;

        // Tab 1: Kostüm Options
        bool make3Enchants = true;
        bool isTransformAchieved = false;

        // Tab 2: Efsunlar Options
        bool bonusChangeActive = true;
        bool isTargetEnchantsAchieved = false;

        // Tab 3: Ayarlar (Auto Buy & Selected NPC)
        TargetNPCInfo targetNPC;
        bool autoBuyActive = false;

        // General Execution State
        bool isRunning = false;
        int activeMode = 0; // 0: Tab 0 (3 Efsun Yap), 1: Tab 1 (Efsun Değiştir)
        bool outOfStockTab0 = false; // Tab 0 (Kostüm) stok hatası
        bool outOfStockTab1 = false; // Tab 1 (Efsunlar) stok hatası
        int delayMs = 750; // Sunucu koruması: min 650ms, güvenli sabit değer 750ms
        unsigned long lastTick = 0;

        // Kullanim sayaclari
        int transformUsedCount  = 0; // Kac donusturucu kullanildi
        int enchanterUsedCount  = 0; // Kac efsunlayici kullanildi

        // Target Groups (Dynamic max 10, initially 2)
        std::vector<TargetGroup> targetGroups;

        // Item's Current Attributes Read from Slot
        std::vector<TPlayerItemAttribute> currentAttributes;

        BotState() {
            InitDefaultGroups();
        }

        void InitDefaultGroups() {
            targetGroups.clear();
            
            // 1. Grup (Ana) - Boş başlar
            TargetGroup g1;
            g1.groupId = 1;
            g1.requiredMatches = 1;
            targetGroups.push_back(g1);

            // 2. Grup (Alternatif) - Boş başlar
            TargetGroup g2;
            g2.groupId = 2;
            g2.requiredMatches = 1;
            targetGroups.push_back(g2);
        }
    };

    extern BotState g_BotState;

#ifdef BUILD_DLL
#define BOT_API __declspec(dllexport)
#else
#define BOT_API
#endif

    BOT_API const std::vector<BonusDefinition>& GetBonusList();
    BOT_API std::string GetBonusName(int bonusId, bool isEnglish);

    BOT_API void RenderUI(bool* pOpen);
    BOT_API void UpdateLogic();
    BOT_API void UpdateStockCounts();
    BOT_API void ReadSlotData(int slotIndex);
    BOT_API void ReadSelectedNPC();
    BOT_API void AddTargetGroup();
    BOT_API void RemoveTargetGroup();
}
