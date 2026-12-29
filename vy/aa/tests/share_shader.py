"""The shaders of src/screen.c for shared memory, run by the graphics of this computer: do they draw the same as the two textures do, at any size?
Needs PySide6 with OpenGL. What the unit's graphics make of them only a car can tell: there the app looks at test pictures before it uses them."""
import os, re, struct, sys

HERE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
from PySide6.QtGui import QGuiApplication, QOffscreenSurface, QOpenGLContext, QSurfaceFormat
from PySide6.QtOpenGL import QOpenGLBuffer, QOpenGLFramebufferObject, QOpenGLShader, QOpenGLShaderProgram, QOpenGLTexture
app = QGuiApplication([])
f = QSurfaceFormat(); f.setVersion(2, 1); s = QOffscreenSurface(); s.setFormat(f); s.create()
c = QOpenGLContext(); c.setFormat(f)
if not c.create() or not c.makeCurrent(s): print("no OpenGL here: not tested"); sys.exit(0)
gl = c.functions(); fails = 0

text = open(os.path.join(HERE, "src", "screen.c"), encoding="utf-8").read()
def strings(t): return "".join(x.encode().decode("unicode_escape") for x in re.findall(r'"((?:[^"\\]|\\.)*)"', t))
def macro(n): return strings(re.search(r"#define %s (?:.*\\\n)*.*" % n, text)[0])
def constant(n): return strings(re.search(r"%s\[\] =.*?;\n" % n, re.sub(r"/\*.*?\*/", "", text, flags=re.S), re.S)[0])
FREE = "#define highp\n#define mediump\n#define lowp\n"
def plain(t): return FREE + re.sub(r"precision mediump float;", "", t)
def program(fragment):
    p = QOpenGLShaderProgram(); ok = p.addShaderFromSourceCode(QOpenGLShader.Vertex, plain(constant("vertex_text"))) and p.addShaderFromSourceCode(QOpenGLShader.Fragment, plain(fragment))
    p.bindAttributeLocation("p", 0); ok = ok and p.link(); assert ok, p.log(); return p

W, H, ROW, ROWS = 720, 824, 768, 896
y = bytearray(ROW * ROWS); uv = bytearray(ROW * ROWS // 2)
for j in range(H):
    for i in range(W): y[j * ROW + i] = 16 + (i * i // 90 + j * 3 + (40 if (i // 9 + j // 7) & 1 else 0)) % 220
for j in range(H // 2):
    for i in range(W): uv[j * ROW + i] = 60 + ((i // 2) * (3 if i & 1 else 5) + j * 2) % 130
packed_y = b"".join(bytes(y[j * ROW:j * ROW + W]) for j in range(H)); packed_c = b"".join(bytes(uv[j * ROW:j * ROW + W]) for j in range(H // 2))
kept = []
corners = QOpenGLBuffer(QOpenGLBuffer.VertexBuffer); corners.create(); corners.bind(); corners.allocate(struct.pack("<8f", -1, -1, 1, -1, -1, 1, 1, 1), 32)
def texture(unit, kind, w, h, data, how):
    o = QOpenGLTexture(QOpenGLTexture.Target2D); o.create(); kept.append(o); t = o.textureId(); gl.glActiveTexture(0x84C0 + unit); gl.glBindTexture(0x0DE1, t)
    for k, v in ((0x2800, how), (0x2801, how), (0x2802, 0x812F), (0x2803, 0x812F)): gl.glTexParameteri(0x0DE1, k, v)
    gl.glPixelStorei(0x0CF5, 1); gl.glTexImage2D(0x0DE1, 0, kind, w, h, 0, kind, 0x1401, bytes(data)); return t
def drawn(p, w, h, part, holes, source):
    fbo = QOpenGLFramebufferObject(w, h); fbo.bind(); gl.glActiveTexture(0x84C1); gl.glBindTexture(0x0DE1, two); gl.glActiveTexture(0x84C0); gl.glBindTexture(0x0DE1, source); gl.glViewport(0, 0, w, h); p.bind(); p.setUniformValue1i("y", 0); p.setUniformValue1i("c", 1)
    p.setUniformValue("part", 1.0, part); p.setUniformValue("size", float(W), float(H))
    if holes: p.setUniformValue("a", w * .3, h * .5); p.setUniformValue("b", w * .7, h * .5); p.setUniformValue("r", 30.0, 0.0)
    gl.glDisable(0x0BE2); corners.bind(); p.enableAttributeArray(0); p.setAttributeBuffer(0, 0x1406, 0, 2)
    gl.glDrawArrays(5, 0, 4); im = fbo.toImage(); fbo.release(); return im
head, whole, holed = macro("SHARE_HEAD"), macro("SHARE_WHOLE"), macro("SHARE_HOLES")
new = [program("#define BYTES rgba\n" + head + t) for t in (whole, holed)]; old = [program(constant("fragment_text")), program(constant("holes_text"))]
sheet = texture(0, 0x1908, ROW // 4, ROWS * 3 // 2, y + uv, 0x2600); one = texture(0, 0x1909, W, H, packed_y, 0x2601); two = texture(1, 0x190A, W // 2, H // 2, packed_c, 0x2601)
for w, h, part, holes in ((748, 856, 1.0, 0), (720, 824, 1.0, 0), (748, 397, .4637, 0), (748, 397, .4637, 1)):
    a = drawn(old[holes], w, h, part, holes, one)
    b = drawn(new[holes], w, h, part, holes, sheet)
    most = total = n = 0; seen = set()
    for j in range(0, h, 7):
        for i in range(0, w, 5):
            p, q = a.pixelColor(i, j), b.pixelColor(i, j); d = max(abs(p.red() - q.red()), abs(p.green() - q.green()), abs(p.blue() - q.blue())); most = max(most, d); total += d; n += 1; seen.add(q.rgb())
    if len(sys.argv) > 1: a.save(os.path.join(sys.argv[1], "old-%d-%d.png" % (h, holes))); b.save(os.path.join(sys.argv[1], "new-%d-%d.png" % (h, holes)))
    ok = most <= 6 and total / n < 1.5 and len(seen) > 500; fails += not ok
    print("%s %dx%d%s: as the two textures, dots differ by %.2f on average, %d at most, %d colours" % ("ok   " if ok else "FAIL ", w, h, ", with holes" if holes else "", total / n, most, len(seen)))
sys.stdout.flush(); os._exit(1 if fails else 0)      # the textures are gone with the context
