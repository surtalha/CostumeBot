#if defined(_MSC_VER) && (_MSC_VER >= 1600)
#pragma execution_character_set("utf-8")
#endif

#include "CostumeBot.h"
#include "Memory.h"
#include "imgui.h"
#include <cstdio>
#include <cstring>
#include <windows.h>

// Globals (Settings.h'de extern olarak bildirilen)
std::mutex g_NetworkMutex;
DWORD      GetModule   = 0;
HANDLE     g_hProcess  = NULL;
bool       g_UninjectRequested = false;
char       g_DebugLog[256] = "Debug Log: Hazir";

// Auto-resize sistemi (main.cpp'de tanimlandi)
extern bool g_needResize;
extern int  g_desiredH;


namespace CostumeBot {

    BotState g_BotState;

    static const std::vector<BonusDefinition> s_BonusList = {

        // Aktif Kullanılacak Efsunlar

        { 17, "Yarı İnsanlara Karşı Güçlü",          "Strong Against Half-Humans"       },
        { 22, "Şeytanlara Karşı Güçlü",              "Strong Against Devils"            },
        { 18, "Hayvanlara Karşı Güçlü",              "Strong Against Animals"           },
        { 20, "Mistiklere Karşı Güçlü",              "Strong Against Mystics"           },
        { 19, "Orklara Karşı Güçlü",                 "Strong Against Orcs"              },
        { 21, "Ölümsüzlere Karşı Güçlü",             "Strong Against Undead"            },

        { 29, "Kılıç Savunması",                     "Sword Defense"                    },
        { 30, "Çiftel Savunması",                    "Two-Hand Defense"                 },
        { 31, "Bıçak Savunması",                     "Dagger Defense"                   },
        { 28, "Okları Savuşturma Şansı",             "Dodge Arrows"                     },
        { 34, "Oka Karşı Dayanıklılık",              "Arrow Resistance"                 },
        { 32, "Çan Savunması",                       "Bell Defense"                     },
        { 33, "Yelpaze Savunması",                   "Fan Defense"                      },
        { 96, "Pençe Savunması",                     "Claw Defense"                     },

        {  1, "Max HP",                              "Max HP"                           },
        {  2, "Max SP",                              "Max SP"                           },

        {  5, "Güç (STR)",                           "Strength (STR)"                   },
        {  4, "Zeka (INT)",                          "Intelligence (INT)"               },
        {  6, "Çeviklik (DEX)",                      "Dexterity (DEX)"                  },
        {  3, "Canlılık (VIT)",                      "Vitality (VIT)"                   },

        {  7, "Saldırı Hızı",                        "Attack Speed"                     },
        {  8, "Hareket Hızı",                        "Movement Speed"                   },
        {  9, "Büyü Hızı",                           "Casting Speed"                    },

        { 15, "Kritik Vuruş Şansı",                  "Critical Strike Chance"           },
        { 16, "Delici Vuruş Şansı",                  "Penetrating Strike Chance"        },
        { 12, "Zehirleme Şansı",                     "Poisoning Chance"                 },
        { 93, "Kanama Saldırısı",                    "Bleeding Attack"                  },
        { 13, "Sersemletme Şansı",                   "Stun Chance"                      },
        { 14, "Yavaşlatma Şansı",                    "Slow Chance"                      },

        { 43, "EXP Bonus Şansı",                     "EXP Bonus Chance"                 },
        { 44, "İki Kat Yang Düşürme Şansı",          "Double Gold Chance"               },


        // Kullanılmayan / Devre Dışı Efsunlar

        { 10, "HP Üretimi",                          "HP Regeneration"                  },
        { 11, "SP Üretimi",                          "SP Regeneration"                  },

        { 23, "HP Absorbe",                          "Damage Absorbed by HP"            },
        { 24, "SP Absorbe",                          "Damage Absorbed by SP"            },

        { 39, "Vücut Darbelerini Yansıtma",          "Reflect Physical Attack"           },

        //{ 25, "Düşmanın SP'sini Çalma Şansı",        "Chance to Steal SP"               },
        //{ 26, "Vuruşlarda SP Geri Kazanma",          "Chance to Restore SP"             },

        { 35, "Ateşe Karşı Dayanıklılık",            "Fire Resistance"                  },
        { 36, "Şimşeğe Karşı Dayanıklılık",          "Lightning Resistance"             },
        { 37, "Büyüye Karşı Dayanıklılık",           "Magic Resistance"                 },
        { 38, "Rüzgar Dayanıklılığı",                "Wind Resistance"                  },

        //{ 41, "Zehre Karşı Koyma",                   "Poison Resistance"                },

        { 53, "Saldırı Değeri",                      "Attack Value"                     },

        //{ 54, "Savunma",                             "Defense Value"                    },
        //{ 55, "Büyülü Saldırı Değeri",               "Magic Attack Value"               },
        //{ 56, "Büyülü Savunma",                      "Magic Defense Value"              },

        //{ 58, "Max Dayanıklılık",                    "Max Stamina"                      },

        //{ 59, "Savaşçılara Karşı Güçlü",             "Strong Against Warrior"           },
        //{ 60, "Ninjalara Karşı Güçlü",               "Strong Against Ninja"             },
        //{ 61, "Suralara Karşı Güçlü",                "Strong Against Sura"              },
        //{ 62, "Şamanlara Karşı Güçlü",               "Strong Against Shaman"            },
        //{ 63, "Canavarlara Karşı Güçlü",             "Strong Against Monster"           },

        //{ 71, "Beceri Hasarı",                       "Skill Damage"                     },
        //{ 72, "Ortalama Zarar",                      "Average Damage"                   },
        //{ 73, "Beceri Hasarına Karşı Koyma",         "Skill Damage Resistance"          },
        //{ 74, "Ortalama Zarara Karşı Direniş",       "Average Damage Resistance"        },

        //{ 78, "Savaşçılara Karşı Savunma",            "Warrior Defense"                  },
        //{ 79, "Ninjalara Karşı Savunma",              "Ninja Defense"                    },
        //{ 80, "Suralara Karşı Savunma",               "Sura Defense"                     },
        //{ 81, "Şamanlara Karşı Savunma",              "Shaman Defense"                   },
    };

    const std::vector<BonusDefinition>& GetBonusList() { return s_BonusList; }

