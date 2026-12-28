"""Generate short, level-matched stereo comparisons from two sound_check runs."""
import argparse
import math
import sys
import wave
from array import array
from pathlib import Path

RATE = 48000


def read(path):
    with wave.open(str(path), "rb") as wav:
        if wav.getparams()[:4] != (2, 2, RATE, RATE * 12):
            raise ValueError(f"Expected 12 s of stereo 16-bit 48 kHz PCM in {path}")
        pcm = array("h", wav.readframes(RATE * 12))
    if len(pcm) != RATE * 24:
        raise ValueError(f"Incomplete render in {path}")
    if sys.byteorder != "little":
        pcm.byteswap()
    return pcm


def rms(pcm):
    return math.sqrt(sum(x*x for x in pcm) / len(pcm))


def excerpt(pcm, seconds):
    # Skip startup, retain the same engine schedule, then leave a short gap.
    data = pcm[2*RATE:2*RATE + round(seconds*RATE)*2]
    length = RATE // 40
    for i in range(length):
        scale = math.sin(math.pi * i / (2*(length-1)))**2
        for channel in (0, 1):
            for j in (2*i+channel, len(data)-2*i-2+channel):
                data[j] = round(data[j]*scale)
    return data


def compare(pair, duration, gap, target):
    parts = [excerpt(p, duration) for p in pair]
    level = min(map(rms, parts))
    if level == 0:
        raise ValueError("Silent comparison input")
    joined = array("h")
    for part in parts:
        gain = level / rms(part)
        joined.extend(round(x*gain) for x in part)
        joined.extend([0] * (round(gap*RATE)*2))
    half = len(joined)//2
    difference = 20*math.log10(rms(joined[:half])/rms(joined[half:]))
    if abs(difference) > .01 or max(map(abs, joined)) >= 32767:
        raise ValueError("Level match or headroom failed")
    if sys.byteorder != "little":
        joined.byteswap()
    with target.open("xb") as file, wave.open(file, "wb") as wav:
        wav.setparams((2, 2, RATE, 0, "NONE", "PCM"))
        wav.writeframes(joined.tobytes())
    with wave.open(str(target), "rb") as wav:
        if wav.getnframes() != half or wav.readframes(half) != joined.tobytes():
            raise ValueError("WAV round trip failed")
    print(f"{target.name} switches at {half/(2*RATE):g} s, RMS difference {difference:.4f} dB")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("previous", type=Path)
    parser.add_argument("current", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    for name in ("LS7-Twin-Turbo-V8", "Aventador-V12", "Chiron-W16"):
        for suffix in (".wav", "-rev.wav"):
            path = name + suffix
            if (args.previous/path).read_bytes() != (args.current/path).read_bytes():
                raise ValueError(f"Unexpected change in {path}")
    print("Six non-GT-R renders unchanged")
    pair = [read(folder/"GT-R-V6-rev.wav") for folder in (args.previous, args.current)]
    args.output.mkdir()
    compare(pair, 2, .25, args.output/"GT-R-idle-AB.wav")
    compare(pair, 7.5, .5, args.output/"GT-R-revs-AB.wav")


if __name__ == "__main__":
    main()
