#!/usr/bin/env python3
"""The AAC decoder of the core (core/aac.c), built for the PC by core_test.py. Without anything else: the piece of music in music.aac against the sound it
was made of, cut up and broken in every way. With ffmpeg on the PC as well: many kinds of streams, against what ffmpeg makes of them.  python tests/aac.py"""
import array, ctypes as C, math, os, random, shutil, struct, subprocess, sys, time
HERE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(HERE, "tests"))
OUT = os.path.join(HERE, "build", "host"); FIXTURE = os.path.join(HERE, "tests", "music.aac")
bad = 0


def ok(what, good, more=""):
    global bad
    if good: print("ok   " + what)
    else: bad += 1; print("FAIL " + what + ("\n       " + str(more)[:600] if more != "" else ""))


def source(seconds, seed=3):
    """tones that move, struck notes, hiss, and something else on each side: every way of coding is wanted somewhere in it"""
    rnd, n, out = random.Random(seed), int(48000 * seconds), array.array("h")
    noise = [rnd.uniform(-1, 1) for _ in range(9973)]
    for i in range(n):
        t = i / 48000; beat = t % 0.5; strike = math.exp(-beat * 40)
        both = 0.25 * math.sin(2 * math.pi * (220 * t + 3 * math.sin(t * 2))) + 0.12 * math.sin(2 * math.pi * 1870 * t) + 0.3 * strike * noise[i % 9973]
        left = 0.15 * math.sin(2 * math.pi * 523 * t) * (0.5 + 0.5 * math.sin(t * 5)); right = 0.1 * math.sin(2 * math.pi * 3001 * t) + 0.01 * noise[i * 7 % 9973]
        out.append(int(30000 * max(-1, min(1, both + left)))); out.append(int(30000 * max(-1, min(1, both + right))))
    return out


class Decoder:
    OUT = C.CFUNCTYPE(None, C.c_void_p, C.POINTER(C.c_short), C.c_int)

    def __init__(self):
        self.dll = C.CDLL(os.path.join(OUT, "core.dll")); self.dll.aac_size.restype = C.c_size_t; self.dll.aac_trouble.restype = C.c_char_p
        self.mem = C.create_string_buffer(self.dll.aac_size() + 64); self.a = C.c_void_p((C.addressof(self.mem) + 63) & ~63)
        self.got = bytearray(); self.cb = self.OUT(lambda _, p, n: self.got.extend(C.string_at(p, n * 4))); self.dll.aac_init(self.a)

    def run(self, data, cut=None):
        self.dll.aac_reset(self.a); self.got.clear(); self.bad = 0; i = 0
        while i < len(data):
            k = cut() if cut else len(data); self.bad += self.dll.aac_push(self.a, data[i:i + k], len(data[i:i + k]), self.cb, None); i += k
        return array.array("h", bytes(self.got))
    trouble = property(lambda s: s.dll.aac_trouble(s.a).decode())


def frames(data):
    out, i = [], 0
    while i + 7 <= len(data): n = (data[i + 3] & 3) << 11 | data[i + 4] << 3 | data[i + 5] >> 5; out.append(data[i:i + n]); i += n
    return out


def apart(a, b, skip=0):
    """the largest difference, and how far it is below the sound in dB"""
    n = min(len(a), len(b)); most = 0; e = s = 0
    for i in range(skip, n): d = a[i] - b[i]; most = max(most, abs(d)); e += d * d; s += a[i] * a[i]
    return most, 99 if not e else 10 * math.log10(max(s, 1) / e)


def ffmpeg(*a, data=None):
    p = subprocess.run(["ffmpeg", "-v", "error", "-nostdin" if data is None else "-y", *a], input=data, capture_output=True)
    if p.returncode: raise RuntimeError(p.stderr.decode(errors="replace")[:300])
    return p.stdout


