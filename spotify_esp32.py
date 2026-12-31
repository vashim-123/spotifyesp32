import io, time, struct, threading, unicodedata
import serial, spotipy, keyboard, requests
from PIL import Image
from spotipy.oauth2 import SpotifyOAuth
import config

ser = serial.Serial("COM7", 115200, timeout=1)
time.sleep(2)

sp = spotipy.Spotify(auth_manager=SpotifyOAuth(
    client_id=config.CLIENT_ID,
    client_secret=config.CLIENT_SECRET,
    redirect_uri="http://127.0.0.1:8888/callback",
    scope="user-read-playback-state user-modify-playback-state",
    cache_path=r"D:\python programs\python programs\.spotify_cache"
))

def send(msg):
    ser.write((msg + "\n").encode())

def clean(text):
    text = unicodedata.normalize("NFKD", text).encode("ascii", "ignore").decode()
    return text.replace("|", "/").strip() or "?"

def send_art(url):
    data = requests.get(url, timeout=5).content
    img = Image.open(io.BytesIO(data)).convert("RGB").resize((64, 64))
    pixels = [((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3)
              for r, g, b in img.getdata()]
    send("ART")
    ser.write(struct.pack("<4096H", *pixels))
    ser.flush()

def control(action):
    try:
        if action == "prev":
            sp.previous_track()
        elif action == "next":
            sp.next_track()
        else:
            p = sp.current_playback()
            if p and p["is_playing"]:
                sp.pause_playback()
            else:
                sp.start_playback()
    except Exception as e:
        print("Spotify error:", e)

stop = threading.Event()
keyboard.add_hotkey("ctrl+alt+left", control, args=("prev",))
keyboard.add_hotkey("ctrl+alt+p", control, args=("play",))
keyboard.add_hotkey("ctrl+alt+right", control, args=("next",))
keyboard.add_hotkey("ctrl+alt+q", stop.set)

last_track = last_state = last_art = None
print("Running. Ctrl+Alt+Q to quit.")

while not stop.is_set():
    try:
        p = sp.current_playback()
        if p and p.get("item"):
            item = p["item"]
            title = clean(item["name"])
            artist = clean(", ".join(a["name"] for a in item.get("artists", [])))
            state = "PLAYING" if p["is_playing"] else "PAUSED"

            if item["id"] != last_track:
                send(f"TRACK:{title}|{artist}")
                last_track = item["id"]
                images = item.get("album", {}).get("images", [])
                if images and images[-1]["url"] != last_art:
                    send_art(images[-1]["url"])
                    last_art = images[-1]["url"]

            if state != last_state:
                send("STATE:" + state)
                last_state = state

            send(f"TIME:{(p.get('progress_ms') or 0)//1000}|{item['duration_ms']//1000}")
        elif last_state != "WAITING":
            send("TRACK:Not playing|Open Spotify")
            send("STATE:WAITING")
            send("TIME:0|0")
            last_state, last_track = "WAITING", None
    except Exception as e:
        print("Error:", e)
    time.sleep(1)

ser.close()