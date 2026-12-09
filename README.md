# Görüntü İşleme ve STM32 Tabanlı Dijital Kalite Ayrıştırma Sistemi

Bu proje; kameradan alınan canlı görüntü üzerinden renk analizi yapan, tespit edilen sonuçlara göre **STM32G431RB** mikrodenetleyicisi ile çift yönlü seri haberleşme kuran, dijital sinyal kulesi arayüzüne sahip ve üretim verilerini **NoSQL (TinyDB)** veritabanında saklayan bir kalite kontrol uygulamasıdır.

## Sistem Mimarisi ve Çalışma Akışı

1. **Görüntü İşleme (OpenCV & NumPy):**
   - Kameradan alınan görüntünün merkezinde belirlenen kontrol alanı (`ROI`) işlenir.
   - Ortam ışığı değişimlerinden etkilenmemek için görüntü `BGR` formatından `HSV` renk uzayına dönüştürülür.
   - Yeşil renkli nesneler **Sağlam (`SAGLAM`)**, kırmızı renkli nesneler **Hatalı (`HATALI`)** olarak sınıflandırılır.
2. **Donanım Kontrolü ve Geri Bildirim (STM32G431RB):**
   - Python tarafı tespit edilen duruma göre `115200 baud` hızında UART üzerinden STM32'ye `G` (Sağlam), `R` (Hatalı) veya `O` (Bekleme) komutlarını gönderir.
   - STM32 kart üzerindeki kullanıcı LED'ini (`LD2`) sürer ve işlemin tamamlandığına dair bilgisayara geri bildirim (`LED:YESIL` / `LED:KIRMIZI`) yollar.
   - Kart üzerindeki mavi kullanıcı butonuna (`B1 / PC13`) basıldığında STM32 bilgisayara `CMD:RESET` komutu göndererek sayaçları ve veritabanını sıfırlar.
3. **Dijital Sinyal Paneli:**
   - STM32'den gelen donanım onayına göre ekranın alt kısmındaki dijital lambalar (Kırmızı, Sarı, Yeşil) güncellenir.
4. **Veri Depolama (NoSQL - TinyDB):**
   - Onaylanan her ürün; ürün numarası, renk, durum, STM32 yanıtı ve zaman damgası bilgileriyle birlikte JSON formatında `veritabani.json` dosyasına kaydedilir ve canlı sayaçlar veritabanından okunur.

## Kullanılan Teknolojiler

- **Donanım:** STMicroelectronics NUCLEO-G431RB
- **Gömülü Yazılım:** C (STM32 HAL Kütüphanesi, STM32CubeMX, STM32CubeIDE)
- **Bilgisayar Yazılımı:** Python 3, OpenCV (`opencv-python`), NumPy, PySerial
- **Veritabanı:** TinyDB (Doküman Tabanlı NoSQL)

## Proje Klasör Yapısı

```text
├── stm32_firmware/
│   └── main.c                   # STM32 mikrodenetleyici kaynak kodu
├── kaliteAyristirmaSistemi.py   # Görüntü işleme, UART ve arayüz kodu
├── requirements.txt             # Python kütüphane bağımlılıkları
├── .gitignore                   # Sanal ortam ve önbellek filtreleri
└── README.md                    # Proje dokümantasyonu