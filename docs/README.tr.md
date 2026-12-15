# ScriptHookVI

[English](../README.md) · **Türkçe** · [Deutsch](README.de.md) · [Español](README.es.md) · [Русский](README.ru.md)

[![build](https://github.com/nanoeray/ScriptHookVI/actions/workflows/build.yml/badge.svg)](https://github.com/nanoeray/ScriptHookVI/actions/workflows/build.yml)
[![release](https://img.shields.io/github/v/release/nanoeray/ScriptHookVI?include_prereleases)](https://github.com/nanoeray/ScriptHookVI/releases)
[![license: MIT](https://img.shields.io/badge/license-MIT-blue.svg)](../LICENSE)

> Bu çeviri İngilizce README'den yapılmıştır; çelişki olursa İngilizce sürüm geçerlidir.

ScriptHookVI, Windows'ta **darner**, **larp** veya **VIctory Bogdy** çalışma ortamı altında çalışan **GTA VI** (Xbox oyun sürümü **930.048.020**)
için bir script hook'tur. GTA V'teki ScriptHookV gibi çalışır: oyunun script native'lerini çalışma anında bulur,
modlarınızı oyunun kendi script iş parçacığında çalıştırır ve onlara ScriptHookV tarzı bir C++ API sunar
(`scriptRegister`, `WAIT`, `nativeInit` / `nativePush64` / `nativeCall`, `invoke<>` ...).

İlk mod olarak **NativeTrainerVI** ile birlikte gelir: İngilizce, Türkçe, Almanca, İspanyolca ve Rusça
dillerinde kullanılabilen, **Lua modlarını** da çalıştıran, oyun içi bir trainer menüsü (F4).

0.10'dan beri hook, [ViceHook](https://github.com/0x000NULL/vicehook)'un (MIT) özelliklerini taşır: ekrana
çizim, bir native konsolu (F11), spawn, araç parçaları, harita işaretleri, hikâye akışı, gamepad girişi ve
`sdk/natives.h` içinde 6.829 native'in tamamının adı. ViceHook'un SDK'sı için yazılmış modlar ScriptHookVI ile
değişiklik yapmadan derlenir ve ikisi de kuruluysa ScriptHookVI, ViceHook ile yan yana çalışır.

> 👩‍💻 **Mod mu yazıyorsunuz?** **[Mod geliştirici rehberini (docs/DEVELOPING.md)](DEVELOPING.md)** okuyun.

---

## İçindekiler

- [Durum ve sınırlamalar](#durum-ve-sınırlamalar)
- [Kurulum](#kurulum)
- [Kaldırma](#kaldırma)
- [Başka modları kurmak: `mods\<ModName>\` kuralı](#başka-modları-kurmak-modsmodname-kuralı)
- [Trainer (NativeTrainerVI)](#trainer-nativetrainervi)
- [Yapılandırma](#yapılandırma)
- [Sorun giderme](#sorun-giderme)
- [Kaynaktan derleme](#kaynaktan-derleme)
- [Nasıl çalışır](#nasıl-çalışır)
- [Emeği geçenler ve sorumluluk reddi](#emeği-geçenler-ve-sorumluluk-reddi)

## Durum ve sınırlamalar

Bu, topluluk tarafından yapılmış, erken aşamadaki bir projedir. Lütfen kurmadan önce bu bölümü okuyun.

| Alan | Durum |
| --- | --- |
| Native bulma, script tick, fiber'lar, mod yükleme | Çalışıyor. Native tablosu çalışma anında oyunun kodundan okunur; diskteki hiçbir şey değiştirilmez. |
| Oyuncu: can, konum, ışınlanma | Çalışıyor. *Yere ışınlan* sayfasında 7 sabit nokta ve konumunu oyunun kendisinin çalışma anında bulduğu 32 adlandırılmış yer var (oyunun konum vermediği yer bildirilir, hiçbir şey olmaz). |
| Aranma seviyesi: okuma, sıfırlama, "hiç aranma" | Çalışıyor. Seviyeyi yükseltmek (+1 yıldız, 5 yıldız) **deneyseldir**. |
| Oyun saati | Çalışıyor: saati okuma ve 00:00 / 06:00 / 12:00 / 18:00 yapma. |
| Araç çıkarma (spawn) | Çalışıyor (oyunda doğrulandı). *Araç çağır* sayfası 930.048.020 oyun sürümündeki 319 araç çeşidinin hepsini listeler ve seçileni 6 m önüne koyar. Oyunun dahili oluşturma isteğini yalnızca bu sürümde geçerli sabit adreslerden kullanır: adresler önce kontrol edilir, başka bir sürümde hiçbir şey istenmez. |
| Ölümsüzlük, sınırsız dayanıklılık ve nefes, sınırsız focus, sınırsız zırh, sınırsız mermi | Çalışıyor. Zırh yalnızca bir zırh giyiliyken dolu tutulabilir. Sınırsız mermi şarjörü değil taşınan mermiyi dolu tutar; bu mermi envanterinin parçasıdır, yani kayda yazılır. |
| Serbest hareket (uçuş modu), ışınlanma silahı, araç silahı | Çalışıyor. Silahlar fareye tepki verir (sağ tuş basılıyken sol tık); gamepad tetiklemez. |
| Oyuncu modeli | **Deneysel, oyunda henüz doğrulanmadı.** Liste oyunun kendi ped tanımlarından okunur; yalnızca bir kısmının adı bilinir, kalanı etiketleri ve kimliğiyle gösterilir. Başka bir modelle oynarken oyun hangi hikâye karakterinin etkin olduğunu bilmez: kaydetmeden ya da göreve başlamadan önce kendi karakterine dön. |
| Silah verme | **Oyunun taşıma sınırına kadar çalışıyor** (oyunda doğrulandı). *Silah ver* sayfasında 95 silah var. Oyunun kendi taşıma kuralları yine geçerli (örneğin yalnızca iki uzun silah): dolu bir slot için istenen silah reddedilir ve bunu aşmanın bir yolu henüz bilinmiyor. Araç çıkarma gibi, önce kontrol edilen ve yalnızca 930.048.020 oyun sürümünde çalışan sabit adreslerdeki dahili oyun fonksiyonlarını kullanır. |
| Script global'leri (`getGlobalPtr`) | Yok; `nullptr` döndürür. |

Bilinmesi gerekenler:

- **Native adları geçicidir.** GTA VI'nın native hash'leri hiçbir açık veritabanıyla eşleşmiyor. Burada
  kullanılan adlar (`PLAYER_PED_ID`, `GET_PED_WANTED_LEVEL`, `GET_VEHICLE_MODEL_FROM_SPEC` ...) oyunun neyi
  çağırdığı izlendikten sonra bu proje tarafından verildi; bazıları yanlış olabilir ve ileride adları
  değişebilir.
- **930.048.020 oyun sürümüne bağlıdır.** Hash'ler ve birkaç sabit adres bu sürümden alınmıştır. Başka bir
  sürüm özelliklerin bir kısmını ya da tamamını bozabilir.
- Yalnızca tek oyunculu kullanım içindir. Başka oyuncuları etkileyebileceği hiçbir yerde kullanmayın.

## Desteklenen çalışma ortamları

| Çalışma ortamı | Durum | Yükleyici |
| --- | --- | --- |
| **darner** | ✅ test edildi, çalışıyor | oyun klasöründe `xinput1_4.dll` |
| **[larp](https://github.com/larpcity/larp)** (v1.2.3 ile test edildi) | ✅ test edildi, çalışıyor | `larp.exe`'nin yanında `winmm.dll` |
| **VIctory Bogdy** (launcher v2.4.0 ile test edildi) | ✅ hook yükleniyor ve modlar çalışıyor (birlikte gelen ViceHook'un yanında da) | `victory-amd.exe`'nin yanında `winmm.dll` |

Script hook'un kendisi (`ScriptHookVI.dll`), modlar ve ayarlar hepsinde aynıdır; yalnızca küçük yükleyici
farklıdır. Tüm yükleyiciler aynı anda kurulu olabilir.

## Kurulum

1. [Releases](https://github.com/nanoeray/ScriptHookVI/releases) sayfasından `ScriptHookVI-<version>.zip` dosyasını indirin.
2. **Her şeyi** oyun klasörüne, yani oyunun `.exe` dosyasının bulunduğu klasöre çıkarın (darner'da
   `darner.exe` de buradadır). Sonuçta şunlar olmalı:

   ```
   <game>\xinput1_4.dll                              loader for darner (passes XInput through to Windows)
   <game>\ScriptHookVI.dll                           the script hook
   <game>\mods\ScriptHookVI\ScriptHookVI.ini         settings
   <game>\mods\NativeTrainerVI\NativeTrainerVI.asi   the trainer mod
   <game>\mods\NativeTrainerVI\scripts\hello\       an example Lua mod
   <game>\winmm\winmm.dll                            loader for larp and VIctory Bogdy (see step 3)
   <game>\licenses\                                  licences of the code ScriptHookVI includes
   ```

3. **larp:** `<game>\winmm\winmm.dll` dosyasını `larp.exe`'nin yanına (larp'ın `bin` klasörüne) taşıyın.
   **VIctory Bogdy:** `<game>\winmm\winmm.dll` dosyasını `victory-amd.exe`'nin yanına kopyalayın; bu dosya
   `%LOCALAPPDATA%\VIctoryBogdy\launcher\versions\<version>\` içindedir (örneğin `v2.4.0`). Her launcher
   güncellemesi yeni bir sürüm klasörü getirir: `winmm.dll`'i yeniden onun içine kopyalayın. ScriptHookVI.dll
   ve `mods` klasörü oyun klasöründe (VIctory'nin oyunu çalıştırdığı klasörde) kalır; yükleyici bu klasörü
   VIctory'nin komut satırından bulur. darner kullanıyorsanız bu adımı atlayın.
4. Oyunu her zamanki gibi başlatın. Birkaç saniye sonra sol üst köşede *"ScriptHookVI yüklendi · trainer
   menüsü: F4"* satırı görünür. Trainer, oyun dünyasına girdiğinizde çalışır.

`xinput1_4.dll`, `darner.exe`'nin açılışta zaten yüklediği küçük bir vekil dosyadır; her XInput çağrısını
Windows'un kendi `xinput1_4.dll`'ine iletir ve `ScriptHookVI.dll`'i yükler. `winmm.dll` aynı işi larp ve
VIctory Bogdy için yapar: ikisi de exe'lerinin yanına konan `winmm.dll`'i yükler; bu dosya her çağrıyı Windows'un
kendi `winmm.dll`'ine iletir ve `ScriptHookVI.dll`'i oyun klasöründen yükler. Hiçbir oyun dosyası değiştirilmez
ya da üzerine yazılmaz.

## Kaldırma

`<game>\xinput1_4.dll` dosyasını (darner) ya da `larp.exe`'nin (larp) veya `victory-amd.exe`'nin
(VIctory Bogdy) yanındaki `winmm.dll` dosyasını silin. Tek başına bu, her şeyi devre dışı bırakır. Tamamen kaldırmak için
`<game>\ScriptHookVI.dll` dosyasını ve `<game>\mods` klasörünü de silin.

## Başka modları kurmak: `mods\<ModName>\` kuralı

Her mod, `mods` altında **kendi klasöründe** durur:

```
<game>\mods\<ModName>\<ModName>.asi
<game>\mods\<ModName>\(the mod's own settings, logs, data)
```

- Bir mod klasörünün doğrudan içindeki her `.asi` yüklenir.
- **Ortada duran `.asi` dosyaları bilerek reddedilir** — ister oyun klasöründe ister doğrudan `mods\` içinde
  olsun. Log'da `NOT loaded: X.asi lies loose ...` yazar. Böylece her modun dosyaları bir arada kalır ve bir
  modu kaldırmak, klasörünü silmek kadar kolay olur.
- Bir modu silmeden kapatmak için klasörünün adını `_` ile başlayacak şekilde değiştirin (örneğin
  `mods\_NativeTrainerVI`).
- `mods\ScriptHookVI\` hook'un kendisine aittir (ayarlar, log, trace dosyaları, `natives.ini`).

## Trainer (NativeTrainerVI)

<p align="center">
  <img src="images/menu-main.png" width="250" alt="NativeTrainerVI: main menu">
  <img src="images/menu-player.png" width="250" alt="NativeTrainerVI: player page">
  <img src="images/menu-vehicles.png" width="250" alt="NativeTrainerVI: vehicle list">
</p>
<p align="center">
  <img src="images/menu-movement.png" width="250" alt="NativeTrainerVI: movement page">
  <img src="images/menu-weapons.png" width="250" alt="NativeTrainerVI: weapon list">
</p>

| Tuş | İşlev |
| --- | --- |
| `F4` | menüyü aç / kapat |
| `Num8` / `Num2` veya `↑` / `↓` | gezin |
| `Num5` veya `Enter` | seç |
| `Num-`, `Num0` veya `Backspace` | geri |
| `Num4` / `Num6` veya `←` / `→` | değeri değiştir (uçuş hızı) |
| `Num*` | uçuş modunu aç / kapat |
| `PgUp` / `PgDn` | uzun listelerde sayfa yukarı / aşağı (kaydırmak için `↑` / `↓` basılı tut) |

Sayfalar: **Oyuncu** (can bilgisi, canı doldur, canı sürekli dolu tut, ölümsüzlük), **Aranma** (göster,
sıfırla, hiç aranma, +1 yıldız, 5 yıldız), **Işınlanma** (konumu göster / kaydet / kayıtlı konuma dön,
5 metre ileri, 3 metre yukarı), **Yere ışınlan** (7 sabit nokta, 32 adlandırılmış yer), **Dünya** (oyun saatini göster, 00/06/12/18 yap), **Araç çağır** (319 araç, kaydırmalı liste), **Silah ver** (95 silah), **Kayıt** (native bulmak için 1–10 numaralı işaretler, bkz. [geliştirici rehberi](DEVELOPING.md#discovering-new-natives)) ve
**Tanılama** (çekirdek durumu, native eşlemelerini yeniden oku).

0.9 ile gelenler: **Hareket** (serbest hareket / uçuş modu: `W` `A` `S` `D` kameranın yönünde, `Space` yukarı,
`Ctrl` aşağı, `Shift` hızlı, `Alt` yavaş; içinde oturduğun aracı da uçurur), **Oyuncu** sayfasına sınırsız
dayanıklılık ve nefes, sınırsız zırh ve sınırsız mermi eklendi, **Silah ver** sayfasının başında *ışınlanma
silahı* (nişan al, tıkla: nişan aldığın noktaya gidersin) ve *araç silahı* (en son çağırdığın aracı fırlatır)
var, **Araç çağır** seni yeni araca oturtabilir ve **Oyuncu modeli** (deneysel) başka bir ped olarak oynamanı sağlar.

0.10 ile ViceMenu'dan (ViceHook'un trainer'ı) alınanlar — tüm sayfalar beş dilde:

- **Oyuncu:** polis ya da herkes seni görmezden gelir, ragdoll yok, görünmezlik, dondurma, hızlı koşu, süper
  zıplama, suda yürüme, yukarı fırlatma, parayı göster ve para ekle, seçilen aranma seviyesini ayarla, model
  adıyla herhangi bir ped olarak oyna.
- **Silahlar:** patlayıcı mermi, tek atışta öldürme, şarjör değiştirmeden ateş, tüm silahları ver, türe göre
  silahlar.
- **Aracım:** tamir, hasar almama, sürekli tamirli tut, motor gücü, azami hız, zıplama, çevirme, lastikler,
  kapılar, kilitler, farlar, motor, motosikletten düşmeme, görünmezlik, patlatma, en yakın araca bin; boya,
  jantlar ve görünüm, performans parçaları ve bir aracı tüm parçalarıyla saklayan bir **garaj**.
- **Spawn:** arama, favoriler (`Num /`) ve son kullanılanlarla yaklaşık 15.000 araç, ped ve nesne; bir nesne
  düzenleyici (taşı, döndür, düzle, sil) ve dosyalara kaydedilen nesne setleri.
- **Işınlanma:** işaret noktasına (yere inerek), kayıtlı yerlere, 149 görev başlangıcına, diğer karaktere ya
  da ondan, 5 m aşağı.
- **Dünya:** saat, saati dondur, bilgisayar saati, oyun hızı, yerçekimi, hava durumu, yağmur, rüzgâr, trafik
  ve insan yoğunluğu, polis / tren / tekne yok, herkes kaçar, bölgeyi temizle.
- **Hikâye:** açık görevi geç, kendiliğinden başlayan bir görevi beklet.
- **Tuşlar:** her satıra bir kısayol tuşu atanabilir (satırda `Num +`), menü tuşu değiştirilebilir ve gamepad
  menüyü `RB` + d-pad sağ ile açar. Tuşlar `mods\NativeTrainerVI\NativeTrainerVI.ini` içinde saklanır.
- **Görseller:** `mods\NativeTrainerVI\previews\` içinde bir görsel paketi varsa (`vehicles\<model>`,
  `props\<model>`, `weapons\<key>`; `.webp`, `.png` veya `.jpg` olarak, ViceMenu'nun paketinin düzeninde)
  seçili araç, nesne ya da silah menünün yanında gösterilir. Trainer ile hiçbir görsel gelmez.

### Lua modları

Trainer, Lua 5.4 modlarını ViceMenu'nun yaptığı gibi çalıştırır: her biri `main.lua` içeren bir
`mods\NativeTrainerVI\scripts\<name>\` klasörüdür. Trainer'ın **Lua modları** sayfasında listelenirler; bu sayfa
onları oyunu yeniden başlatmadan yeniden de yükleyebilir. Bir mod sayfa, aç/kapa seçeneği, seçim ve kısayol tuşu
ekleyebilir, 6.829 native'in herhangi birini adıyla çağırabilir, spawn yapabilir ve kendi klasöründe dosya okuyup
yazabilir. Her mod kendi sandbox'ında çalışır; sonsuz döngü ya da hata yalnızca o modu kapatır. API'nin tamamı
**[docs/LUA-API.md](LUA-API.md)** içindedir; `scripts\hello\` küçük bir örnektir.

Yukarıdaki görseller oyun olmadan `tools\preview` ile üretilir (oyunun yerine geçen bir pencere ve sahte bir
`ScriptHookVI.dll`); menü böylece her dilde denetlenip görüntülenebilir.

Native'leri henüz bilinmeyen bir öğe *eşlenmedi* olarak gösterilir ve hiçbir şey yapmaz. Menü, oyunun
üzerinde tıklamaları geçiren küçük bir pencerede çizilir; yalnızca oyun penceresi odaktayken görünür.

## Yapılandırma

`<game>\mods\ScriptHookVI\ScriptHookVI.ini` (yoksa varsayılan değerlerle oluşturulur, oyun başlarken okunur):

| Anahtar (`[core]`) | Varsayılan | Anlamı |
| --- | --- | --- |
| `language` | `auto` | Trainer'ın ve `shviLanguage()` kullanan modların dili: `auto` (Windows görüntü dili), `en`, `tr`, `de`, `es`, `ru`. Bunların dışındaki her değerde İngilizceye dönülür. |
| `trace` | `0` | `ScriptHookVI_trace.tsv` ve `ScriptHookVI_events.tsv` dosyalarını yazar (oyunun script'lerinin hangi native'leri hangi argümanlarla çağırdığı). |
| `trace_returns` | `1` | İzlenen her native'in ne döndürdüğünü de kaydeder. |
| `trace_minutes` | `60` | Script tick kurulduktan sonra taramanın ne kadar süre devam edeceği. |
| `tick_native` | `0` | Script tick için hook'lanacak native'in hash'i (hex); `0` = otomatik seç. |
| `min_tick_ms` | `4` | İki script tick arasındaki en küçük aralık, ms cinsinden. |
| `load_asi` | `1` | `0` = hiçbir mod yüklenmez. |

| Anahtar (`[keys]`) | Varsayılan | Anlamı |
| --- | --- | --- |
| `console_key` | `F11` | Native konsolunu açar (çağırmak için bir native'in adını ve argümanlarını yazın). `none` = kapalı. |
| `reload_key` | `none` | Buna izin veren modları yeniden yükler (`ShviHotReload` dışa aktaranlar). |

`<game>\mods\ScriptHookVI\natives.ini`, ortak ad → hash tablosunu tutar (`[natives]`, hex olarak `NAME=HASH`).
Bir modun istediği her adla otomatik olarak doldurulur (`0` = henüz bilinmiyor). Buraya kayıt ekleyebilir ya da
mevcut kayıtları düzeltebilirsiniz; trainer'daki *Tanılama → Native eşlemelerini yeniden oku* dosyayı yeniden okur.

## Sorun giderme

Hook'un yaptığı her şey **`<game>\mods\ScriptHookVI\ScriptHookVI.log`** dosyasına yazılır (boyutu 1 MB'ı
geçince temizlenir). İşe oradan başlayın.

| Belirti | Neye bakmalı |
| --- | --- |
| Hiç log dosyası yok (darner) | `xinput1_4.dll` ve `ScriptHookVI.dll`, `darner.exe` ile aynı klasörde olmalı. |
| Hiç log dosyası yok (VIctory Bogdy) | `winmm.dll`, launcher'ın güncel sürüm klasöründe `victory-amd.exe`'nin yanında olmalı; launcher güncellendikten sonra dosyayı yeni klasöre kopyalayın. |
| VIctory: oyun menüden sonra takılmış gibi | İlk açılışta shader'lar derlenir ve bu dakikalarca sürebilir; sorun hook değildir. |
| Hiç log dosyası yok (larp) | `winmm.dll`, `larp.exe`'nin yanında; `ScriptHookVI.dll` oyun klasöründe olmalı. larp yükleyiciyi gördüyse `logs\play.log` dosyası `mods  winmm.dll: ...` satırıyla başlar. |
| `no game code after 10 minutes` | İşlem oyunu çalıştırmıyor (ya da bu sürümün okuyamadığı bir oyun sürümünü çalıştırıyor). |
| Menüde *"Script tick henüz çalışmıyor"* yazıyor | Oyun dünyasına girene kadar bekleyin. Log'da `tick hook installed on native ...` görünmeli. Sürekli `no tick for 15 s` yazıyorsa, `tick_native` değerini `ScriptHookVI_trace.tsv` içinden her turda çağrılan bir native olarak ayarlayın. |
| Öğelerde *eşlenmedi* yazıyor | Native'leri bu oyun sürümü için bilinmiyor. `natives.ini`'ye bakın. |
| Bir mod yüklenmiyor | Log'da `NOT loaded` ya da `FAILED to load` arayın. Modlar `mods\<ModName>\` içinde olmalı. |
| Bir mod durdu | Log'da `crash: ...` satırları ve `script ... crashed`: o script durduruldu, oyun çalışmaya devam ediyor. Bu satırları modun yapımcısına gönderin. |
| Menü görünmüyor | Overlay yalnızca oyun penceresi öndeyken gösterilir. |

Bir sorun bildirirken `ScriptHookVI.log` dosyasını ekleyin ve hangi oyun sürümünü çalıştırdığınızı belirtin.

## Kaynaktan derleme

Gereksinimler: Windows 10/11 x64 ve *Desktop development with C++* iş yükü kurulu **Visual Studio 2022** ya da
**Build Tools for Visual Studio 2022**.

```bat
git clone https://github.com/nanoeray/ScriptHookVI.git
cd ScriptHookVI
build.bat test
test\run_selftest.bat
```

`build.bat`, Visual Studio'yu `vswhere` ile bulur ya da o an açık olan Developer Prompt'un derleyicisini
kullanır. Çıktı `out\` klasörüne gider: `ScriptHookVI.dll`, `ScriptHookVI.lib`, `xinput1_4.dll`,
`winmm\winmm.dll`, `NativeTrainerVI.asi`, `HelloVI.asi`, `test` ile ayrıca `fake_game.exe` ve `scan_test.exe`.

`test\run_selftest.bat`, çekirdeği `fake_game.exe`'ye yükler — bu, tıpkı oyundakiler gibi oluşturulmuş 2000
handler içeren vekil bir "oyun"dur — ve taramayı, survey'i, tick hook'unu, fiber'ları ve `nativeCall`'ı test
eder (çıkış kodu 0 = başarılı). Hiçbir oyun dosyası gerekmez. Sürüm zip'lerini oluşturmak için:
`tools\package.ps1 -Version vX.Y.Z`.

Her şey statik C çalışma zamanıyla (`/MT`) derlenir — nedenini
[geliştirici rehberinde](DEVELOPING.md#why-mt-is-required) bulabilirsiniz.

Sürekli entegrasyon (CI), her push'u ve pull request'i derler ve self-test'ten geçirir; bir `v*` etiketi push
edildiğinde sürüm zip'leri derlenir ve bir GitHub release yayımlanır.

Depo yapısı:

```
src/          core (ScriptHookVI.dll) and the two loaders (xinput1_4.dll for darner, winmm.dll for larp)
sdk/          the mod SDK: main.h, natives.h (6,829 named natives), nativecaller.h
trainer/      NativeTrainerVI (lang.h and extra.h hold its texts; lua/ is the Lua host)
third_party/  ViceHook (MIT), MinHook (BSD-2), Lua 5.4.7 (MIT), see THIRD-PARTY-NOTICES.md
examples/     HelloVI, a minimal example mod; lua/hello, an example Lua mod
test/         stand-in game and offline scanner test
tools/        packaging script
docs/         translated READMEs, developer guide, release notes
```

## Nasıl çalışır

1. `darner.exe` (bizim) `xinput1_4.dll`'imizi, `larp.exe` / `victory-amd.exe` ise (bizim) `winmm.dll`'imizi
   yükler; ikisi de `ScriptHookVI.dll`'i yükler.
2. Çekirdek, oyunun kodu (`darner-image-*.dll` gibi bir `*-image-*.dll` modülü) belleğe eşlenene kadar bekler ve native handler'larını bulmak
   için onu tarar. Her handler kendi 64 bit hash'ini taşır, bu yüzden hash → handler tablosu doğrudan koddan
   okunur.
3. Bir süre boyunca oyunun script'lerinin hangi native'leri çağırdığını kaydeder (handler girişlerine tek
   seferlik breakpoint'ler) — native'ler bu şekilde tespit edilir — ve her karede çağrılan birini seçer.
4. O native'e küçük bir detour eklenir: **script tick**. Her tick'te kayıtlı mod script'leri, her biri kendi
   fiber'ında olmak üzere, oyunun script iş parçacığında çalışır — ScriptHookV ile aynı model. O native'e
   başka bir hook (örneğin ViceHook) zaten detour eklediyse, ScriptHookVI onun önüne geçer ve çağrıyı ona
   iletir. Modlar her oyun karesinde bir kez, karelerin çoğunda çağıran script iş parçacığında çalışır.
5. Modlar `mods\<ModName>\` içinden yüklenir ve native'leri dışa aktarılan API üzerinden çağırır.

## Emeği geçenler ve sorumluluk reddi

- Alexander Blade'in ScriptHookV'sinden ve
  [ScriptHookVDotNet](https://github.com/scripthookvdotnet/scripthookvdotnet)'ten esinlenilmiştir. İkisinden
  de hiçbir kod kullanılmamıştır.
- ScriptHookVI 0.10'dan beri Ethan Aldrich'in [ViceHook](https://github.com/0x000NULL/vicehook)'undan (MIT)
  kod, onun GTA VI native veritabanını (CC BY 4.0, ScriptHook VI NativeDB'den),
  [MinHook](https://github.com/TsudaKageyu/minhook) (BSD-2) ve [Lua](https://www.lua.org) 5.4.7 (MIT) içerir.
  Bkz. [THIRD-PARTY-NOTICES.md](../THIRD-PARTY-NOTICES.md).
- [MIT Lisansı](../LICENSE) ile lisanslanmıştır.

**ScriptHookVI, resmî olmayan, hayranlar tarafından yapılmış bir projedir.** Rockstar Games, Take-Two
Interactive veya Microsoft ile hiçbir bağlantısı yoktur; bu şirketler tarafından onaylanmamıştır ve
desteklenmemektedir. *Grand Theft Auto* ve *GTA*, sahiplerinin ticari markalarıdır. Bu depo **hiçbir oyun
kodu, oyun verisi veya oyun içeriği (asset) içermez**: hook, ihtiyaç duyduğu şeyleri çalışma anında çalışan
oyunun belleğinden okur. Oyunun yasal yollarla edinilmiş kendi kopyanıza sahip olmanız gerekir. Kullanım
riski size aittir; yazarlar herhangi bir hasar, yasaklanma (ban) veya kayıp kayıt dosyası için hiçbir
sorumluluk kabul etmez.
