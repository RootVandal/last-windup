import os
import subprocess
import wave

import numpy as np

RATE = 44100
HERE = os.path.dirname(os.path.abspath(__file__))
RAW = os.path.join(HERE, "..", "RawAssets")
OUT = os.path.join(RAW, "audio")

PACKS = {
    "impact": os.path.join(RAW, "kenney", "impact-sounds", "Audio"),
    "rpg": os.path.join(RAW, "kenney", "rpg-audio", "Audio"),
    "ui": os.path.join(RAW, "kenney", "interface-sounds", "Audio"),
    "box": os.path.join(RAW, "oga_musicbox"),
}

BELL = ("impact", "impactBell_heavy_000")
SNOW = "footstep_snow_00%d"

SOUNDS = {
    "Shot": [("impact", "impactWood_heavy_000", 0.0, 1.0, 1.0), ("rpg", "metalClick", 0.0, 1.25, 0.55),
             ("impact", "impactPunch_medium_001", 0.0, 0.8, 0.5)],
    "Hit": [("impact", "impactSoft_medium_001", 0.0, 1.0, 1.0), ("impact", SNOW % 1, 0.0, 1.25, 0.6)],
    "Kill": [("impact", "impactSoft_heavy_000", 0.0, 0.8, 1.0), ("impact", SNOW % 2, 0.05, 0.7, 0.8),
             ("impact", SNOW % 4, 0.22, 0.6, 0.5), ("impact", "impactGlass_light_000", 0.08, 1.0, 0.25)],
    "Throw": [("rpg", "cloth1", 0.0, 1.7, 1.0)],
    "Drum": [("impact", "impactTin_medium_00%d" % (i % 3), i * 0.085, 1.0 + 0.02 * i, 0.45 + 0.07 * i) for i in range(8)],
    "Creak": [("rpg", "creak2", 0.0, 0.85, 1.0)],
    "Charge": [("impact", SNOW % (i % 5), 0.14 * i * (1.0 - 0.04 * i), 0.75, 0.5 + 0.08 * i) for i in range(7)],
    "Latch": [("rpg", "metalLatch", 0.0, 1.0, 1.0), ("rpg", "metalClick", 0.14, 1.0, 0.6)],
    "Mech": [("rpg", "doorOpen_2", 0.0, 0.8, 1.0), ("rpg", "creak1", 0.55, 0.7, 0.6)],
    "Thud": [("impact", "impactWood_heavy_002", 0.0, 0.6, 1.0), ("impact", "impactPlank_medium_000", 0.0, 0.7, 0.5)],
    "Hurt": [("impact", "impactPunch_medium_000", 0.0, 1.0, 1.0), ("impact", "impactSoft_heavy_001", 0.0, 1.0, 0.5)],
    "Melt": [("impact", SNOW % 0, 0.0, 0.4, 0.8), ("impact", SNOW % 3, 0.45, 0.45, 0.7), ("ui", "drop_002", 0.35, 1.0, 0.5),
             ("ui", "drop_003", 0.8, 1.15, 0.45), ("ui", "drop_001", 1.2, 0.9, 0.35)],
    "Build": [("impact", SNOW % 3, 0.0, 0.6, 1.0), ("impact", SNOW % 1, 0.2, 0.5, 0.8)],
    "Tick": [("ui", "tick_002", 0.0, 1.0, 1.0), ("impact", "impactTin_medium_002", 0.0, 1.8, 0.2)],
    "Chime": [BELL + (0.0, 1.0, 1.0), BELL + (0.4, 1.5, 0.55)],
    "Win": [BELL + (0.0, 1.0, 0.8), BELL + (0.17, 1.26, 0.8), BELL + (0.34, 1.5, 0.85), BELL + (0.56, 2.0, 1.0)],
    "Lose": [BELL + (0.0, 0.75, 1.0), BELL + (0.5, 0.63, 0.9), BELL + (1.05, 0.5, 0.9)],
    "Curtain": [("rpg", "cloth3", 0.0, 0.5, 1.0), ("rpg", "clothBelt", 0.4, 0.6, 0.8), ("rpg", "cloth1", 0.85, 0.5, 0.7)],
    "Chip": [("impact", "impactWood_light_000", 0.0, 1.5, 1.0)],
    "Slide": [("impact", SNOW % 4, 0.0, 0.6, 1.0)],
}

MUSIC = {
    "M_Calm": "musicbox2_cute_tune",
    "M_Fight": "musicbox1_spooky_waltz",
}


def decode(pack, name, channels=1):
    path = os.path.join(PACKS[pack], name + ".ogg")
    cmd = ["ffmpeg", "-v", "error", "-i", path, "-ac", str(channels), "-ar", str(RATE), "-f", "f32le", "-"]
    raw = subprocess.run(cmd, capture_output=True, check=True).stdout
    return np.frombuffer(raw, dtype=np.float32).reshape(-1, channels)


def repitch(samples, rate):
    if rate == 1.0:
        return samples
    count = int(len(samples) / rate)
    where = np.arange(count) * rate
    return np.interp(where, np.arange(len(samples)), samples)


def mix(layers):
    parts = []
    for pack, name, at, rate, gain in layers:
        mono = repitch(decode(pack, name)[:, 0], rate) * gain
        parts.append((int(at * RATE), mono))
    total = np.zeros(max(start + len(mono) for start, mono in parts))
    for start, mono in parts:
        total[start:start + len(mono)] += mono
    fade = min(len(total), int(0.012 * RATE))
    total[-fade:] *= np.linspace(1.0, 0.0, fade)
    return total


def save(name, samples, peak=0.89):
    samples = samples * (peak / max(1e-6, float(np.abs(samples).max())))
    pcm = (np.clip(samples, -1.0, 1.0) * 32767.0).astype("<i2")
    channels = 1 if pcm.ndim == 1 else pcm.shape[1]
    os.makedirs(OUT, exist_ok=True)
    with wave.open(os.path.join(OUT, name + ".wav"), "wb") as out:
        out.setnchannels(channels)
        out.setsampwidth(2)
        out.setframerate(RATE)
        out.writeframes(pcm.tobytes())
    print("%-10s %5.2f s" % (name, len(pcm) / RATE))


if __name__ == "__main__":
    for key, layers in SOUNDS.items():
        save("S_" + key, mix(layers))
    for key, track in MUSIC.items():
        save(key, decode("box", track, channels=2), peak=0.7)
