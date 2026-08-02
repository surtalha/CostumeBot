# 🛡️ Costume Enchant Bot / Kostüm Efsun Botu

[ English ](#-english) | [ Türkçe ](#-türkçe)

---

## 🇬🇧 English

A modern, standalone **Costume Enchant Bot** module designed for Metin2 Client UI systems and Serverfiles integration, powered by **C++** and **Dear ImGui**.

### 🌟 Features

1. **Dynamic Alternative Bonus Groups:**
   - Starts with **2 default groups** (Group 1: Main Target, Group 2: Alternative).
   - Dynamically expandable up to **10 groups** using the `+ Add Group` button.
   - Each group contains its own minimum match requirement (`Match Count`) and custom bonus rules.
   - Active green highlight border when a group's target bonuses are satisfied.

2. **Full Dual Language Support (EN / TR):**
   - Instant UI language switching with a single click (`Lang: EN` / `Dil: TR`).
   - Built-in bonus name translations for both English and Turkish.

3. **Real-time Slot & Bonus Reading:**
   - Reads item slot index (`Read Slot 0`) and VNUM verification.
   - Live display of current item bonuses and values.

4. **Visual Banners & Notifications:**
   - Status indicators: `3 ENCHANTS ACHIEVED!` / `TARGET ENCHANTS ACHIEVED!`
   - Real-time matching engine feedback.

### 📂 Project Structure

* **`CostumeBot.h`**: Data structures, dynamic group management (max 10 groups, default 2), and core function prototypes.
* **`CostumeBot.cpp`**: ImGui UI rendering logic, Metin2 bonus name database (TR/EN), and pattern matching engine.
* **`Memory.h` / `Settings.h`**: Memory manipulation utilities and configuration structures.

### 🛠️ Quick Integration

To integrate into your client or ImGui render loop:

```cpp
#include "CostumeBot.h"

// Inside your ImGui Render Loop:
static bool g_ShowCostumeBotWindow = true;
CostumeBot::RenderUI(&g_ShowCostumeBotWindow);
```

---

## 🇹🇷 Türkçe

Metin2 Serverfiles ve Client UI sistemleri için C++ ve Dear ImGui ile özel olarak tasarlanmış **Kostüm Efsun Botu** modülü.

### 🌟 Özellikler

1. **Genişletilebilir Alternatif Efsun Grupları:**
   - Açılışta varsayılan **2 Grup (1. Grup Ana, 2. Grup Alternatif)** ile başlatılır.
   - **`+ Grup Ekle`** butonu ile **10. gruba kadar** dinamik olarak genişletilebilir.
   - Her grup kendi içinde minimum eşleşme sayısı (`Eşleşme`) ve özel efsun kuralları barındırır.
   - Efsun şartları sağlanan gruba canlı yeşil vurgu çerçevesi eklenir.

2. **Tam Çift Dil Desteği (TR / EN):**
   - Tek tıkla anında arayüz ve efsun isim dili değişimi (`Dil: TR` / `Lang: EN`).
   - Türkçe ve İngilizce efsun isim veritabanı.

3. **Mevcut Efsun & Slot Okuma:**
   - Slot indeksi (`Slot 0 Oku` / `Read Slot 0`) ve VNUM kontrolü.
   - Mevcut efsunların liste halinde anlık görüntelenmesi.

4. **Sonuç Afişleri & Bildirimler:**
   - `3 EFSUN OLDU!` / `3 ENCHANTS ACHIEVED!`
   - `İSTEDİĞİMİZ EFSUNLAR GELDİ!` / `TARGET ENCHANTS ACHIEVED!`

### 📂 Proje Yapısı

* **`CostumeBot.h`**: Arayüz veri yapıları, dinamik grup mantığı (max 10 grup, varsayılan 2 grup) ve fonksiyon tanımları.
* **`CostumeBot.cpp`**: ImGui arayüz çizim mantığı, Metin2 efsun isim veritabanı (TR/EN) ve eşleşme kontrol motoru.
* **`Memory.h` / `Settings.h`**: Bellek okuma araçları ve yapılandırma ayarları.

### 🛠️ Entegrasyon

Kendi serverfiles veya client projenizin ImGui render döngüsüne eklemek için:

```cpp
#include "CostumeBot.h"

// ImGui Render Döngünüzün İçi:
static bool g_ShowCostumeBotWindow = true;
CostumeBot::RenderUI(&g_ShowCostumeBotWindow);
```
