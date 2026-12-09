Detaylı Proje Tanıtımı:

Bu proje, endüstriyel kalite kontrol süreçlerini simüle etmek amacıyla geliştirilmiş uçtan uca bir donanım-yazılım entegrasyon sistemidir. Bilgisayar kamerasından alınan canlı görüntü Python ve OpenCV kullanılarak HSV renk uzayında işlenir; belirlenen kontrol alanı (ROI) içerisindeki nesneler renk özelliklerine göre Sağlam veya Hatalı olarak sınıflandırılır.
​Tespit edilen ürün bilgisi, 115200 baud hızında UART seri haberleşme protokolü üzerinden STM32G431RB mikrodenetleyicisine iletilir. Mikrodenetleyici tarafında kesme (interrupt) tabanlı mimari ile karşılanan komutlar doğrultusunda kart üzerindeki fiziksel uyarı LED'i (LD2) sürülür ve bilgisayara donanım onayı geri bildirilir. Kapalı çevrim (handshake) mantığıyla çalışan arayüz, STM32'den gelen bu onayın ardından ekranın alt kısmındaki dijital sinyal kulesini (Kırmızı, Sarı, Yeşil) günceller. Tüm üretim kayıtları zaman damgasıyla birlikte doküman tabanlı bir NoSQL (TinyDB) veritabanında saklanır ve kart üzerindeki fiziksel buton (B1) aracılığıyla sistem canlı olarak sıfırlanabilir.



​English Project Description
​
​Detailed Project Overview:

This project is an end-to-end hardware-software integration system designed to simulate automated industrial quality inspection processes. Live video frames captured from a webcam are processed in the HSV color space using Python and OpenCV within a defined Region of Interest (ROI), classifying objects as either Pass (Sağlam) or Fail (Hatalı) based on color thresholds.
​Once classified, the result is transmitted via UART serial communication at 115200 baud to an STM32G431RB microcontroller. Using an interrupt-driven embedded architecture, the STM32 drives the onboard status LED (LD2) and returns an acknowledgment signal to the host computer. Operating on a closed-loop handshake mechanism, the Python interface updates its digital stack-light panel (Red, Yellow, Green) upon receiving hardware confirmation. All inspection records are logged with timestamps into a document-based NoSQL (TinyDB) database, and both live counters and stored records can be reset directly via the microcontroller's onboard user push-button (B1).