    std::string GetBonusName(int id, bool en) {
        for (const auto& b : s_BonusList)
            if (b.id == id) return en ? b.nameEN : b.nameTR;
        return en ? ("Bonus #" + std::to_string(id)) : ("Efsun #" + std::to_string(id));
    }

    void UpdateStockCounts() {
        // Gerçek envanter okuması – CPythonPlayer singleton üzerinden
        g_BotState.transformStock = Memory::CountItemInInventory(g_BotState.transformVnum);
        g_BotState.enchanterStock = Memory::CountItemInInventory(g_BotState.enchanterVnum);
    }

    void AddTargetGroup() {
        if (g_BotState.targetGroups.size() >= 10) return;
        TargetGroup g;
        g.groupId         = (int)g_BotState.targetGroups.size() + 1;
        g.requiredMatches = 1;
        g_BotState.targetGroups.push_back(g);
    }

    void RemoveTargetGroup() {
        if (g_BotState.targetGroups.size() > 1)
            g_BotState.targetGroups.pop_back();
    }

    // ──────────────────────────────────────────────────────────
    // SLOT OKUMA
    // Gerçek bellek okuması: CPythonPlayer → m_akInventory[slot]
    // Ofset: +0x7C + slot*0x78 → vnum(+0x04), count(+0x0C), attrs(+0x31)
    // ──────────────────────────────────────────────────────────
    void ReadSlotData(int slotIndex) {
        g_BotState.targetSlot = slotIndex;
        g_BotState.currentAttributes.clear();

        InventoryItem item{};
        if (Memory::ReadItemAtSlot(slotIndex, item)) {
            g_BotState.targetVnum = item.vnum;
            for (int i = 0; i < 7; ++i)
                if (item.attributes[i].bType != 0)
                    g_BotState.currentAttributes.push_back(item.attributes[i]);
        }
        // Not: Eğer slot boşsa currentAttributes boş kalır → UI bunu gösterir.
    }

    void ReadSelectedNPC() { Memory::ReadSelectedNPC(g_BotState.targetNPC); }

    void CheckGroupMatches() {
        for (auto& grp : g_BotState.targetGroups) {
            int matchCount = 0;
            for (const auto& rule : grp.rules)
                for (const auto& attr : g_BotState.currentAttributes)
                    if (attr.bType == rule.bonusType && attr.sValue >= rule.minValue) {
                        matchCount++; break;
                    }
            grp.isMatched = (!grp.rules.empty() && matchCount >= grp.requiredMatches);
        }
    }

    // ──────────────────────────────────────────────────────────
    // BOT MANTİĞİ (TAB 0 – 3 Efsun Yap)
    //
    // Çalışma sırası:
    //   1. Hedef slottaki kostümü oku (mevcut efsunları güncelle)
    //   2. Efsun sayısı < 3 ise:
    //      a. Envanterden dönüştürücünün slotunu bul
    //      b. SendItemUseToItemPacket(dönüştürücü_slotu, kostüm_slotu)
    //         → Sunucu dönüştürücüyü kostüme uygular, yeni efsun yazar
    //   3. Efsun sayısı >= 3 olunca durdur
    //
    // BOT MANTİĞİ (TAB 1 – Efsun Değiştir)
    //
    //   1. Hedef slottaki kostümü oku
    //   2. Herhangi bir hedef grup eşleşmiyorsa:
    //      a. Envanterden efsun nesnesinin slotunu bul
    //      b. SendItemUseToItemPacket(efsun_slotu, kostüm_slotu)
    //         → Sunucu efsunları değiştirir
    //   3. Herhangi bir grup eşleşince durdur
    // ──────────────────────────────────────────────────────────
    void UpdateLogic() {
        DWORD now = GetTickCount();

        // 1. Envanter stok taramasını (ağır işlem) 500ms'de bir saniyede 2 kez olacak şekilde kısıtla (Takılmaları önler)
        static DWORD lastStockTick = 0;
        if (now - lastStockTick > 500) {
            UpdateStockCounts();
            lastStockTick = now;
        }

        // 2. Efsun okumasını ve eşleşme kontrolünü HER KAREDE (anlık) yap.
        // Böylece elle efsun atıldığında veya bot çalışırken efsunlar ASLA KAÇIRILMAZ.
        ReadSlotData(g_BotState.targetSlot);
        CheckGroupMatches();

        // Bot çalışmıyorsa efsun atma paket aşamasına geçme
        if (!g_BotState.isRunning) return;

        // 3. Efsun atma gecikmesi kontrolü (Sunucu koruması için güvenli 750ms)
        const DWORD SAFE_DELAY_MS = 750;
        if (now - g_BotState.lastTick < SAFE_DELAY_MS) return;
        g_BotState.lastTick = now;

        // ── MOD 0: 3 EFSUN YAPMA MODU (TAB 0) ────────────────
        if (g_BotState.activeMode == 0 && g_BotState.make3Enchants) {
            int enchantCount = 0;
            for (const auto& attr : g_BotState.currentAttributes)
                if (attr.bType != 0) enchantCount++;

            if (enchantCount >= 3) {
                // Hedef efsun sayısına ulaşıldı → durdur
                g_BotState.isTransformAchieved = true;
                g_BotState.isRunning = false;
                return;
            }

            // Dönüştürücüyü envanterden bul
            int transformSlot = Memory::FindFirstSlotByVnum(g_BotState.transformVnum);
            if (transformSlot < 0) {
                // Stok bitti → durdur
                g_BotState.isRunning = false;
                g_BotState.outOfStockTab0 = true;
                return;
            }

            // Donusturucuyu kostume surukle (0 = Normal Inventory)
            TItemPos srcPos(0, (WORD)transformSlot);
            TItemPos dstPos(0, (WORD)g_BotState.targetSlot);

            if (Memory::SendItemUseToItemPacket(srcPos, dstPos))
                g_BotState.transformUsedCount++;
        }

        // ── MOD 1: EFSUN DEĞİŞTİRME MODU (TAB 1) ────────────
        else if (g_BotState.activeMode == 1 && g_BotState.bonusChangeActive) {
            bool anyMatched = false;
            for (const auto& grp : g_BotState.targetGroups)
                if (grp.isMatched) { anyMatched = true; break; }

            if (anyMatched) {
                // İstenen efsunlar geldi → durdur
                g_BotState.isTargetEnchantsAchieved = true;
                g_BotState.isRunning = false;
                return;
            }

            // Efsun nesnesini envanterden bul
            int enchanterSlot = Memory::FindFirstSlotByVnum(g_BotState.enchanterVnum);
            if (enchanterSlot < 0) {
                // Stok bitti → durdur
                g_BotState.isRunning = false;
                g_BotState.outOfStockTab1 = true;
                return;
            }

            // Efsun nesnesini kostume surukle (0 = Normal Inventory)
            TItemPos srcPos(0, (WORD)enchanterSlot);
            TItemPos dstPos(0, (WORD)g_BotState.targetSlot);

            if (Memory::SendItemUseToItemPacket(srcPos, dstPos))
                g_BotState.enchanterUsedCount++;
        }
    }

