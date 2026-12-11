# STM32F401RE nRF24L01 OTA Bootloader

**🇹🇷 [Türkçe](#tr) | 🇬🇧 [English](#en)**

---

<a name="tr"></a>
## 🇹🇷 Türkçe

İki STM32F401RE kartı arasında nRF24L01 radyo modülüyle kablosuz (OTA) yazılım güncellemesi. Kartlar arasında hiçbir kablo yok: alıcı karta dokunmadan güncelleniyor. Aktarım yarıda kesilse ya da veri bozulsa bile alıcı kart çalışan bir uygulamasız kalmıyor.

Proje STM32CubeIDE ve STM32 HAL ile geliştirildi. nRF24L01 sürücüsü hazır kütüphane kullanılmadan sıfırdan yazıldı.

### Öne çıkanlar

- **Kendi bootloader'ım:** ST'nin fabrika bootloader'ı yerine sıfırdan yazıldı. Flash bölümlemesi ve uygulamaya atlama (MSP ile reset vektörünü okuyarak) dahil.
- **Kendi nRF24L01 sürücüm:** SPI üzerinden register seviyesinde yazıldı, hazır kütüphane kullanılmadı.
- **Kendi kablosuz aktarım protokolüm:** Sıra numaralı paketler, ACK, zaman aşımı, tekrar gönderme ve iptal mekanizması.
- **Güvenli güncelleme:** Donanım CRC ile iki aşamalı doğrulama. Aktarım kesilse de elektrik gitse de kart çalışan bir uygulamayla açılıyor.
- **Gerçek donanımda test edildi:** İki kart arasında 32 KB yazılım yaklaşık 39 saniyede aktarıldı. Elektrik kesme testleri yapıldı.

### Nasıl çalışır?

- **A kartı (verici)** yeni yazılımı kendi flash'ındaki depo bölgesinde tutar. Kullanıcı butonuna basılınca bu yazılımı nRF24L01 üzerinden B kartına gönderir.
- **B kartı (alıcı)** normal uygulaması çalışırken bir yandan güncelleme gelip gelmediğini dinler. Gelen yazılımı kendi depo bölgesine yazar ve CRC'yi kontrol eder. Yazılım sağlamsa "güncelleme hazır" etiketini yazar ve kendini resetler.
- **B kartının bootloader'ı** açılışta etiketi görür. Depodaki CRC'yi tekrar kontrol eder, yazılımı uygulama alanına kopyalar, kopyayı doğrular ve yeni uygulamaya atlar.

```
 A Kartı                                   B Kartı
┌──────────────┐     nRF24L01 2.4 GHz     ┌──────────────┐
│ Bootloader   │                          │ Bootloader   │
│ Depo (yeni   │  ─── BAŞLA/VERİ/BİTTİ ─▶ │ Etiket       │
│  yazılım)    │  ◀──── ACK / sonuç ───── │ Depo         │
│ TX uygulama  │                          │ RX uygulama  │
└──────────────┘                          └──────────────┘
```

### Tasarım kararları

- **Kablolu çözümden kablosuza:** İlk planda A kartı, B kartının reset pinini GPIO ile sürüp onu UART üzerinden güncelleyecekti. Sahada kartlar arasında kablo olmayacağını düşünerek tamamen kablosuz bir yapıya geçtim. Bu durumda B kartının güncelleme moduna girmesi de kablosuz olmalıydı.
- **Güncellemeyi bootloader değil uygulama alıyor:** B kartı her zaman kendi uygulamasını çalıştırıyor ve güncellemeyi arka planda dinliyor. Böylece güncelleme başlatmak için karta fiziksel olarak dokunmak (butona basmak, resetlemek) gerekmiyor.
- **Önce depoya, sonra uygulamaya:** Gelen veri doğrudan çalışan uygulamanın üstüne yazılmıyor. Önce ayrı bir depo bölgesine alınıp CRC ile doğrulanıyor. Böylece yarım kalan bir aktarım kartı bozamıyor.
- **Etikete ayrı sektör:** Flash yalnızca sektör sektör silinebildiği için "güncelleme hazır" etiketini ayrı bir sektöre koydum. Bunun için B kartının bootloader'ını 32 KB'tan 16 KB'a küçülttüm.
- **ACK payload yerine rol değiştirme:** nRF24L01'in ACK payload özelliği yerine iki kartın TX/RX rollerini değiştirdiği dur-bekle yapısını seçtim. Cevap paketinde beklenen sıra numarası gidiyor. Böylece kayıp ve tekrar eden paketler kolayca ayırt ediliyor.
- **Adım adım geliştirme:** Sistemi tek seferde değil aşama aşama kurdum. Önce 0–99 numaralı paketleri gönderip UART'tan izledim. Sonra sırasıyla flash'a yazma, CRC kontrolü, etiket, bootloader'da kopyalama ve elektrik kesme testleri geldi.

### Flash haritası (STM32F401RE, 512 KB)

| Bölge | Adres | Sektör | Boyut |
|---|---|---|---|
| Bootloader | `0x08000000` | 0 (A: 0–1) | 16 KB (A: 32 KB) |
| Güncelleme etiketi (yalnızca B) | `0x08004000` | 1 | 16 KB |
| Depo | `0x08008000` | 2–3 | 32 KB |
| Uygulama | `0x08010000` | 4+ | kalan alan |

Etiket bölgesinde önce sihirli bir kelime (`0xA5A5A5A5`), hemen arkasında da yazılımın beklenen CRC değeri tutuluyor.

### Aktarım protokolü

Protokol dur-bekle mantığıyla çalışıyor. A kartı her paketten sonra RX moduna geçip B'nin cevabını bekliyor. B kartı cevap vermek için TX moduna geçiyor, cevabı gönderince tekrar dinlemeye dönüyor.

| Paket | Tip baytı | İçerik | B'nin cevabı |
|---|---|---|---|
| BAŞLA | `1` | toplam bayt (32768), paket sayısı (2048), yazılımın CRC'si | 2 baytlık sıra numarası |
| VERİ | `2` | 2 baytlık sıra numarası + 16 bayt veri | beklenen sonraki sıra numarası |
| BİTTİ | `3` | — | 1 bayt: `1` = CRC doğru, `0` = CRC hatalı |

- 32 KB'lık depo bölgesinin tamamı 16 baytlık 2048 paket olarak gönderiliyor.
- B kartı bir paketi yalnızca sıra numarası beklenen numaraysa flash'a yazıyor. ACK kaybolduğu için tekrar gelen paketleri sayıp atlıyor.
- A kartı süre içinde geçerli cevap alamazsa paketi tekrar gönderiyor. Üst üste 10 başarısız denemede aktarımı iptal ediyor.
- Aktarımın ortasında 5 saniye boyunca paket gelmezse B kartı aktarımı bırakıyor.
- Bütünlük kontrolü iki tarafta da STM32'nin donanım CRC birimiyle (`HAL_CRC_Calculate`) yapılıyor.

### Hata durumlarında davranış

- **Aktarım yarıda kesilirse:** Yazılımın tamamı gelip CRC kontrolünden geçmeden B kartındaki eski uygulamaya dokunulmuyor.
- **Depo bozuksa:** Bootloader kopyalamadan önce CRC'yi yeniden hesaplıyor. Değerler uyuşmazsa etiketi siliyor ve eski uygulamayı başlatıyor.
- **Kopyalama sırasında elektrik giderse:** Etiket, ancak kopyalanan uygulama kendi CRC kontrolünden geçtikten sonra siliniyor. Kart tekrar açıldığında bootloader etiketi hâlâ yerinde gördüğü için kopyalamayı baştan yapıyor.

### Proje klasörleri

| Klasör | Kart | Açıklama |
|---|---|---|
| `ortak/` | ikisi de | Ortak kaynaklar: nRF24L01 sürücüsü (`nrf24l01.c/.h`) ve OTA/bootloader fonksiyonları (`bootloader_for_nrf24l01.c/.h`) |
| `tx_bootloader_nrf24l01/` | A | Bootloader, `0x08010000` adresindeki uygulamaya atlar |
| `tx_nrf24l01/` | A | Verici uygulaması. Deponun CRC'sini hesaplar, butona basılınca güncellemeyi başlatır |
| `tx_depo_nrf24l01/` | → B | B kartına gönderilecek örnek yeni yazılım (yanıp sönen LED + OTA alıcısı). `0x08010000` için derlenir, sonra A kartının depo bölgesine yüklenir |
| `RX_nrf24l01_bootloader/` | B | Bootloader: etiketi kontrol eder, depoyu uygulama alanına kopyalar, doğrular ve atlar |
| `rx_nrf24l01_user_application/` | B | Alıcı uygulaması (v1): normal çalışır ve güncellemeyi dinler |
| `rx_nrf24l01_depo/` | B | B kartının depo bölgesi için yer tutucu proje |

Bütün projeler `ortak/` klasörüne göreli yolla (`../ortak`) bağlı. O yüzden klasör yapısını değiştirmeyin.

### Donanım

- 2 × STM32F401RE kartı (NUCLEO-F401RE)
- 2 × nRF24L01 modülü
- Debug mesajları için USART2 (ST-Link sanal COM portu, 115200 baud)

### Pin bağlantıları

| Pin | Görev | Ayar |
|---|---|---|
| PA5 | nRF24L01 SCK | SPI1 |
| PA6 | nRF24L01 MISO | SPI1, pull-up |
| PA7 | nRF24L01 MOSI | SPI1 |
| PA4 | nRF24L01 CSN | GPIO çıkış, başlangıçta High |
| PB3 | nRF24L01 CE | GPIO çıkış, başlangıçta Low |
| PB5 | nRF24L01 IRQ | EXTI (yazılım şu an IRQ yerine durum yazmacını okuyor) |
| PB0 | LED | GPIO çıkış |
| PC13 | Kullanıcı butonu (A kartında güncellemeyi başlatır) | GPIO giriş |
| PA2 / PA3 | USART2 TX / RX | Debug |
| PB4 | Reset_Ping | Açık-drenaj çıkış, OTA akışında kullanılmıyor |

### Saat ve SPI ayarları

- SYSCLK: HSI 16 MHz → PLL (/M 8, ×N 84, /P 2) → **84 MHz**
- APB1: 42 MHz, APB2: 84 MHz
- SPI1: Full-Duplex Master, 8 bit, MSB önce, CPOL Low, CPHA 1. kenar (SPI mod 0), yazılımsal NSS
- SPI hızı: 84 MHz / 64 ≈ **1,31 MHz**
- nRF24L01 RF kanalı: 110 (2,510 GHz)

#### Saat ağacı
![Saat ayarları](images/clock.png)

#### SPI1 ayarları ve pinout
![SPI1 ayarları ve pinout](images/pinout.png)

#### GPIO ve SPI pin ayarları
![GPIO ayarları](images/gpio.png)
![SPI pin ayarları](images/spi_pins.png)

### Derleme ve yükleme

1. STM32CubeIDE'de **File → Import → Existing Projects into Workspace** ile bu klasörü seçin, bütün projeleri içe aktarın.
2. Projelerin hepsini derleyin.
3. **A kartı:** `tx_bootloader_nrf24l01` ve `tx_nrf24l01` projelerini yükleyin. Ardından `tx_depo_nrf24l01` projesinin `.bin` dosyasını STM32CubeProgrammer ile `0x08008000` adresine yazın. Gönderilecek yazılım budur.
4. **B kartı:** `RX_nrf24l01_bootloader` ve `rx_nrf24l01_user_application` projelerini yükleyin.
5. A kartındaki kullanıcı butonuna basın, ilerlemeyi seri terminalden (USART2) takip edin.

### Yapılan testler

- B kartına dokunmadan iki LED yazılımı arasında (v1 → v2) güncelleme yapıldı.
- 32 KB'lık yazılımın aktarımı yaklaşık **39 saniye** sürüyor (≈ 0,8 KB/s).
- Radyo aktarımı sırasında ve bootloader kopyalama yaparken elektrik kesildi. B kartı her seferinde çalışan bir uygulamayla geri açıldı.
- Aşağıdaki terminal çıktısında iki güncelleme görülüyor. İkincisinde aktarım 783. pakette iptal oldu. Butona tekrar basılınca aktarım baştan başladı ve CRC doğrulamasıyla tamamlandı.

![A kartının seri terminal çıktısı](images/terminal.png)

### Geliştirilebilecekler

- **Daha hızlı aktarım:** nRF24L01 bir pakette 32 bayta kadar veri taşıyabiliyor, şu an 16 bayt kullanılıyor. Paket boyutunu büyütmek aktarım süresini kısaltır.
- **Kesme ile çalışma:** IRQ pini bağlı ama sürücü şu an durum yazmacını sürekli okuyor. Bunun yerine EXTI kesmesi kullanılabilir.
- **Değişken yazılım boyutu:** Şu an her seferinde 32 KB'ın tamamı gönderiliyor. Yalnızca yazılımın gerçek boyutu gönderilebilir.
- **Sürüm kontrolü:** Aynı sürümün tekrar yüklenmesini engellemek için etikete sürüm numarası eklenebilir.
- **Güvenlik:** Yazılımın gerçekten A kartından geldiğini doğrulamak için imza ya da şifreleme eklenebilir.

---

<a name="en"></a>
## 🇬🇧 English

Wireless (over-the-air) firmware update between two STM32F401RE boards using nRF24L01 radio modules. The two boards share no wires: the receiver board is updated without being touched. Even if the transfer is interrupted or the data gets corrupted, the receiver is never left without a working application.

Built with STM32CubeIDE and the STM32 HAL. The nRF24L01 driver was written from scratch without a third-party library.

### Highlights

- **Custom bootloader:** Written from scratch instead of using ST's factory bootloader, including flash partitioning and the jump to the application (loading the MSP and reset vector).
- **Custom nRF24L01 driver:** Register-level driver over SPI, no third-party library.
- **Custom wireless transfer protocol:** Sequence-numbered packets, ACKs, timeouts, retransmission and abort handling.
- **Safe update:** Two-stage verification with the hardware CRC unit. The board always boots into a working application, even if the transfer is interrupted or power is lost.
- **Tested on real hardware:** A 32 KB image is transferred between two boards in about 39 seconds. Power-cut tests were performed.

### How it works

- **Board A (transmitter)** keeps the new firmware image in its own flash (staging area). When the user button is pressed, it sends the image to Board B over nRF24L01.
- **Board B (receiver)** listens for an update while its normal application runs. It writes the incoming image to its staging area and checks the CRC. If the image is valid, it writes an "update ready" flag and resets itself.
- **Board B's bootloader** sees the flag at startup. It checks the staging area CRC again, copies the image into the application area, verifies the copy and jumps to the new application.

```
 Board A                                   Board B
┌──────────────┐     nRF24L01 2.4 GHz     ┌──────────────┐
│ Bootloader   │                          │ Bootloader   │
│ Staging (new │  ──── START/DATA/END ──▶ │ Update flag  │
│  firmware)   │  ◀──── ACK / result ──── │ Staging      │
│ TX app       │                          │ RX app       │
└──────────────┘                          └──────────────┘
```

### Design decisions

- **From wired to wireless:** In the first plan, Board A would drive Board B's reset pin through a GPIO and update it over UART. Since the boards would have no cables between them in the field, I moved to a fully wireless design. This meant Board B also had to enter update mode wirelessly.
- **The application receives the update, not the bootloader:** Board B always runs its own application and listens for updates in the background. Starting an update never requires touching the board (pressing a button or resetting it).
- **Staging first, then the application:** Incoming data is never written over the running application. It is first stored in a separate staging area and verified with CRC, so an incomplete transfer cannot brick the board.
- **A separate sector for the flag:** Flash can only be erased sector by sector, so the "update ready" flag lives in its own sector. To make room for it, I shrank Board B's bootloader from 32 KB to 16 KB.
- **Role switching instead of ACK payloads:** Instead of the nRF24L01 ACK payload feature, I chose a stop-and-wait scheme where the boards swap TX/RX roles. The reply carries the next expected sequence number, which makes lost and duplicate packets easy to tell apart.
- **Step-by-step development:** I built the system in stages rather than all at once. First I sent packets 0–99 and watched them over UART. Then came flash writing, the CRC check, the flag, the copy in the bootloader and finally the power-cut tests.

### Flash layout (STM32F401RE, 512 KB)

| Region | Address | Sector | Size |
|---|---|---|---|
| Bootloader | `0x08000000` | 0 (A: 0–1) | 16 KB (A: 32 KB) |
| Update flag (Board B only) | `0x08004000` | 1 | 16 KB |
| Staging area | `0x08008000` | 2–3 | 32 KB |
| Application | `0x08010000` | 4+ | remaining |

The flag region holds a magic word (`0xA5A5A5A5`) followed by the expected CRC of the image.

### Transfer protocol

The protocol works on a stop-and-wait basis. After every packet, Board A switches to RX mode and waits for Board B's answer. Board B switches to TX mode to reply, then goes back to listening.

| Packet | Type byte | Content | Reply from B |
|---|---|---|---|
| START | `1` | total bytes (32768), packet count (2048), image CRC | 2-byte sequence number |
| DATA | `2` | 2-byte sequence number + 16 bytes of data | next expected sequence number |
| END | `3` | — | 1 byte: `1` = CRC OK, `0` = CRC error |

- The whole 32 KB staging area is sent as 2048 packets of 16 bytes.
- Board B writes a packet to flash only if its sequence number is the expected one. Packets repeated because of a lost ACK are counted and skipped.
- If no valid reply arrives in time, Board A resends the packet. After 10 failures in a row it aborts the transfer.
- If no packet arrives for 5 seconds in the middle of a transfer, Board B drops the transfer.
- Both sides check integrity with the STM32 hardware CRC unit (`HAL_CRC_Calculate`).

### Fail-safe behaviour

- **Transfer interrupted:** The old application on Board B is not touched until the full image has arrived and passed the CRC check.
- **Corrupted staging area:** The bootloader recomputes the CRC before copying. On a mismatch it clears the flag and starts the old application.
- **Power lost during the copy:** The flag is cleared only after the copied application passes its own CRC check. On the next power-up the bootloader still sees the flag and repeats the copy.

### Project folders

| Folder | Board | Description |
|---|---|---|
| `ortak/` | both | Shared sources: nRF24L01 driver (`nrf24l01.c/.h`) and OTA/bootloader functions (`bootloader_for_nrf24l01.c/.h`) |
| `tx_bootloader_nrf24l01/` | A | Bootloader, jumps to the application at `0x08010000` |
| `tx_nrf24l01/` | A | Transmitter application. Computes the staging CRC and starts the update with the user button |
| `tx_depo_nrf24l01/` | → B | Example new firmware for Board B (blinking LED + OTA receiver). Built for `0x08010000`, then flashed into Board A's staging area |
| `RX_nrf24l01_bootloader/` | B | Bootloader: checks the flag, copies staging → application, verifies and jumps |
| `rx_nrf24l01_user_application/` | B | Receiver application (v1): runs normally and listens for updates |
| `rx_nrf24l01_depo/` | B | Placeholder project for Board B's staging region |

All projects link to `ortak/` through a relative path (`../ortak`), so do not change the folder structure.

### Hardware

- 2 × STM32F401RE boards (NUCLEO-F401RE)
- 2 × nRF24L01 modules
- USART2 for debug messages (ST-Link virtual COM port, 115200 baud)

### Pin connections

| Pin | Function | Configuration |
|---|---|---|
| PA5 | nRF24L01 SCK | SPI1 |
| PA6 | nRF24L01 MISO | SPI1, pull-up |
| PA7 | nRF24L01 MOSI | SPI1 |
| PA4 | nRF24L01 CSN | GPIO output, initial High |
| PB3 | nRF24L01 CE | GPIO output, initial Low |
| PB5 | nRF24L01 IRQ | EXTI (the software currently polls the status register instead of using the IRQ) |
| PB0 | LED | GPIO output |
| PC13 | User button (starts the update on Board A) | GPIO input |
| PA2 / PA3 | USART2 TX / RX | Debug |
| PB4 | Reset_Ping | Open-drain output, not used in the OTA flow |

### Clock and SPI settings

- SYSCLK: HSI 16 MHz → PLL (/M 8, ×N 84, /P 2) → **84 MHz**
- APB1: 42 MHz, APB2: 84 MHz
- SPI1: Full-Duplex Master, 8-bit, MSB first, CPOL Low, CPHA 1st edge (SPI mode 0), software NSS
- SPI speed: 84 MHz / 64 ≈ **1.31 MHz**
- nRF24L01 RF channel: 110 (2.510 GHz)

#### Clock tree
![Clock configuration](images/clock.png)

#### SPI1 configuration and pinout
![SPI1 configuration and pinout](images/pinout.png)

#### GPIO and SPI pin configuration
![GPIO configuration](images/gpio.png)
![SPI pin configuration](images/spi_pins.png)

### Building and flashing

1. In STM32CubeIDE, use **File → Import → Existing Projects into Workspace**, select this folder and import all projects.
2. Build every project.
3. **Board A:** Flash `tx_bootloader_nrf24l01` and `tx_nrf24l01`. Then write the `.bin` of `tx_depo_nrf24l01` to `0x08008000` with STM32CubeProgrammer. This is the firmware that will be sent.
4. **Board B:** Flash `RX_nrf24l01_bootloader` and `rx_nrf24l01_user_application`.
5. Press the user button on Board A and follow the progress on the serial terminal (USART2).

### Tested

- Board B was updated between two LED firmwares (v1 → v2) without being touched.
- Transferring the 32 KB image takes about **39 seconds** (≈ 0.8 KB/s).
- Power was cut during the radio transfer and during the bootloader copy. Board B came back with a working application every time.
- The terminal output below shows two updates. In the second one the transfer was aborted at packet 783. Pressing the button again restarted the transfer, which then completed with a successful CRC check.

![Serial terminal output of Board A](images/terminal.png)

### Possible improvements

- **Faster transfer:** The nRF24L01 can carry up to 32 bytes per packet, and only 16 are used now. Larger packets would shorten the transfer time.
- **Interrupt-driven operation:** The IRQ pin is wired, but the driver currently polls the status register. An EXTI interrupt could be used instead.
- **Variable image size:** The full 32 KB is sent every time. Only the actual size of the firmware could be sent.
- **Version check:** A version number in the flag would prevent reinstalling the same firmware.
- **Security:** A signature or encryption could prove that the firmware really comes from Board A.
