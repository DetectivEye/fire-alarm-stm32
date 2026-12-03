# Yangın Algılama ve Alarm Kontrol Sistemi (STM32)

![Host simulation test](https://github.com/DetectivEye/fire-alarm-stm32/actions/workflows/host-test.yml/badge.svg)

STM32F401RE (NUCLEO-F401RE) üzerinde, duman ve sıcaklık sensörlerinden ADC ile alınan verileri değerlendirerek **Normal / Alarm / Hata (Fault)** durumlarını belirleyen, STM32 HAL ile C dilinde yazılmış gömülü yazılım.

Donanım zorunlu olmadığı için sensör verileri bir **test senaryosu** ile simüle edilir. Aynı kaynak kodlar PC üzerinde de derlenip senaryo otomatik olarak doğrulanır (GitHub Actions).

---

## 1. Gereksinimler ve karşılandıkları yer

| Gereksinim | Uygulama | Dosya |
|---|---|---|
| Duman ve sıcaklık verilerinin ADC ile okunması | ADC1, 2 kanal (IN0, IN1), Scan + Continuous, DMA circular | `sensor.c`, `adc.c` |
| Verilerin timer ile her 1 sn'de güncellenmesi | TIM2, 1 Hz update kesmesi | `main.c`, `tim.c` |
| Eşik değerlerine göre değerlendirme | Eşikler tek dosyada toplandı | `config.h`, `alarm.c` |
| Normal / Alarm / Fault durumları | Durum makinesi | `alarm.c` |
| Yanlış alarm önleme: art arda 3 ölçüm | Her sensör için ayrı ardışık aşım sayacı | `alarm.c` |
| Alarmda LED ve buzzer (GPIO) | PA5 LED, PB0 buzzer | `app.c` |
| Kopuk / geçersiz sensör → Fault | ADC uç değer kontrolü + fiziksel sınır kontrolü | `sensor.c` |
| Sensör değerleri ve durumun UART'tan gönderilmesi | USART2, 115200 8N1, her saniye bir satır | `report.c` |
| Alarmın harici butonla sıfırlanması | PC13, EXTI falling edge | `main.c`, `alarm.c` |
| Koşul sürerken alarmda kalma | Alarm mandallanır, koşul sürerken reset reddedilir | `alarm.c` |

---

## 2. Donanım ve pin atamaları

Hedef kart: **NUCLEO-F401RE** (STM32F401RET6, Cortex-M4, 84 MHz)

| Pin | Görev | Ayar |
|---|---|---|
| PA0 | Duman sensörü (`SMOKE_SENSOR`) | ADC1_IN0 |
| PA1 | Sıcaklık sensörü (`TEMP_SENSOR`) | ADC1_IN1 |
| PA5 | Alarm LED'i (`LED_ALARM`), karttaki LD2 | GPIO Output, push-pull |
| PB0 | Buzzer (`BUZZER`) | GPIO Output, push-pull |
| PC13 | Reset butonu (`BTN_RESET`), karttaki B1 | GPIO EXTI13, falling edge |
| PA2 / PA3 | USART2 TX / RX | ST-LINK sanal COM portu |

**Donanım notları:**
- Buzzer olarak **aktif buzzer** varsayılmıştır (GPIO ile aç/kapa). Akımı GPIO sınırını (~20 mA) aşabileceği için bir NPN transistör üzerinden sürülmelidir.
- Sıcaklık sensörü olarak **LM35** tipi analog sensör varsayılmıştır (10 mV/°C).
- Açık devre tespitinin çalışması için sensör hatları **pull-down** direnci ile GND'ye çekilmelidir. Kablo koptuğunda hat 0 V'a düşer.
- B1 butonunda kart üzerinde harici pull-up bulunduğu için dahili pull-up kullanılmamıştır. Basıldığında hat 0'a düşer (falling edge).

---

## 3. Çevre birimi konfigürasyonu

**Saat:** HSI → PLL, SYSCLK = HCLK = **84 MHz**, APB1 = 42 MHz (timer saati 84 MHz), APB2 = 84 MHz

**ADC1**
- 12 bit, sağa hizalı, ADC saati PCLK2/4 = 21 MHz
- Scan: Enabled, Continuous: Enabled, DMA Continuous Requests: Enabled
- Rank 1 = Channel 0 (duman), Rank 2 = Channel 1 (sıcaklık), örnekleme süresi 84 cycle
- **DMA2 Stream 0**, Circular, Half Word. `adc_buf[2]` dizisi arka planda sürekli güncellenir, CPU sadece okur.

**TIM2**
- Prescaler = 8399, Period = 9999 → 84 MHz / 8400 / 10000 = **1 Hz**
- Update kesmesi açık. Kesme sadece bir bayrak kaldırır, iş ana döngüde yapılır.

**GPIO / EXTI**
- PA5, PB0: Output push-pull, başlangıç değeri Low
- PC13: EXTI line 13, falling edge, NVIC `EXTI15_10_IRQn` açık

**USART2**
- Asynchronous, 115200 baud, 8 bit, parity yok, 1 stop bit

---

## 4. Yazılım mimarisi

```
Core/
├── Inc/
│   ├── config.h      Tüm eşikler ve sabitler (tek yerden değiştirilir)
│   ├── app.h         Uygulama akışı
│   ├── sensor.h      Sensör verisi yapısı
│   ├── alarm.h       Durum ve reset sonucu enum'ları
│   ├── report.h      UART raporlama
│   └── sim.h         Simülasyon arayüzü
└── Src/
    ├── main.c        CubeMX başlatmaları + kesme callback'leri + ana döngü
    ├── app.c         Her saniyelik akış, LED/buzzer sürme
    ├── sensor.c      ADC → mV → °C / %, arıza kontrolü
    ├── alarm.c       Durum makinesi, ardışık aşım sayacı, mandallama, reset
    ├── report.c      UART satırları (snprintf + HAL_UART_Transmit)
    └── sim.c         Test senaryosu tablosu
test/                 PC üzerinde derlenen simülasyon testi (HAL mock'ları ile)
```

**Akış (flag + super loop):**

```
TIM2 kesmesi (1 Hz)  ──►  tick_1s = true
EXTI13 (buton)       ──►  reset_pressed = true

while (1):
    if tick_1s:
        App_Tick(reset_pressed)
            1. Sensor_Update    ham değer → °C / % → arıza kontrolü
            2. Alarm_Update     sayaçlar → mandal → durum
            3. Reset isteği     Alarm_RequestReset
            4. Outputs_Update   LED / buzzer
            5. Report_Status    UART satırı
```

Kesme fonksiyonları yalnızca bayrak kaldırır. Bloklayan UART gönderimi ve diğer işler ana döngüde yapılır.

---

## 5. Çalışma mantığı

### 5.1 Eşik değerleri (`config.h`)

| Parametre | Değer | Gerekçe |
|---|---|---|
| Sıcaklık alarm eşiği | **> 57.0 °C** | EN 54-5 A1 sınıfı ısı dedektörlerinin tepki aralığına (54–65 °C) yakın |
| Duman alarm eşiği | **> %40** | ADC değeri 0–100 % yoğunluğa ölçeklenir. Gerçek sensörde kalibre edilmelidir. |
| Onay sayısı | **3 ardışık ölçüm** | Gereksinim |
| Arıza bölgesi (ADC) | **< 50** veya **> 4045** | Sağlam bir sensör uç değerlere inmez (açık devre / kısa devre) |
| Sıcaklık geçerlilik sınırı | **> 150.0 °C** → geçersiz | LM35'in ölçüm üst sınırı |

Sıcaklık float yerine **10 ile çarpılmış tam sayı** olarak tutulur (570 = 57.0 °C). Bu sayede newlib-nano'da `printf` ile float sorunu yaşanmaz ve işlemler tam sayı ile yapılır. ADC dönüşümlerinde tam sayı bölmesi en yakın değere yuvarlanır.

### 5.2 Durumlar ve öncelik

| Durum | Koşul | LED | Buzzer |
|---|---|---|---|
| **ALARM** | Bir sensör eşiği art arda 3 ölçümde aştı (mandallı) | Sürekli yanık | Açık |
| **FAULT** | Bir sensörde kopukluk / kısa devre / geçersiz veri | Yanıp söner (1 sn) | Kapalı |
| **NORMAL** | Diğer durumlar | Kapalı | Kapalı |

**Öncelik: ALARM > FAULT > NORMAL.** Bir sensörün arızalı olması, diğer sensörün algıladığı gerçek bir yangını gizlememelidir.

### 5.3 Yanlış alarm önleme

Her sensör için ayrı bir ardışık aşım sayacı tutulur. Eşik aşılırsa sayaç artar, aşılmazsa **sıfırlanır**. Sayaç 3'e ulaştığında alarm oluşur. Sayaçların ayrı olması, iki farklı sensörün dönüşümlü aşımlarının yanlışlıkla toplanmasını engeller.

**Arızalı sensörün değeri aşım sayılmaz.** Örneğin kısa devre olmuş bir duman sensörü 4095 (%100) okur. Bu değer FAULT olarak raporlanır, yangın alarmı tetiklemez.

### 5.4 Mandallama ve reset

- Alarm oluştuğunda **mandallanır**. Değerler normale dönse bile sistem alarmda kalır. Sistemin denetimsiz olduğu bir sırada yaşanan olayın gözden kaçmaması için böyle tasarlandı.
- Reset butonuna basıldığında:
  - Sensörlerden biri hâlâ eşiğin üstündeyse → **reddedilir**, alarm devam eder.
  - Koşullar normalse → **kabul edilir**, sayaçlar sıfırlanır, sistem NORMAL'e (arıza varsa FAULT'a) döner.
