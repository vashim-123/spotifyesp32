# ESP32 Spotify Display

Shows the current Spotify song and album art on a 1.8" ST7735 screen using an ESP32.

## Setup
1. `py -m pip install spotipy pyserial keyboard pillow requests`
2. Create `config.py` with `CLIENT_ID` and `CLIENT_SECRET`
3. Upload `spotify_display.ino` to the ESP32
4. Run `py spotify_esp32.py`

## Controls
- Ctrl+Alt+P: Play/Pause
- Ctrl+Alt+Left/Right: Previous/Next
- Ctrl+Alt+Q: Quit

## Wiring (ST7735 → ESP32)

| Display pin | ESP32 pin |
|-------------|-----------|
| VCC         | 3V3       |
| GND         | GND       |
| CS          | GPIO 5    |
| RESET       | GPIO 4    |
| A0 / DC     | GPIO 2    |
| SDA / MOSI  | GPIO 23   |
| SCK         | GPIO 18   |
| LED / BL    | 3V3       |
