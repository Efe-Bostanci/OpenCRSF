# OpenCRSF v2 kullanım kılavuzu

[English](user-guide.md) · **Türkçe**

Bu kılavuz, OpenCRSF v2.1.0 yazılımını RadioMaster Pocket (EdgeTX) ve
"ileri / fren / geri" çalışan bir araba ESC'si ile kullanmak içindir.

> **İlk denemeyi tekerlekler havadayken yap.** v2 sürüş mantığı bilgisayarda test
> edildi, ancak geri geçiş süreleri ESC'den ESC'ye değişir ve araçta doğrulanmalıdır.

## Kontroller

| Kontrol | Kanal | Görev |
|---|---|---|
| Gaz joystick'i | CH3 | En aşağıda sıfır gaz, yukarı ittikçe hız artar |
| SB (3 konumlu) | CH7 | D / P / R vites |
| SE (basılı tutmalı) | CH8 | Fren |
| Diğer kanallar | CH1, 2, 4, 5, 6 | Servolar; her viteste çalışır |

| Vites | SB konumu | Davranış |
|---|---|---|
| **D** | İleri | Joystick yukarı → araba ileri gider |
| **P** | Orta | Motor joystick'e ve frene tepki vermez, servolar çalışır |
| **R** | Geri | Joystick yukarı → araba geri gider |

## 1. Kumanda ayarı

1. Arabanın modelini seç ve **MDL** tuşuna bas.
2. **PAGE** ile **MIXES** sayfasına gel.
3. **CH3** satırında `Source = Thr`, `Weight = 100`, `Offset = 0` olduğunu kontrol et.
4. **CH7** satırını düzenle: `Source = SB`, `Weight = 100`.
5. **CH8** satırını düzenle: `Source = SE`, `Weight = 100`.
6. Kanal monitöründe değerleri kontrol et:

| İşlem | Beklenen |
|---|---|
| SB ileri / orta / geri | CH7: −100 / 0 / +100 |
| SE bırakılmış / basılı | CH8: −100 / +100 |
| Joystick en aşağıda / yukarıda | CH3: −100 / +100 |

D ile R ters çıkarsa CH7'nin `Weight` değerini `-100` yap.

## 2. Yazılımı yükleme

1. ESC'nin pilini çıkar. Kartı yalnızca USB ile bağla.
2. Arduino IDE'de `firmware/OpenCRSF/OpenCRSF.ino` dosyasını aç.
3. Kart: **ESP32C3 Dev Module**, **USB CDC On Boot: Enabled**.
4. Portu seç ve **Upload**'a bas.

## 3. İlk test (tekerlekler havada)

1. SB'yi **P**'ye, joystick'i en aşağıya al. Kumandayı aç, sonra arabaya güç ver.
2. Durum LED'i sabit yanmalı. P'deyken joystick'i oynat: motor dönmemeli.
3. Joystick'i en aşağı al, SB'yi **D** yap, hafif gaz ver: tekerlekler ileri dönmeli.
4. **SE**'ye basılı tut: tekerlekler durmalı.
5. Joystick'i en aşağı al, SB'yi **R** yap, hafif gaz ver: son ileri gazdan
   en az 1,5 saniye sonra kısa bir fren ve bekleme (yaklaşık 0,4 sn) olur, ardından
   tekerlekler geri dönmeli.
6. **D**'de hafif gaz ver, SE'ye bas, bırak ve 1 saniye içinde yeniden bas: tekerlekler
   geri dönmemeli. Dönerse `BRAKE_REPEAT_MS` değerini 0 yap.
7. **D**'de hafif gaz verirken kumandayı kapat: motor yaklaşık yarım saniyede boşa
   geçmeli. Geçmezse arabayı yere koyma.

## Sürüş

- **Vites değiştirme:** Önce joystick'i en aşağı al. Gaz açıkken vites değiştirirsen
  motor boşta kalır ve joystick en aşağı inene kadar çalışmaz. R'ye geçmeden önce
  arabayı durdur.
- **Geri vites koruması:** R, son ileri gazdan sonra 1,5 saniye boyunca çalışmaz ve geri
  hız yarıya sınırlıdır. Kart hızı ölçemez; süre dolunca araba hâlâ kayıyor olabilir.
- **Fren:** Araba durana kadar SE'yi **basılı tut**. Bıraktıktan sonra 1 saniye hafif
  fren sürer; bu sırada yeniden basarsan tekrar tam fren yapar. 1 saniye geçtikten sonra
  basmak fren yapmaz, çünkü ESC bunu geri vites olarak algılayabilir. Fren, yeniden
  ileri gaz verince tekrar kullanılabilir olur.
- **R'de fren:** SE yalnızca motoru boşa alır, araba serbestçe yavaşlar.
- **P park freni değildir.** Motor boştadır, araba yokuşta kayabilir.
- **Sinyal kaybı:** 0,5 saniye sinyal gelmezse motor boşa alınır, servolar ortalanır.
  Sinyal dönünce sürmek için joystick'i bir kez en aşağı indirmek gerekir.
- **Yazılım donarsa:** Kart yaklaşık 1 saniye sonra kendini yeniden başlatır. Yeniden
  sürmek için joystick'i en aşağı indirmek gerekir.

## Sorun giderme

| Sorun | Çözüm |
|---|---|
| Motor hiç dönmüyor | SB'nin P'de olmadığını, CH7'nin değiştiğini ve joystick'in en aşağıda −100 verdiğini kontrol et |
| Araba D'de geri gidiyor | Önce SB yönünü kontrol et (CH7 `Weight = -100`). Yön doğruysa motorun üç kablosundan ikisini değiştir |
| R'de geri gitmek yerine fren yapıyor | Joystick'i indirip tekrar ver. Sürekli oluyorsa `REVERSE_TAP_MS` ve `REVERSE_NEUTRAL_MS` değerlerini 400 yap |
| R'de hiç geri gitmiyor | ESC'nin geri vitesinin açık olduğunu ESC kılavuzundan kontrol et |
| Fren çok sert | `BRAKE_PULSE_US` değerini 1500'e yaklaştır (örneğin 1200) |
| Fren bırakılınca araba hafifçe frenlemeye devam ediyor | Normaldir, 1 saniye sürer. İstemezsen `BRAKE_REPEAT_MS` değerini 0 yap |
| Geri çok hızlı / yavaş | `REVERSE_FULL_US`: 1500'e yaklaştıkça yavaşlar, 1000'de tam hız olur |
| Alıcı bağlanmıyor (LED yavaş yanıp sönüyor) | Alıcıyı kumandayla yeniden eşleştir (bind); iki tarafın ELRS ana sürümü aynı olmalı |

Ayarların tamamı `firmware/OpenCRSF/config.h` dosyasındadır.