- **FAULT mandallanmaz.** Sensör düzeldiğinde kendiliğinden temizlenir.
- **Buton zıplaması (debounce):** Kesme yalnızca bir bayrak kaldırır, bayrak da saniyede bir kez okunup sıfırlanır. Mekanik zıplamanın ürettiği çoklu kesmeler tek bir reset isteği olarak işlenir.

---

## 6. Simülasyon ve test

### 6.1 Simülasyon modu

`config.h` içindeki `SIMULATION_MODE` ile seçilir:
- `1`: Sensör değerleri ve buton basışları `sim.c` içindeki senaryo tablosundan gelir (varsayılan).
- `0`: Gerçek ADC değerleri (DMA tamponu) ve gerçek buton kullanılır.

Senaryonun her adımı bir gereksinimi test eder:

| Zaman | Senaryo | Beklenen |
|---|---|---|
| t = 0–4 s | Normal (25 °C, %10) | NORMAL |
| t = 5 s | Tek seferlik 62 °C sıçraması | NORMAL (filtrelendi) |
| t = 8–10 s | Sürekli 65 °C | 3. ölçümde ALARM |
| t = 11 s | Sıcaklık yüksekken reset | Reddedildi, ALARM |
| t = 13–15 s | Sıcaklık normale döndü | ALARM (mandallı) |
| t = 16 s | Normal koşullarda reset | Kabul edildi, NORMAL |
| t = 18–21 s | Duman sensörü kopuk | FAULT |
| t = 22 s | Sensör geri geldi | NORMAL |
| t = 25–27 s | Duman %55 | 3. ölçümde ALARM |
| t = 29 s | Duman temizlendi + reset | NORMAL |

