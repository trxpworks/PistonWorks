"""Generate short Studio listening checks from a fresh sound_check directory.

Uses Python's standard library. Arguments: audio directory, new output directory.
"""
import argparse
import json
import math
import sys
import wave
from pathlib import Path
from array import array
from CompareGT import RATE, compare, read, rms

ENGINES = (
    ("LS7-Street", "LS7-baseline"),
    ("GT-R", "GT-R-V6"),
    ("SVJ", "Aventador-V12"),
)


def write(path, pcm):
    if sys.byteorder != "little":
        pcm.byteswap()
    with path.open("xb") as file, wave.open(file, "wb") as wav:
        wav.setparams((2, 2, RATE, 0, "NONE", "PCM"))
        wav.writeframes(pcm.tobytes())
    with wave.open(str(path)) as wav:
        if wav.readframes(wav.getnframes()) != pcm.tobytes():
            raise ValueError("Stereo WAV read-back failed")


def level(value):
    return round(20*math.log10(max(1, value)/32768), 2)


def measure(pcm):
    # One second of steady 3000 rpm, mono sum, with 1 Hz resolution.
    x = [(a+b)/2 for a, b in zip(pcm[8*RATE:10*RATE:2], pcm[8*RATE+1:10*RATE:2])]
    def amplitude(hz):
        coeff = 2*math.cos(2*math.pi*hz/RATE)
        prev = older = 0
        for sample in x:
            older, prev = prev, sample + coeff*prev - older
        return 2*math.sqrt(prev*prev+older*older-coeff*prev*older)/RATE
    peak = max(map(abs, pcm))
    if peak >= 32767 or not peak:
        raise ValueError("Clipped or silent sweep")
    return {"peak_dbfs": level(peak), "rms_dbfs": level(rms(pcm)),
            "idle_rms_dbfs": level(rms(pcm[4*RATE:6*RATE])),
            "steady_tones_dbfs": {hz: level(amplitude(hz)) for hz in
                                  (50, 75, 100, 150, 200, 300, 400, 600, 900, 1200, 2400)}}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("audio", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    args.output.mkdir()
    summary = {}
    parts = []
    for name, original in ENGINES:
        pair = [read(args.audio/(base+"-rev.wav")) for base in (original, name)]
        compare(pair, 2, .25, args.output/(name+"-idle-AB.wav"))
        compare(pair, 7.5, .5, args.output/(name+"-revs-AB.wav"))
        summary[name] = measure(read(args.audio/(name+".wav")))
        # Keep the start, idle, launch and two shifts continuously, without
        # retiming or changing the pitch. Fade out over the final 50 ms.
        part = read(args.audio/(name+"-drive.wav"))[:12*RATE]
        for i in range(RATE//20):
            for ch in (0, 1):
                part[-2*i-2+ch] = round(part[-2*i-2+ch]*i/(RATE//20))
        parts.append(part)
    target = min(map(rms, parts))
    reel = array("h")
    for part in parts:
        gain = target/rms(part)
        reel.extend(round(v*gain) for v in part)
        reel.extend([0]*(RATE//2))
    write(args.output/"Studio-three-engines.wav", reel)
    (args.output/"levels.json").write_text(json.dumps(summary, indent=2), encoding="utf-8")


if __name__ == "__main__":
    main()
