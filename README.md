# Hoji Firmware

Arduino firmware for an ESP32 that polls a server written in Go for print jobs over HTTPS every 30 seconds and sends them over UART to a Sunydog EM5820 thermal printer.

![Hoji system diagram highlighting the ESP32 and thermal printer](docs/hoji-firmware-architecture.png)

### Related Repositories

- [hoji](https://github.com/kangsjin/hoji) - Go server that queues print jobs in SQLite.
- [hoji-ui](https://github.com/kangsjin/hoji-ui) - Web app for composing and submitting print jobs.

## Build Setup

1. Install the ESP32 board package by Espressif Systems from the Arduino IDE Boards Manager.
2. Install ArduinoJson from the Library Manager.
3. If `secrets.h` is missing from the repository root, copy `secrets.example.h` to `secrets.h` and enter your Wi-Fi SSID, password, and device token. Keep `secrets.h` local.
4. Open [hoji-firmware.ino](hoji-firmware.ino) from the `hoji-firmware` folder, apply the settings below, and click **Verify**.

## Arduino IDE Settings

| Setting                              | Value                                                           |
| ------------------------------------ | --------------------------------------------------------------- |
| Board                                | ESP32 Dev Module                                                |
| Port                                 | The connected ESP32 port (for example, `/dev/cu.usbserial-110`) |
| Upload Speed                         | 115200                                                          |
| Flash Mode                           | DIO                                                             |
| Flash Frequency                      | 40MHz                                                           |
| Erase All Flash Before Sketch Upload | **Disabled**                                                    |

Set the Serial Monitor to 115200 baud. The printer UART uses GPIO17 for TX and runs at 9600 baud, 8N1.

## German Text Printing

The printer module (`printer.ino` and `printer.h`) handles UART output and document formatting. The sketch keeps Wi-Fi, HTTPS polling, and acknowledgements in `hoji-firmware.ino`.

Send German text as UTF-8. The firmware supports ä, ö, ü, Ä, Ö, Ü, and ß using custom printer glyphs. It preserves line breaks and converts curly apostrophes (’) to straight apostrophes ('). Other non-ASCII characters are skipped.

To check the operational sketch on paper, queue `äöüÄÖÜß`, `ßÜÖÄüöä`, and `Grüße aus Berlin!` in normal, bold, and large text.
