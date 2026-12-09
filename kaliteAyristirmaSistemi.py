import time
from datetime import datetime
import cv2
import numpy as np
import serial
from tinydb import TinyDB, Query

# Ayarlar
SERIAL_PORT = "COM4"
BAUD_RATE = 115200
BEKLEME_SURESI = 2.5

db = TinyDB("veritabani.json", indent=4, encoding="utf-8")
Urun = Query()

try:
    ser = serial.Serial(SERIAL_PORT, BAUD_RATE, timeout=0.15)
    time.sleep(2)
    ser.reset_input_buffer()
    print(f"STM32 baglantisi aktif ({SERIAL_PORT})")
except Exception as e:
    print(f"STM32 bagli degil ({e}). Simulasyon modunda calisiyor.")
    ser = None

cap = cv2.VideoCapture(0)
son_tespit = 0
aktif_durum = "BEKLEME"


def sayilari_getir():
    return (
        db.count(Urun.durum == "SAGLAM"),
        db.count(Urun.durum == "HATALI"),
    )


# Baslangicta bir kez veritabanindan oku (her karede disk okumasini onler)
saglam_sayi, hatali_sayi = sayilari_getir()


def kayit_ekle(renk, durum, yanit):
    global saglam_sayi, hatali_sayi
    db.insert({
        "urun_no": len(db) + 1,
        "renk": renk,
        "durum": durum,
        "stm32_yanit": yanit,
        "tarih": datetime.now().strftime("%Y-%m-%d %H:%M:%S")
    })
    saglam_sayi, hatali_sayi = sayilari_getir()


def komut_gonder(cmd):
    if ser and ser.is_open:
        ser.reset_input_buffer()
        ser.write(cmd)
        gelen = ser.readline().decode("utf-8", errors="ignore").strip()
        return gelen if gelen else "YANIT_YOK"
    if cmd == b"G":
        return "LED:YESIL"
    if cmd == b"R":
        return "LED:KIRMIZI"
    return "LED:BEKLEME"


def alt_panel_ciz(frame, durum, saglam, hatali, bagli):
    _, w, _ = frame.shape
    panel = np.full((150, w, 3), (25, 25, 30), dtype=np.uint8)
    cv2.line(panel, (0, 0), (w, 0), (100, 100, 110), 2)

    x_k = int(w * 0.18)
    x_s = int(w * 0.42)
    x_y = int(w * 0.66)
    y_m = 65
    r = 34

    # Kirmizi lamba
    renk_k = (0, 0, 255) if durum == "KIRMIZI" else (35, 35, 65)
    cv2.circle(panel, (x_k, y_m), r, renk_k, -1)
    cv2.circle(panel, (x_k, y_m), r, (200, 200, 200), 2)
    cv2.putText(panel, "HATALI", (x_k - 34, 125), cv2.FONT_HERSHEY_SIMPLEX, 0.55, (220, 220, 220), 2)

    # Sari lamba
    renk_s = (0, 220, 255) if durum == "BEKLEME" else (35, 60, 65)
    cv2.circle(panel, (x_s, y_m), r, renk_s, -1)
    cv2.circle(panel, (x_s, y_m), r, (200, 200, 200), 2)
    cv2.putText(panel, "BEKLEME", (x_s - 40, 125), cv2.FONT_HERSHEY_SIMPLEX, 0.55, (220, 220, 220), 2)

    # Yesil lamba
    renk_y = (0, 255, 0) if durum == "YESIL" else (35, 65, 35)
    cv2.circle(panel, (x_y, y_m), r, renk_y, -1)
    cv2.circle(panel, (x_y, y_m), r, (200, 200, 200), 2)
    cv2.putText(panel, "SAGLAM", (x_y - 36, 125), cv2.FONT_HERSHEY_SIMPLEX, 0.55, (220, 220, 220), 2)

    # Sag taraf sayaclar
    x_info = int(w * 0.77)
    cv2.line(panel, (x_info - 15, 15), (x_info - 15, 135), (80, 80, 90), 1)
    cv2.putText(panel, f"SAGLAM: {saglam}", (x_info, 45), cv2.FONT_HERSHEY_SIMPLEX, 0.6, (0, 255, 0), 2)
    cv2.putText(panel, f"HATALI: {hatali}", (x_info, 80), cv2.FONT_HERSHEY_SIMPLEX, 0.6, (0, 0, 255), 2)

    durum_txt = "STM32: AKTIF" if bagli else "STM32: SIMULASYON"
    durum_renk = (0, 255, 180) if bagli else (0, 180, 255)
    cv2.putText(panel, durum_txt, (x_info, 118), cv2.FONT_HERSHEY_SIMPLEX, 0.45, durum_renk, 1)

    return np.vstack((frame, panel))