### 6.2 Kartta çalıştırma

1. Projeyi STM32CubeIDE ile açın, derleyip NUCLEO-F401RE'ye yükleyin.
2. ST-LINK sanal COM portuna **115200 8N1** ile bir terminal bağlayın.

### 6.3 PC üzerinde test

`test/` klasörü, firmware modüllerini (`app`, `sensor`, `alarm`, `report`, `sim`) STM32 HAL'ın küçük bir taklidi (mock) ile PC'de derler. Senaryoyu çalıştırır ve her saniyedeki durumu beklenen durumla karşılaştırır:

```bash
make -C test run
```

Aynı test her push'ta **GitHub Actions** ile otomatik çalışır (yukarıdaki rozet).

### 6.4 Örnek UART çıktısı

```
=== Fire Detection & Alarm System (STM32F401) ===
Mode: SIMULATION
Thresholds: TEMP > 57.0C, SMOKE > 40%, confirm = 3 samples

[t=  5s] SIM: Single temperature spike (must be filtered)
[t=  5s] SMOKE=10%    TEMP=62.0C   STATE=NORMAL LED=OFF BUZ=OFF
[t=  6s] SIM: Back to normal
[t=  6s] SMOKE=10%    TEMP=25.0C   STATE=NORMAL LED=OFF BUZ=OFF
[t=  7s] SMOKE=10%    TEMP=25.0C   STATE=NORMAL LED=OFF BUZ=OFF
[t=  8s] SIM: Sustained high temperature (ALARM on 3rd sample)
[t=  8s] SMOKE=10%    TEMP=65.0C   STATE=NORMAL LED=OFF BUZ=OFF
[t=  9s] SMOKE=10%    TEMP=65.0C   STATE=NORMAL LED=OFF BUZ=OFF
[t= 10s] SMOKE=10%    TEMP=65.0C   STATE=ALARM  LED=ON  BUZ=ON
[t= 11s] SIM: Reset while still hot (must be rejected)
[t= 11s] RESET: rejected (alarm condition still active)
[t= 11s] SMOKE=10%    TEMP=65.0C   STATE=ALARM  LED=ON  BUZ=ON
[t= 12s] SMOKE=10%    TEMP=65.0C   STATE=ALARM  LED=ON  BUZ=ON
[t= 13s] SIM: Temperature normal, alarm must stay latched
[t= 13s] SMOKE=10%    TEMP=25.0C   STATE=ALARM  LED=ON  BUZ=ON
[t= 14s] SMOKE=10%    TEMP=25.0C   STATE=ALARM  LED=ON  BUZ=ON
[t= 15s] SMOKE=10%    TEMP=25.0C   STATE=ALARM  LED=ON  BUZ=ON
[t= 16s] SIM: Reset with normal conditions (must be accepted)
[t= 16s] RESET: accepted
[t= 16s] SMOKE=10%    TEMP=25.0C   STATE=NORMAL LED=OFF BUZ=OFF
[t= 17s] SMOKE=10%    TEMP=25.0C   STATE=NORMAL LED=OFF BUZ=OFF
[t= 18s] SIM: Smoke sensor disconnected (FAULT)
[t= 18s] SMOKE=FAULT  TEMP=25.0C   STATE=FAULT  LED=ON  BUZ=OFF
[t= 19s] SMOKE=FAULT  TEMP=25.0C   STATE=FAULT  LED=OFF BUZ=OFF
...
==== 32/32 seconds OK -> TEST PASSED ====
```

---

## 7. Sınırlamalar ve geliştirme önerileri

- **Kalibrasyon:** Duman yüzdesi doğrusal bir ölçeklemedir. Gerçek sensörde temiz hava referansı ve kalibrasyon eğrisi gerekir.
- **Watchdog:** Sahada kullanım için IWDG eklenmeli, ana döngü takılırsa sistem yeniden başlamalıdır.
- **Bloklamayan UART:** `HAL_UART_Transmit` satır başına birkaç ms bekler. Daha yoğun loglama için UART DMA veya halka tampon kullanılabilir.
- **Arıza onayı:** Fault anlık değerlendirilir. Gürültülü hatlarda arıza için de ardışık ölçüm onayı eklenebilir.
- **Olay kaydı:** Alarm ve arıza olayları zaman damgasıyla flash'a kaydedilebilir.