    // ============================================================
    // YARDIMCI: Durum rengi + ikonu
    // ============================================================
    static void DrawStatusBar(bool isEN) {
        if (g_BotState.isRunning) {
            float t = (float)(GetTickCount() % 1000) / 1000.0f;
            float alpha = 0.6f + 0.4f * sinf(t * 6.28f);
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.2f, 1.0f, 0.5f, alpha));
            ImGui::Text(isEN ? "  >> RUNNING" : "  >> CALISIYOR");
            ImGui::PopStyleColor();
        } else if (g_BotState.isTransformAchieved || g_BotState.isTargetEnchantsAchieved) {
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.85f, 0.2f, 1.0f));
            ImGui::Text(isEN ? "  ** TARGET MET" : "  ** HEDEFE ULASILDI");
            ImGui::PopStyleColor();
        } else {
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.45f, 0.50f, 0.62f, 1.0f));
            ImGui::Text(isEN ? "  -- IDLE" : "  -- BEKLEMEDE");
            ImGui::PopStyleColor();
        }
    }

    // ============================================================
    // BAŞLAT / DURDUR Butonu (tam genişlik, renkli)
    // ============================================================
    static bool DrawStartStopButton(bool isEN, bool isRunning, bool* pStartClicked) {
        bool clicked = false;
        if (isRunning) {
            ImGui::PushStyleColor(ImGuiCol_Button,        ImVec4(0.65f, 0.10f, 0.12f, 1.0f));
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.80f, 0.15f, 0.18f, 1.0f));
            ImGui::PushStyleColor(ImGuiCol_ButtonActive,  ImVec4(0.90f, 0.20f, 0.22f, 1.0f));
            if (ImGui::Button(isEN ? "STOP" : "DURDUR", ImVec2(-1, 38)))
                clicked = true;
            ImGui::PopStyleColor(3);
        } else {
            ImGui::PushStyleColor(ImGuiCol_Button,        ImVec4(0.08f, 0.48f, 0.22f, 1.0f));
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.12f, 0.60f, 0.28f, 1.0f));
            ImGui::PushStyleColor(ImGuiCol_ButtonActive,  ImVec4(0.16f, 0.72f, 0.34f, 1.0f));
            if (ImGui::Button(isEN ? "START" : "BAŞLAT", ImVec2(-1, 38)))
                clicked = true;
            ImGui::PopStyleColor(3);
        }
        return clicked;
    }

    // ============================================================
    // BÖLÜM BAŞLIĞI (ince çizgi + renkli metin)
    // ============================================================
    static void SectionHeader(const char* label) {
        ImGui::Spacing();
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.35f, 0.78f, 0.95f, 1.0f));
        ImGui::Text(label);
        ImGui::PopStyleColor();
        ImGui::PushStyleColor(ImGuiCol_Separator, ImVec4(0.20f, 0.50f, 0.70f, 0.80f));
        ImGui::Separator();
        ImGui::PopStyleColor();
        ImGui::Spacing();
    }

    // ============================================================
    // STOK BADGE (küçük renkli kutu)
    // ============================================================
    static void StockBadge(const char* label, int count) {
        ImVec4 col = (count > 0)
            ? ImVec4(0.2f, 0.85f, 0.5f, 1.0f)
            : ImVec4(0.8f, 0.3f, 0.3f, 1.0f);
        ImGui::PushStyleColor(ImGuiCol_Text, col);
        ImGui::Text("%s: %d", label, count);
        ImGui::PopStyleColor();
    }

    // UTF-8 çok baytlı karakterleri (ş, ğ, ı, ç, ö, ü) güvenle silme
    static void PopUtf8Char(std::string& str) {
        if (str.empty()) return;
        while (!str.empty() && (static_cast<unsigned char>(str.back()) & 0xC0) == 0x80)
            str.pop_back();
        if (!str.empty())
            str.pop_back();
    }

    // ============================================================
    // ANA UI RENDER FONKSİYONU
    // ============================================================
    void RenderUI(bool* pOpen) {
        if (!pOpen || !*pOpen) return;

        UpdateStockCounts();
        bool isEN = (g_BotState.currentLanguage == 0);

        // Sekme, grup sayısı veya alttaki bildirim banner'ları değişince pencereyi tam sığacak şekilde büyüt/küçült
        {
            int curTab = g_BotState.currentTab;
            int curGrp = (int)g_BotState.targetGroups.size();
            bool bannerTab0 = g_BotState.outOfStockTab0 || g_BotState.isTransformAchieved;
            bool usageTab0  = (g_BotState.transformUsedCount > 0);
            bool bannerTab1 = g_BotState.outOfStockTab1 || g_BotState.isTargetEnchantsAchieved;
            bool usageTab1  = (g_BotState.enchanterUsedCount > 0);

            static int  s_prevTab = -1;
            static int  s_prevGrp = -1;
            static bool s_prevB0  = false, s_prevU0 = false;
            static bool s_prevB1  = false, s_prevU1 = false;

            if (curTab != s_prevTab || curGrp != s_prevGrp ||
                bannerTab0 != s_prevB0 || usageTab0 != s_prevU0 ||
                bannerTab1 != s_prevB1 || usageTab1 != s_prevU1)
            {
                s_prevTab = curTab;
                s_prevGrp = curGrp;
                s_prevB0  = bannerTab0;
                s_prevU0  = usageTab0;
                s_prevB1  = bannerTab1;
                s_prevU1  = usageTab1;

                int targetH = 390;
                if (curTab == 0) {
                    targetH = 390;
                    if (bannerTab0) targetH += 45;
                    if (usageTab0)  targetH += 22;
                } else if (curTab == 2) {
                    targetH = 300;
                } else { // Efsunlar Tab (curTab == 1)
                    int rows = (curGrp + 1) / 2;
                    if (rows < 1) rows = 1;
                    targetH = (rows == 1) ? 570 : 780;
                    if (bannerTab1) targetH += 45;
                    if (usageTab1)  targetH += 22;
                }

                g_desiredH = targetH;
                g_needResize = true;
            }
        }

        // Pencereyi D3D viewportuna tam kilitle → pencere-içinde-pencere yok
        ImGuiIO& io = ImGui::GetIO();
        ImGui::SetNextWindowPos(ImVec2(0, 0));
        ImGui::SetNextWindowSize(io.DisplaySize);

        ImGuiWindowFlags winFlags =
            ImGuiWindowFlags_NoTitleBar       |
            ImGuiWindowFlags_NoResize         |
            ImGuiWindowFlags_NoMove           |
            ImGuiWindowFlags_NoScrollbar      |
            ImGuiWindowFlags_NoScrollWithMouse;

        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
        ImGui::Begin("##MainWin", pOpen, winFlags);
        ImGui::PopStyleVar();

        // ── Özel başlık çubuğu ───────────────────────────────────────
        ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.05f, 0.06f, 0.10f, 1.0f));
        ImGui::BeginChild("##TitleBar", ImVec2(-1, 32), false,
                          ImGuiWindowFlags_NoScrollbar);

        ImGui::SetCursorPos(ImVec2(10, 8));
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.35f, 0.78f, 0.95f, 1.0f));
        ImGui::Text(isEN
            ? "CostumeEnchantBot  v2.0  by BlackMask11"
            : "Kostüm Efsun Botu  v2.0  by BlackMask11");
        ImGui::PopStyleColor();

        // Dil butonu
        ImGui::SameLine(io.DisplaySize.x - 80);
        ImGui::SetCursorPosY(5);
        ImGui::PushStyleColor(ImGuiCol_Button,        ImVec4(0.12f, 0.28f, 0.42f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.18f, 0.40f, 0.58f, 1.0f));
        if (ImGui::Button(isEN ? "TR" : "EN", ImVec2(32, 22)))
            g_BotState.currentLanguage = (g_BotState.currentLanguage == 1) ? 0 : 1;
        ImGui::PopStyleColor(2);

        // X kapat butonu
        ImGui::SameLine();
        ImGui::PushStyleColor(ImGuiCol_Button,        ImVec4(0.55f, 0.10f, 0.10f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.80f, 0.15f, 0.15f, 1.0f));
        if (ImGui::Button("X", ImVec2(22, 22)))
            *pOpen = false;
        ImGui::PopStyleColor(2);

        ImGui::EndChild(); // ##TitleBar
        ImGui::PopStyleColor(); // ChildBg

        // ── Durum çubuğu ─────────────────────────────────────────────
        ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.08f, 0.10f, 0.15f, 1.0f));
        ImGui::BeginChild("##StatusBar", ImVec2(-1, 24), false,
                          ImGuiWindowFlags_NoScrollbar);
        ImGui::SetCursorPosY(3);
        DrawStatusBar(isEN);
        ImGui::EndChild();
        ImGui::PopStyleColor();

        // ── İçerik alanı (16px ferah kenar boşluğu ile) ──────────────────────────────
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(16, 12));
        ImGui::BeginChild("##ContentArea", ImVec2(-1, -1), false, ImGuiWindowFlags_NoScrollbar);

        // Sekmeler
        if (ImGui::BeginTabBar("##Tabs")) {

            // ══════════════════════════════════════════════
            // TAB 1: KOSTÜM
            // ══════════════════════════════════════════════
            if (ImGui::BeginTabItem(isEN ? " Costume ##t0" : " Kostüm ##t0")) {
                g_BotState.currentTab = 0;
                ImGui::Indent(10.0f);


                SectionHeader(isEN ? "Target Item" : "Hedef Kostüm");

                // VNUM + slot kontrolleri (Esnek & Dikey Hizalı)
                ImGui::AlignTextToFramePadding();
                ImGui::SetNextItemWidth(90);
                ImGui::InputScalar("##VNUMInput", ImGuiDataType_U32, &g_BotState.targetVnum);
                ImGui::SameLine(0, 4);
                ImGui::Text("VNUM");

                ImGui::SameLine(0, 16);
                if (ImGui::ArrowButton("##SlotDn", ImGuiDir_Down))
                    if (g_BotState.targetSlot > 0) g_BotState.targetSlot--;
                ImGui::SameLine(0, 4);
                ImGui::AlignTextToFramePadding();
                ImGui::Text("%d", g_BotState.targetSlot);
                ImGui::SameLine(0, 4);
                if (ImGui::ArrowButton("##SlotUp", ImGuiDir_Up))
                    g_BotState.targetSlot++;
                ImGui::SameLine(0, 8);

                char readBtnLabel[32];
                if (isEN)
                    snprintf(readBtnLabel, sizeof(readBtnLabel), "Read Slot %d", g_BotState.targetSlot);
                else
                    snprintf(readBtnLabel, sizeof(readBtnLabel), "Slot %d Oku", g_BotState.targetSlot);

                ImGui::PushStyleColor(ImGuiCol_Button,        ImVec4(0.20f, 0.35f, 0.55f, 1.0f));
                ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.28f, 0.48f, 0.70f, 1.0f));
                if (ImGui::Button(readBtnLabel, ImVec2(90, 0)))
                    ReadSlotData(g_BotState.targetSlot);
                ImGui::PopStyleColor(2);

                SectionHeader(isEN ? "Current Enchants" : "Mevcut Efsunlar");

                if (g_BotState.currentAttributes.empty()) {
                    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.45f, 0.50f, 0.58f, 1.0f));
                    ImGui::Text(isEN
                        ? "  — Slot not read yet —"
                        : "  — Slot henüz okunmadı —");
                    ImGui::PopStyleColor();
                } else {
                    for (const auto& attr : g_BotState.currentAttributes) {
                        std::string name = GetBonusName(attr.bType, isEN);
                        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.75f, 0.88f, 1.0f, 1.0f));
                        ImGui::Text("  + %s : %d", name.c_str(), attr.sValue);
                        ImGui::PopStyleColor();
                    }
                }

                SectionHeader(isEN ? "Options" : "Seçenekler");

                ImGui::Checkbox(isEN ? "Stop at 3 Enchants" : "3 Efsunda Durdur",
                                &g_BotState.make3Enchants);
                ImGui::SameLine(ImGui::GetContentRegionAvail().x - 145);
                StockBadge(isEN ? "Converter" : "Dönüştürücü", g_BotState.transformStock);

                ImGui::Spacing();
                ImGui::Spacing();

                bool isTab0Running = g_BotState.isRunning && g_BotState.activeMode == 0;
                if (DrawStartStopButton(isEN, isTab0Running, nullptr)) {
                    if (isTab0Running) {
                        g_BotState.isRunning = false;
                    } else {
                        if (g_BotState.transformStock <= 0) {
                            g_BotState.outOfStockTab0 = true;
                        } else {
                            g_BotState.activeMode          = 0; // Sadece 70063 (Dönüştürücü) kullan
                            g_BotState.isRunning           = true;
                            g_BotState.isTransformAchieved = false;
                            g_BotState.outOfStockTab0      = false;
                            g_BotState.transformUsedCount  = 0; // Sayaci sifirla
                        }
                    }
                }

                if (g_BotState.outOfStockTab0) {
                    ImGui::Spacing();
                    ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.35f, 0.08f, 0.08f, 1.0f));
                    ImGui::BeginChild("##StockErr1", ImVec2(-1, 34), true, ImGuiWindowFlags_NoScrollbar);
                    ImGui::AlignTextToFramePadding();
                    ImGui::TextColored(ImVec4(1.0f, 0.45f, 0.45f, 1.0f),
                        isEN ? "   Stok bitti: Dönüştürücü bulunamadı"
                             : "   Stok bitti: Dönüştürücü bulunamadı");
                    ImGui::EndChild();
                    ImGui::PopStyleColor();
                }

                if (g_BotState.isTransformAchieved) {
                    ImGui::Spacing();
                    ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.05f, 0.30f, 0.12f, 1.0f));
                    ImGui::BeginChild("##Banner1", ImVec2(-1, 34), true, ImGuiWindowFlags_NoScrollbar);
                    ImGui::AlignTextToFramePadding();
                    ImGui::TextColored(ImVec4(0.3f, 1.0f, 0.55f, 1.0f),
                        isEN ? "   3 Enchants Done!"
                             : "   3 Efsun tamamlandı!");
                    ImGui::EndChild();
                    ImGui::PopStyleColor();
                }
                // Kullanim ozeti (Tab 0)
                if (g_BotState.transformUsedCount > 0) {
                    ImGui::Spacing();
                    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.50f, 0.60f, 0.78f, 1.0f));
                    ImGui::Text(isEN
                        ? "  Used: %d converter(s)"
                        : "  Kullanılan: %d dönüştürücü",
                        g_BotState.transformUsedCount);
                    ImGui::PopStyleColor();
                }

                ImGui::Unindent(10.0f);
                ImGui::EndTabItem();
            }
            // ══════════════════════════════════════════════
            // TAB 2: EFSUNLAR
            // ══════════════════════════════════════════════
            if (ImGui::BeginTabItem(isEN ? " Enchants ##t1" : " Efsunlar ##t1")) {
                g_BotState.currentTab = 1;
                ImGui::Indent(10.0f);
                //ImGui::Spacing();


                // Ust satir: checkbox sol, stok badge sag
                {
                    float availW = ImGui::GetContentRegionAvail().x;
                    ImGui::Checkbox(isEN ? "Change Bonus" : "Bonus Değiştir", &g_BotState.bonusChangeActive);
                    ImGui::SameLine(availW - 95);
                    StockBadge(isEN ? "Enchanter" : "Efsunlayıcı", g_BotState.enchanterStock);
                }

                // Mevcut efsunlar (kompakt kutu)
                //ImGui::Spacing();
                ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.40f, 0.82f, 1.0f, 1.0f));
                ImGui::Text(isEN ? "Current Enchants" : "Mevcut Efsunlar");
                ImGui::PopStyleColor();
                ImGui::PushStyleColor(ImGuiCol_Separator, ImVec4(0.20f, 0.45f, 0.70f, 0.70f));
                ImGui::Separator();
                ImGui::PopStyleColor();

                ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.07f, 0.09f, 0.13f, 1.0f));
                ImGui::BeginChild("##AttrBox2", ImVec2(-1, 62), true, ImGuiWindowFlags_NoScrollbar);
                ImGui::SetWindowFontScale(0.857f); // 14px -> 12px (2px kucuk)
                if (g_BotState.currentAttributes.empty()) {
                    ImGui::SetCursorPosY(8);
                    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.35f, 0.40f, 0.52f, 1.0f));
                    ImGui::Text(isEN ? "  Slot not read" : "  Okunmadı");
                    ImGui::PopStyleColor();
                } else {
                    for (const auto& a : g_BotState.currentAttributes) {
                        std::string nm = GetBonusName(a.bType, isEN);
                        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.72f, 0.88f, 1.0f, 1.0f));
                        ImGui::Text("  + %s : %d", nm.c_str(), a.sValue);
                        ImGui::PopStyleColor();
                    }
                }
                ImGui::SetWindowFontScale(1.0f);
                ImGui::EndChild();
                ImGui::PopStyleColor();

                // ── Hedef Efsun Grupları ──────────────────────
                ImGui::Spacing();
                ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.40f, 0.82f, 1.0f, 1.0f));
                ImGui::Text(isEN ? "Target Enchant Groups" : "Hedef Efsun Grupları");
                ImGui::PopStyleColor();
                ImGui::PushStyleColor(ImGuiCol_Separator, ImVec4(0.20f, 0.45f, 0.70f, 0.70f));
                ImGui::Separator();
                ImGui::PopStyleColor();
                //ImGui::Spacing();

                // Gruplar alanı: Yükseklik kartların tam boyutuna kilitlenir (gruplar altında boşluk açılmaz)
                int grpCount = (int)g_BotState.targetGroups.size();
                int grpRows = (grpCount + 1) / 2;
                if (grpRows < 1) grpRows = 1;
                float grpAreaH = (grpRows == 1) ? 206.0f : 416.0f;
                ImGui::BeginChild("##GrpArea", ImVec2(-1, grpAreaH), false);

                const auto& bonusList = GetBonusList();
                float totalW = ImGui::GetContentRegionAvail().x;
                float cardW  = (totalW - 6.0f) * 0.5f;

                for (size_t i = 0; i < g_BotState.targetGroups.size(); ++i) {
                    auto& grp = g_BotState.targetGroups[i];

                    ImGui::PushStyleColor(ImGuiCol_Border,
                        grp.isMatched
                            ? ImVec4(0.10f, 0.92f, 0.35f, 1.0f)
                            : ImVec4(0.16f, 0.20f, 0.30f, 1.0f));
                    ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.08f, 0.10f, 0.16f, 1.0f));
                    ImGui::PushStyleVar(ImGuiStyleVar_ChildBorderSize, grp.isMatched ? 3.0f : 1.0f);

                    std::string cid = "##C" + std::to_string(i);
                    // Kart: sabit boyut — 14px font icin guvenli deger
                    const float CARD_H      = 200.0f;
                    const float RULE_LIST_H = 75.0f;
                    ImGui::BeginChild(cid.c_str(), ImVec2(cardW, CARD_H), true, ImGuiWindowFlags_NoScrollbar);

                    // ── Kart başlığı ve Eşleşme (Dikey Hizalı & Belirgin) ──
                    ImGui::AlignTextToFramePadding();

                    // Grup İsmi (Belirgin & Parlak)
                    ImGui::PushStyleColor(ImGuiCol_Text,
                        grp.isMatched
                            ? ImVec4(0.20f, 1.0f, 0.52f, 1.0f)
                            : ImVec4(0.95f, 0.98f, 1.00f, 1.0f));
                    char grpTitle[32];
                    if (isEN) snprintf(grpTitle, 32, "Group %d", (int)i + 1);
                    else      snprintf(grpTitle, 32, "Grup %d",  (int)i + 1);
                    ImGui::Text(grpTitle);
                    ImGui::PopStyleColor();

                    // Eşleşme sayısı (Dinamik olarak kuralların sayısına göre sınırlandırılır)
                    int maxMatch = (int)grp.rules.size();
                    if (maxMatch < 1) maxMatch = 1;
                    if (grp.requiredMatches < 1) grp.requiredMatches = 1;
                    if (grp.requiredMatches > maxMatch) grp.requiredMatches = maxMatch;
                    if (grp.requiredMatches > 3) grp.requiredMatches = 3;

                    // Eşleşme Etiketi + Kutusu (Dinamik Dil Genişliği & Sağa hizalı & Dikey hizalı)
                    float matchSectionWidth = isEN ? 88.0f : 96.0f;
                    ImGui::SameLine();
                    ImGui::SetCursorPosX(cardW - matchSectionWidth);

                    ImGui::AlignTextToFramePadding();
                    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.40f, 0.85f, 1.0f, 1.0f));
                    ImGui::Text(isEN ? "Match:" : "Eşleşme:");
                    ImGui::PopStyleColor();

                    ImGui::SameLine(0, 4);
                    ImGui::SetNextItemWidth(36.0f);
                    ImGui::InputInt(("##M" + std::to_string(i)).c_str(), &grp.requiredMatches, 0, 0);

                    //ImGui::Spacing();
                    ImGui::Separator();
                    //ImGui::Spacing();

                    // Yardımcı lambda: Efsun bu grupta zaten ekli mi?
                    auto isAlreadyAdded = [&](int bonusId) {
                        for (const auto& r : grp.rules)
                            if (r.bonusType == bonusId) return true;
                        return false;
                    };

                    // Seçili indeks eklenmiş bir efsunsa, eklenmemiş ilk efsuna kaydır
                    if (isAlreadyAdded(bonusList[grp.selectedBonusComboIdx].id)) {
                        for (size_t bi = 0; bi < bonusList.size(); ++bi) {
                            if (!isAlreadyAdded(bonusList[bi].id)) {
                                grp.selectedBonusComboIdx = (int)bi;
                                break;
                            }
                        }
                    }

                    // Kullanılabilir efsun var mı kontrol et
                    bool hasAvailable = false;
                    for (size_t bi = 0; bi < bonusList.size(); ++bi) {
                        if (!isAlreadyAdded(bonusList[bi].id)) {
                            hasAvailable = true; break;
                        }
                    }

                    // Satir 1: Combo (tam genislik - eklenmis efsunlar gizlenir)
                    const char* comboLabel = hasAvailable
                        ? (isEN ? bonusList[grp.selectedBonusComboIdx].nameEN.c_str()
                                : bonusList[grp.selectedBonusComboIdx].nameTR.c_str())
                        : (isEN ? "All Added" : "Tümü Eklendi");

                    ImGui::SetNextItemWidth(-1);
                    if (hasAvailable && ImGui::BeginCombo(("##BC" + std::to_string(i)).c_str(), comboLabel))
                    {
                        for (size_t bi = 0; bi < bonusList.size(); ++bi) {
                            // Bu grupta zaten ekli olan efsunları açılır listede gösterme
                            if (isAlreadyAdded(bonusList[bi].id)) continue;

                            bool sel = ((int)bi == grp.selectedBonusComboIdx);
                            const char* nm = isEN
                                ? bonusList[bi].nameEN.c_str()
                                : bonusList[bi].nameTR.c_str();
                            if (ImGui::Selectable(nm, sel))
                                grp.selectedBonusComboIdx = (int)bi;
                            if (sel) ImGui::SetItemDefaultFocus();
                        }
                        ImGui::EndCombo();
                    }

                    // Satir 2: Deger input (50px) + "+" butonu (kalan) - Tam Dikey Hizalama
                    ImGui::SetNextItemWidth(50.0f);
                    ImGui::InputInt(("##V" + std::to_string(i)).c_str(), &grp.inputVal, 0, 0);
                    if (grp.inputVal < 1) grp.inputVal = 1;

                    ImGui::SameLine(0, 6);
                    ImGui::PushStyleColor(ImGuiCol_Button,        ImVec4(0.10f, 0.50f, 0.24f, 1.0f));
                    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.15f, 0.65f, 0.32f, 1.0f));
                    ImGui::PushStyleColor(ImGuiCol_ButtonActive,  ImVec4(0.20f, 0.80f, 0.40f, 1.0f));
                    char addBtnId[32]; snprintf(addBtnId, sizeof(addBtnId), "+##A%d", (int)i);
                    if (hasAvailable && ImGui::Button(addBtnId, ImVec2(-1, 0))) {
                        const auto& sb = bonusList[grp.selectedBonusComboIdx];
                        if (!isAlreadyAdded(sb.id)) {
                            grp.rules.push_back({sb.id, grp.inputVal, sb.nameTR, sb.nameEN});
                            // Otomatik olarak henüz eklenmemiş sıradaki efsuna geç
                            for (size_t bi = 0; bi < bonusList.size(); ++bi) {
                                if (!isAlreadyAdded(bonusList[bi].id)) {
                                    grp.selectedBonusComboIdx = (int)bi;
                                    break;
                                }
                            }
                        }
                    }
                    ImGui::PopStyleColor(3);

                    //ImGui::Spacing();

                    // Kural listesi: '-' butonu sagda, metin solda (sabit hizalama, titreme/daralma yapmaz)
                    ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.05f, 0.07f, 0.11f, 1.0f));
                    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8, 4));
                    ImGui::BeginChild(("##RL" + std::to_string(i)).c_str(), ImVec2(-1, RULE_LIST_H), true);
                    ImGui::SetWindowFontScale(0.857f); // 14px -> 12px (2px kucuk)

                    // GetWindowWidth() scrollbar acilip kapansada sabittir -> titreme/daralma yapmaz
                    float winW = ImGui::GetWindowWidth();
                    float btnX = winW - 34.0f;
                    if (btnX < 50.0f) btnX = 50.0f;

                    for (size_t ri = 0; ri < grp.rules.size(); ++ri) {
                        const auto& r = grp.rules[ri];

                        // 1. Metni solda ferah marj ile çiz (hiçbir harf kesilmez)
                        ImGui::SetCursorPosX(4.0f);
                        ImGui::AlignTextToFramePadding();
                        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.85f, 0.92f, 1.0f, 1.0f));

                        std::string bName = isEN ? r.nameEN : r.nameTR;
                        std::string valSuffix = " >= " + std::to_string(r.minValue);
                        float maxNameW = btnX - 10.0f - ImGui::CalcTextSize(valSuffix.c_str()).x;

                        // UTF-8 uyumlu güvenli karakter silme (Türkçe karakterleri bölmez)
                        size_t origLen = isEN ? r.nameEN.length() : r.nameTR.length();
                        while (bName.length() > 3 && ImGui::CalcTextSize(bName.c_str()).x > maxNameW) {
                            PopUtf8Char(bName);
                        }
                        if (bName.length() < origLen) {
                            PopUtf8Char(bName);
                            bName += "..";
                        }

                        std::string ruleTxt = bName + valSuffix;
                        ImGui::TextUnformatted(ruleTxt.c_str());
                        ImGui::PopStyleColor();

                        // 2. '-' butonunu en sağ kenara tam oturt
                        ImGui::SameLine();
                        ImGui::SetCursorPosX(btnX);
                        ImGui::PushStyleColor(ImGuiCol_Button,        ImVec4(0.60f, 0.10f, 0.10f, 1.0f));
                        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.82f, 0.16f, 0.16f, 1.0f));
                        ImGui::PushStyleColor(ImGuiCol_ButtonActive,  ImVec4(1.00f, 0.22f, 0.22f, 1.0f));
                        char delBtnId[32]; snprintf(delBtnId, sizeof(delBtnId), "-##D%d_%d", (int)i, (int)ri);
                        bool erased = ImGui::Button(delBtnId, ImVec2(18, 18));
                        ImGui::PopStyleColor(3);

                        if (erased) {
                            grp.rules.erase(grp.rules.begin() + ri);
                            break;
                        }
                    }

                    ImGui::SetWindowFontScale(1.0f);
                    ImGui::EndChild();
                    ImGui::PopStyleVar();   // WindowPadding
                    ImGui::PopStyleColor(); // ChildBg

                    ImGui::EndChild();       // kart
                    ImGui::PopStyleVar();    // ChildBorderSize
                    ImGui::PopStyleColor(2); // Border + ChildBg

                    // Çift sütun: tek indeks → SameLine
                    if (i % 2 == 0 && (i + 1) < g_BotState.targetGroups.size())
                        ImGui::SameLine(0, 6);
                }

                ImGui::EndChild(); // GrpArea
                ImGui::Spacing();

                // Grup ekle / sil — yan yana esit genislikte
                {
                    float bw = (ImGui::GetContentRegionAvail().x - 6) * 0.5f;
                    ImGui::PushStyleColor(ImGuiCol_Button,        ImVec4(0.10f, 0.30f, 0.16f, 1.0f));
                    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.14f, 0.42f, 0.22f, 1.0f));
                    ImGui::PushStyleColor(ImGuiCol_ButtonActive,  ImVec4(0.18f, 0.52f, 0.28f, 1.0f));
                    if (ImGui::Button(isEN ? "+ Add Group" : "+ Grup Ekle", ImVec2(bw, 26)))
                        AddTargetGroup();
                    ImGui::PopStyleColor(3);
                    ImGui::SameLine(0, 6);
                    ImGui::PushStyleColor(ImGuiCol_Button,        ImVec4(0.42f, 0.08f, 0.08f, 1.0f));
                    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.60f, 0.12f, 0.12f, 1.0f));
                    ImGui::PushStyleColor(ImGuiCol_ButtonActive,  ImVec4(0.75f, 0.16f, 0.16f, 1.0f));
                    if (ImGui::Button(isEN ? "- Remove Group" : "- Grup Sil", ImVec2(bw, 26)))
                        RemoveTargetGroup();
                    ImGui::PopStyleColor(3);
                }

                ImGui::Spacing();

                // BASLAT / DURDUR
                bool isTab1Running = g_BotState.isRunning && g_BotState.activeMode == 1;
                if (isTab1Running) {
                    ImGui::PushStyleColor(ImGuiCol_Button,        ImVec4(0.55f, 0.10f, 0.10f, 1.0f));
                    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.72f, 0.14f, 0.14f, 1.0f));
                    ImGui::PushStyleColor(ImGuiCol_ButtonActive,  ImVec4(0.85f, 0.18f, 0.18f, 1.0f));
                    if (ImGui::Button(isEN ? "STOP" : "DURDUR", ImVec2(-1, 34))) {
                        g_BotState.isRunning = false;
                    }
                    ImGui::PopStyleColor(3);
                } else {
                    ImGui::PushStyleColor(ImGuiCol_Button,        ImVec4(0.10f, 0.38f, 0.20f, 1.0f));
                    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.14f, 0.52f, 0.28f, 1.0f));
                    ImGui::PushStyleColor(ImGuiCol_ButtonActive,  ImVec4(0.18f, 0.62f, 0.34f, 1.0f));
                    if (ImGui::Button(isEN ? "START" : "BAŞLAT", ImVec2(-1, 34))) {
                        if (g_BotState.enchanterStock <= 0) {
                            g_BotState.outOfStockTab1 = true;
                        } else {
                            g_BotState.activeMode               = 1; // Sadece 70064 (Efsunlayıcı) kullan
                            g_BotState.isRunning                = true;
                            g_BotState.isTargetEnchantsAchieved = false;
                            g_BotState.outOfStockTab1           = false;
                            g_BotState.enchanterUsedCount       = 0; // Sayaci sifirla
                        }
                    }
                    ImGui::PopStyleColor(3);
                }

                if (g_BotState.outOfStockTab1) {
                    ImGui::Spacing();
                    ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.35f, 0.08f, 0.08f, 1.0f));
                    ImGui::BeginChild("##StockErr2", ImVec2(-1, 34), true, ImGuiWindowFlags_NoScrollbar);
                    ImGui::SetCursorPosY(8);
                    ImGui::TextColored(ImVec4(1.0f, 0.45f, 0.45f, 1.0f),
                        isEN ? "   Stok bitti: Efsunlayıcı bulunamadı"
                             : "   Stok bitti: Efsunlayıcı bulunamadı");
                    ImGui::EndChild();
                    ImGui::PopStyleColor();
                }

                if (g_BotState.isTargetEnchantsAchieved) {
                    ImGui::Spacing();
                    ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.04f, 0.26f, 0.10f, 1.0f));
                    ImGui::BeginChild("##Banner2", ImVec2(-1, 34), true, ImGuiWindowFlags_NoScrollbar);
                    ImGui::SetCursorPosY(8);
                    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.25f, 1.0f, 0.52f, 1.0f));
                    ImGui::Text(isEN ? "   Hedef efsunlar tamamlandı!"
                                    : "   Hedef efsunlar tamamlandı!");
                    ImGui::PopStyleColor();
                    ImGui::EndChild();
                    ImGui::PopStyleColor();
                }

                // Kullanim ozeti (Tab 1)
                if (g_BotState.enchanterUsedCount > 0) {
                    ImGui::Spacing();
                    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.50f, 0.60f, 0.78f, 1.0f));
                    ImGui::Text(isEN
                        ? "  Used: %d enchanter(s)"
                        : "  Kullanılan: %d efsunlayıcı",
                        g_BotState.enchanterUsedCount);
                    ImGui::PopStyleColor();
                }

                ImGui::Unindent(10.0f);
                ImGui::EndTabItem();
            }

            // ══════════════════════════════════════════════
            // TAB 3: AYARLAR
            // ══════════════════════════════════════════════
            if (ImGui::BeginTabItem(isEN ? " Settings ##t2" : " Ayarlar ##t2")) {
                g_BotState.currentTab = 2;
                ImGui::Indent(10.0f);
                ImGui::Spacing();


                // Iki sutun: label uzerinde, input altinda
                float colW = (ImGui::GetContentRegionAvail().x - 8) * 0.5f;

                ImGui::BeginGroup();
                ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.55f, 0.65f, 0.80f, 1.0f));
                ImGui::Text(isEN ? "Converter VNUM" : "Dönüştürücü VNUM");
                ImGui::PopStyleColor();
                ImGui::SetNextItemWidth(colW);
                ImGui::InputScalar("##TransVnum", ImGuiDataType_U32, &g_BotState.transformVnum);
                ImGui::EndGroup();

                ImGui::SameLine(0, 8);

                ImGui::BeginGroup();
                ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.55f, 0.65f, 0.80f, 1.0f));
                ImGui::Text(isEN ? "Enchanter VNUM" : "Efsunlayıcı VNUM");
                ImGui::PopStyleColor();
                ImGui::SetNextItemWidth(colW);
                ImGui::InputScalar("##EncVnum", ImGuiDataType_U32, &g_BotState.enchanterVnum);
                ImGui::EndGroup();

                SectionHeader(isEN ? "NPC" : "NPC");

                ImGui::PushStyleColor(ImGuiCol_Button,        ImVec4(0.15f, 0.35f, 0.55f, 1.0f));
                ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.20f, 0.48f, 0.70f, 1.0f));
                if (ImGui::Button(isEN ? "Read Target NPC" : "Hedef NPC Oku", ImVec2(-1, 28)))
                    ReadSelectedNPC();
                ImGui::PopStyleColor(2);

                ImGui::Spacing();
                if (g_BotState.targetNPC.isSelected) {
                    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.2f, 0.9f, 0.45f, 1.0f));
                    ImGui::Text("  %s  (VID: %lu)", g_BotState.targetNPC.name, (unsigned long)g_BotState.targetNPC.vid);
                    ImGui::PopStyleColor();
                } else {
                    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.60f, 0.68f, 0.78f, 1.0f));
                    ImGui::Text(isEN ? "  No NPC selected" : "  NPC seçilmedi");
                    ImGui::PopStyleColor();
                }

                ImGui::Spacing();
                ImGui::Separator();
                ImGui::Spacing();
                ImGui::Checkbox(isEN ? "Auto-Buy when out of stock" : "Stok bitince otomatik satın al", &g_BotState.autoBuyActive);

                ImGui::Unindent(10.0f);
                ImGui::EndTabItem();
            }


            ImGui::EndTabBar();
        } // TabBar

        UpdateLogic();

        ImGui::EndChild(); // ContentArea
        ImGui::PopStyleVar(); // WindowPadding

        ImGui::End();
    }

} // namespace CostumeBot