while True:
    ret, frame = cap.read()
    if not ret:
        break

    frame = cv2.flip(frame, 1)
    h, w, _ = frame.shape

    # Orta kontrol alani (ROI)
    roi_boyut = 240
    rx1 = (w - roi_boyut) // 2
    ry1 = (h - roi_boyut) // 2
    rx2 = rx1 + roi_boyut
    ry2 = ry1 + roi_boyut

    cv2.rectangle(frame, (rx1, ry1), (rx2, ry2), (255, 220, 0), 2)
    cv2.putText(frame, "URUN KONTROL ALANI", (rx1 + 18, ry1 - 10),
                cv2.FONT_HERSHEY_SIMPLEX, 0.55, (255, 220, 0), 2)

    # STM32 mavi buton reset kontrolu
    if ser and ser.in_waiting > 0:
        msg = ser.readline().decode("utf-8", errors="ignore").strip()
        if msg == "CMD:RESET":
            db.truncate()
            saglam_sayi, hatali_sayi = 0, 0
            aktif_durum = "BEKLEME"
            print("Veritabani ve sayaclar sifirlandi.")

    simdi = time.time()

    if aktif_durum != "BEKLEME" and (simdi - son_tespit) > BEKLEME_SURESI:
        aktif_durum = "BEKLEME"
        komut_gonder(b"O")

    roi = frame[ry1:ry2, rx1:rx2]
    blur = cv2.GaussianBlur(roi, (7, 7), 0)
    hsv = cv2.cvtColor(blur, cv2.COLOR_BGR2HSV)

    # Yesil renk maskesi
    maske_yesil = cv2.inRange(hsv, np.array([35, 55, 50]), np.array([90, 255, 255]))

    # Kirmizi renk maskesi (Ten rengini dislar, kirmiziyi kolay yakalar)
    maske_kirmizi = (
        cv2.inRange(hsv, np.array([0, 135, 65]), np.array([5, 255, 255])) |
        cv2.inRange(hsv, np.array([170, 135, 65]), np.array([180, 255, 255]))
    )

    kernel = np.ones((5, 5), np.uint8)
    maske_yesil = cv2.morphologyEx(maske_yesil, cv2.MORPH_OPEN, kernel)
    maske_kirmizi = cv2.morphologyEx(maske_kirmizi, cv2.MORPH_OPEN, kernel)

    bulundu = False

    kontur_y, _ = cv2.findContours(maske_yesil, cv2.RETR_EXTERNAL, cv2.CHAIN_APPROX_SIMPLE)
    if kontur_y:
        en_buyuk = max(kontur_y, key=cv2.contourArea)
        if cv2.contourArea(en_buyuk) > 2000:
            x, y, wb, hb = cv2.boundingRect(en_buyuk)
            cv2.rectangle(frame, (rx1 + x, ry1 + y), (rx1 + x + wb, ry1 + y + hb), (0, 255, 0), 3)
            if (simdi - son_tespit) > BEKLEME_SURESI:
                yanit = komut_gonder(b"G")
                if "YESIL" in yanit or "YANIT_YOK" in yanit:
                    aktif_durum = "YESIL"
                kayit_ekle("Yesil", "SAGLAM", yanit)
                son_tespit = simdi
                bulundu = True

    if not bulundu:
        kontur_k, _ = cv2.findContours(maske_kirmizi, cv2.RETR_EXTERNAL, cv2.CHAIN_APPROX_SIMPLE)
        if kontur_k:
            en_buyuk = max(kontur_k, key=cv2.contourArea)
            if cv2.contourArea(en_buyuk) > 2000:
                x, y, wb, hb = cv2.boundingRect(en_buyuk)
                cv2.rectangle(frame, (rx1 + x, ry1 + y), (rx1 + x + wb, ry1 + y + hb), (0, 0, 255), 3)
                if (simdi - son_tespit) > BEKLEME_SURESI:
                    yanit = komut_gonder(b"R")
                    if "KIRMIZI" in yanit or "YANIT_YOK" in yanit:
                        aktif_durum = "KIRMIZI"
                    kayit_ekle("Kirmizi", "HATALI", yanit)
                    son_tespit = simdi

    bagli_durum = bool(ser and ser.is_open)
    ekran = alt_panel_ciz(frame, aktif_durum, saglam_sayi, hatali_sayi, bagli_durum)

    cv2.imshow("Kalite Ayristirma Sistemi", ekran)
    if cv2.waitKey(1) & 0xFF == ord("q"):
        break

cap.release()
cv2.destroyAllWindows()
if ser and ser.is_open:
    ser.close()