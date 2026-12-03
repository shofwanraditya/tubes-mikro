# Snake Game - STM32F411CEU6

Tugas Besar Mata Kuliah Mikroprosesor dan Antarmuka.

Implementasi game Snake menggunakan mikrokontroler STM32F411CEU6 (Black Pill), layar OLED SSD1306 128x64 via komunikasi I2C, empat push button untuk kontrol arah, dan buzzer pasif sebagai indikator suara.

## Komponen yang Digunakan

- Mikrokontroler STM32F411CEU6 (Black Pill)
- OLED LCD SSD1306 0.96" 128x64 (I2C, alamat `0x3C`)
- 4x Push Button (Atas, Bawah, Kiri, Kanan)
- Buzzer Pasif
- Transistor NPN (BC547 / 2N2222A / S8050) + Resistor 1k ohm untuk driver buzzer

## Konfigurasi Pin

| Komponen | Pin Modul | Pin STM32 | Keterangan |
| :--- | :--- | :--- | :--- |
| Tombol Atas | `BTN_UP` | `PB12` | `GPIO_Input`, Internal Pull-up (Aktif LOW ke GND) |
| Tombol Bawah | `BTN_DOWN` | `PB13` | `GPIO_Input`, Internal Pull-up (Aktif LOW ke GND) |
| Tombol Kiri | `BTN_LEFT` | `PB14` | `GPIO_Input`, Internal Pull-up (Aktif LOW ke GND) |
| Tombol Kanan | `BTN_RIGHT` | `PB15` | `GPIO_Input`, Internal Pull-up (Aktif LOW ke GND) |
| OLED SSD1306 | `SCL` | `PB6` | `I2C1_SCL` (Fast Mode 400 kHz) |
| OLED SSD1306 | `SDA` | `PB7` | `I2C1_SDA` (Fast Mode 400 kHz) |
| Buzzer Pasif | `BUZ_PWM` | `PA8` | `GPIO_Output` ke basis transistor via resistor 1k ohm |

*Catatan: Pada skematik KiCad terdapat footprint joystick KY-023, namun pada implementasi rangkaian akhir navigasi sepenuhnya menggunakan 4 push button.*

## Fitur Program

- **Kontrol 4 Arah:** Pembacaan tombol aktif-LOW dengan proteksi agar ular tidak langsung berbalik arah 180 derajat.
- **Tampilan OLED:** Arena grid berukuran 32x13 sel (4x4 piksel per sel) lengkap dengan informasi skor berjalan dan skor tertinggi (*high score*).
- **Kecepatan Bertahap:** Tempo gerak ular meningkat setiap kali memakan umpan.
- **Efek Suara Buzzer:** Menggunakan gelombang kotak berbasis DWT mikrodetik pada pin `PA8` dengan nada berbeda saat ular makan dan saat *Game Over*.

## Struktur File Penting

- `Core/Inc/ssd1306.h` & `Core/Src/ssd1306.c` — Driver layar OLED SSD1306 berbasis STM32 HAL I2C.
- `Core/Src/main.c` — Logika permainan Snake, pembacaan input tombol, dan pembangkit nada buzzer.
- `tubes mikro.ioc` — Konfigurasi pinout dan peripheral STM32CubeMX / STM32CubeIDE.

## Cara Build & Upload

1. Clone repositori ini ke komputer lokal.
2. Buka **STM32CubeIDE**, lalu pilih **File > Open Projects from File System...** dan arahkan ke folder proyek.
3. Tekan `Ctrl + B` untuk kompilasi program.
4. Hubungkan ST-Link V2 ke board Black Pill STM32F411CEU6, lalu klik **Run** untuk mengunggah firmware.
5. Pastikan kabel USB-C terpasang ke Black Pill apabila rangkaian buzzer mengambil suplai dari pin `5V` papan.