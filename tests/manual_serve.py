"""Manual check of the worker's --serve mode: HELLO, two FRAMEs of different sizes, QUIT.
Usage: python3 -I tests/manual_serve.py <wine> <prefix> <worker.exe> <nvngx_dlssnr.dll> <in.ppm>"""
import os, struct, subprocess, sys

wine, prefix, worker, dll, ppm = sys.argv[1:6]
MW, MH = 1920, 1080
slot_bytes = MW * MH * 12
off = lambda slot, part: 4096 + slot * slot_bytes + part * MW * MH * 4   # part 0 color, 1 mvec, 2 out

def read_ppm(path):
    data = open(path, "rb").read()
    parts = data.split(maxsplit=4)
    w, h = int(parts[1]), int(parts[2])
    rgb = parts[4][: w * h * 3]
    rgba = bytearray(w * h * 4)
    rgba[0::4], rgba[1::4], rgba[2::4], rgba[3::4] = rgb[0::3], rgb[1::3], rgb[2::3], b"\xff" * (w * h)
    return w, h, bytes(rgba)

def crop(w, h, rgba, cw, ch):
    return b"".join(rgba[y * w * 4 : y * w * 4 + cw * 4] for y in range(ch))

shm = f"/dev/shm/lf-test-{os.getpid()}"
with open(shm, "wb") as f:
    f.truncate(4096 + 2 * slot_bytes)
env = dict(os.environ, WINEPREFIX=prefix, WINEDEBUG="-all", LF_GPU_ARCH="0x170")
p = subprocess.Popen([wine, worker, "--serve", dll, shm], stdin=subprocess.PIPE, stdout=subprocess.PIPE, env=env)
msg = lambda *v: struct.pack("<" + "I" * len(v), *v).ljust(64, b"\0")
def recv():
    b = p.stdout.read(64)
    assert len(b) == 64, f"worker closed (rc={p.poll()})"
    return b
try:
    p.stdin.write(msg(1, 7, 1, MW, MH)); p.stdin.flush()
    r = recv(); assert struct.unpack_from("<II", r) == (1, 7), r[:16]
    W, H, full = read_ppm(ppm)
    done = 0
    for seq, (w, h, slot) in enumerate([(1280, 720, 0), (1200, 700, 1)], start=10):
        color = crop(W, H, full, w, h)
        with open(shm, "r+b") as f:
            f.seek(off(slot, 0)); f.write(color)
            f.seek(off(slot, 1)); f.write(b"\0" * (w * h * 4))
        params = struct.pack("<ffffIII", 1.0, 0.5, 1.0, -1.0, 1, 1, 0)
        frame = (struct.pack("<IIIIII", 2, seq, slot, w, h, 1) + params).ljust(64, b"\0")
        p.stdin.write(frame); p.stdin.flush()
        r = recv(); t, s, sl, ms = struct.unpack_from("<IIIf", r)
        assert (t, s, sl) == (3, seq, slot), (t, s, sl, r[8:60])
        with open(shm, "rb") as f:
            f.seek(off(slot, 2)); out = f.read(w * h * 4)
        diff = sum(abs(a - b) for a, b in zip(out[::97], color[::97])) / len(out[::97])
        assert diff > 2.0, f"output too close to input: {diff}"
        print(f"frame {w}x{h} slot {slot}: {ms:.2f} ms, mean diff {diff:.2f}")
        done += 1
    p.stdin.write(msg(5, 99)); p.stdin.flush()
    assert p.wait(30) == 0
    print(f"serve OK {done} frames")
finally:
    if p.poll() is None: p.kill()
    os.remove(shm)