d = Decoder(); music = open(FIXTURE, "rb").read(); F = frames(music)
t = time.perf_counter(); whole = d.run(music); took = time.perf_counter() - t
ok("a piece of music: every frame gives its samples", d.bad == 0 and len(whole) == len(F) * 2048, (d.bad, d.trouble, len(whole), len(F)))
want = source(3.0); shift = 2048                              # the encoder begins one frame early
diff = apart(want, whole[shift:], 4096)
ok("it is the sound it was made of", diff[1] > 18, diff)
rnd = random.Random(4)
ok("cut up anywhere it gives the same", d.run(music, lambda: rnd.choice((1, 2, 6, 7, 8, 300, 1500))) == whole and d.bad == 0, d.bad)
broken = bytearray(b"".join(F[:20])); at = sum(map(len, F[:10])); broken[at + 12:at + 40] = bytes(28)
got = d.run(bytes(broken)); ok("a broken frame: as many samples, and the music goes on two frames later", len(got) == 20 * 2048 and apart(whole[13 * 2048:20 * 2048], got[13 * 2048:])[0] < 2000, (len(got), d.bad))
got = d.run(b"nonsense\xff\xff" + b"".join(F[:5]) + b"\xff" * 30 + b"".join(F[5:9])); ok("between nonsense every frame is found", len(got) == 9 * 2048 and d.bad == 2, (len(got), d.bad))
ok("another rate is refused, not played wrongly", len(d.run(b"".join(bytes([f[0], f[1], f[2] & ~0x3C | 4 << 2]) + f[3:] for f in F[:5]))) == 0 and d.bad >= 1 and d.trouble in ("not 48 kHz", "no frame begins where one should"), d.trouble)
for i in range(1500):                                         # UBSan is on and ends the program at once
    f = bytearray(b"".join(rnd.sample(F, 3)))
    for _ in range(rnd.choice((1, 3, 40))): f[rnd.randrange(len(f))] = rnd.randrange(256)
    d.run(bytes(f))
for i in range(1500):
    n = rnd.randrange(9, 900); d.run(bytes([0xFF, 0xF1, 0x4C, 0x80 | n >> 11, n >> 3 & 255, (n & 7) << 5 | 0x1F, 0xFC | rnd.choice((0, 0, 0, 1, 3))]) + (rnd.randbytes(n - 7) if i % 2 else bytes([rnd.choice((0x20, 0x21, 0x00))]) + rnd.randbytes(n - 8)))
ok("3000 broken and invented streams do no harm", True)
again = d.run(music); ok("and the decoder is as good as new", again == whole)
print("     %.1f ms for each second of music here" % (took * 1000 / 3))

if shutil.which("ffmpeg"):
    wav = os.path.join(OUT, "aac-source.raw"); open(wav, "wb").write(source(6, 8).tobytes()); raw = ["-f", "s16le", "-ar", "48000", "-ac", "2", "-i", wav]
    base = ["-aac_pns", "0"]
    ways = {"512 kbit/s": base + ["-b:a", "512k"], "128 kbit/s": base + ["-b:a", "128k"], "64 kbit/s, intensity": base + ["-b:a", "64k", "-aac_is", "1"], "with the filter": base + ["-b:a", "96k", "-aac_tns", "1", "-aac_coder", "twoloop"],
            "without M/S": base + ["-b:a", "160k", "-aac_ms", "0", "-aac_is", "0"], "M/S always": base + ["-b:a", "160k", "-aac_ms", "1", "-aac_is", "0"], "the fast coder": base + ["-b:a", "192k", "-aac_coder", "fast"], "mono": base + ["-b:a", "96k", "-ac", "1"]}
    if "aac_mf" in subprocess.run(["ffmpeg", "-hide_banner", "-encoders"], capture_output=True, text=True).stdout: ways["Windows' own coder"] = ["-c:a", "aac_mf", "-b:a", "192k"]
    kinds = set()
    for name, how in ways.items():
        try: s = ffmpeg(*raw, *([] if "aac_mf" in how else ["-c:a", "aac"]), *how, "-f", "adts", "-")
        except RuntimeError as e: print("     %s: not made here (%s)" % (name, str(e).strip()[:80])); continue
        ref = array.array("h", ffmpeg("-f", "aac", "-i", "pipe:0", "-ac", "2" if name != "mono" else "1", "-f", "s16le", "-", data=s)); got = d.run(s)
        if name == "mono": got = got[::2]
        most, db = apart(ref, got); kinds |= {f[8] >> 5 for f in frames(s)}
        ok("%s: as ffmpeg decodes it" % name, d.bad == 0 and len(ref) == len(got) and most <= 2, (d.bad, d.trouble, len(ref), len(got), most, db))
    s = ffmpeg(*raw, "-c:a", "aac", "-b:a", "48k", "-aac_pns", "1", "-f", "adts", "-"); ref = array.array("h", ffmpeg("-f", "aac", "-i", "pipe:0", "-f", "s16le", "-", data=s)); got = d.run(s)
    loud = lambda x: math.sqrt(sum(v * v for v in x) / len(x)); ok("noise that is only described: as loud as ffmpeg's", d.bad == 0 and abs(loud(ref) / loud(got) - 1) < 0.02, (d.bad, loud(ref), loud(got)))
else: print("     no ffmpeg here: not compared with it")
sys.exit(1 if bad else 0)
