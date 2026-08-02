# Kostüm Efsun Botu (Costume Enchant Bot) - Standalone Proje

Metin2 Serverfiles ve Client UI sistemleri için özel olarak tasarlanmış **Kostüm Efsun Botu** modülü.

## 📂 Proje Yapısı

* **`CostumeBot.h`**: Arayüz veri yapıları, dinamik grup mantığı (max 10 grup, varsayılan 2 grup) ve fonksiyon tanımları.
* **`CostumeBot.cpp`**: ImGui arayüz çizim mantığı, Metin2 efsun isim veritabanı (TR/EN) ve eşleşme kontrol motoru.

## 🌟 Özellikler

1. **Genişletilebilir Alternatif Gruplar:**
   - Açılışta varsayılan **2 Grup (1. Grup Ana, 2. Grup Alternatif)** ile başlatılır.
   - **`+ Grup Ekle`** butonu ile **10. gruba kadar** dinamik olarak genişletilebilir.
   - Her grup kendi içinde minimum eşleşme sayısı (`Eşleşme`) ve özel efsun kuralları barındırır.
   - Efsun şartları sağlanan gruba canlı yeşil vurgu çerçevesi eklenir.

2. **Tam Dil Desteği (TR / EN):**
   - Tek tıkla anında arayüz ve efsun isim dili değişimi (`Dil: TR` / `Lang: EN`).

3. **Mevcut Efsun & Slot Okuma:**
   - Slot indeksi (`Slot 0 Oku` / `Read Slot 0`) ve VNUM kontrolü.
   - Mevcut efsunların liste halinde anlık görüntelenmesi.

4. **Sonuç Afişleri & Bildirimler:**
   - `3 EFSUN OLDU!` / `3 ENCHANTS ACHIEVED!`
   - `İSTEDİĞİMİZ EFSUNLAR GELDİ!` / `TARGET ENCHANTS ACHIEVED!`

## 🛠️ Entegrasyon

Kendi serverfiles veya client projenizin ImGui render döngüsüne eklemek için:

```cpp
#include "CostumeBot.h"

// ImGui Render Döngünüzün İçi:
static bool g_ShowCostumeBotWindow = true;
CostumeBot::RenderUI(&g_ShowCostumeBotWindow);
```
