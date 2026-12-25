#!/usr/bin/env python3
"""func_87C010D8 (copy a quaternion) runs only when dot(current, target) < 0 in func_87C01140, the orientation blend of
a Hitmontop (func_860033E8).  Usage: ROM=<us baserom.z64> python3 -I tools/evidence/hitmontop_quat_open.py

Both quaternions stay in the cone w >= cos(45 deg)*|q|, so their dot is positive:
  target = base * stick_turn;  base = (cos(a/2), sin(a/2)*(up x n)), a = asin(up.n), at most 16.7 deg from the identity
  stick_turn = a rotation of |stick|*0.3*0.01 rad, |stick| <= 250, at most 21.5 deg in 4D;  sum 38.2 < 45.
  current = the identity at first, then normalize(0.5*current + 0.5*target); the cone is convex.
NOT A FULL PROOF, so the function is not listed in unreachable.txt. ONE PREMISE is not proven here: up.n is never exactly -1.0, i.e. no Hitmontop is exactly (x == 0.0 and z == 0.0) above the
centre of the bowl surface it is over (the floor's centre is about 18366 units up; a replay measured heights -221..283
above the origin).  Only then does the base quaternion get a negative w (cosf of -pi/2 as a float)."""
import math, os, re, struct, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import proof_lib as P

ok = P.Check()
src = P.Src()
P.rom_words()
rom = P._rom_cache["rom"]
H = "game/src/fragments/hitmontop_game/"


def text(rel):
    return "\n".join(src.files[rel])


def users(n):
    return sorted({r[3] for r in src.uses(n)})


ok(users("func_87C010D8") == ["func_87C01140"], "func_87C010D8: only caller func_87C01140 (%s)" % users("func_87C010D8"))
ok(users("func_87C01140") == ["func_860033E8"] and len(src.uses("func_87C01140")) == 1, "func_87C01140: one call, in func_860033E8")
ok(P.rom_hits("func_87C010D8") == 0 and P.rom_hits("func_87C01140") == 0, "no ROM word holds either address")
f = text("game/src/fragments/minigame_actor_framework/fragment48_256020.c")
ok(re.search(r"if \(dot < 0\.0\) \{\s*func_87C010D8", f) is not None, "the call is under dot < 0.0")

c = text(H + "fragment47_2471D0.c")
ok("func_87C01140(arg0 + 0x1838, arg0 + 0x1838, quaternion, D_8600E000);" in c, "blend of +0x1838 with the target, weight D_8600E000")
writes = [l.strip() for k, v in src.files.items() if k.startswith(H) for l in v if "0x1838" in l]
ok(len(writes) == 5 and "func_87C00908(object + 0x1838, 0.0, 0.0, 0.0);" in writes, "+0x1838: identity at start, blend, normalize, two reads")
ok(re.search(r"func_8600A04C\([^\n]*0x66B8, arg0, quaternion\) == 0 &&\s*func_8600A04C\([^\n]*0x6668, arg0, quaternion\) == 0\) \{\s*func_87C00908\(quaternion, 0\.0, 0\.0, 0\.0\);", c) is not None,
   "target: surface quaternion or the identity")
ok("(f64)*(f32 *)(arg0 + 0x1804) * multiplier * 0.01," in c and "multiplier = D_8600DFF8;" in c and "func_87C00C80(quaternion, vector);" in c,
   "then turned by (stick.y, 0, stick.x) * D_8600DFF8 * 0.01")
menu = text(H + "fragment47_251C30.c")
ok("0x1C8) = -0.3;" in menu and "0x1D0) = 0.5;" in menu, "D_8600DFF8 = -0.3, D_8600E000 = 0.5")
ed = sorted({r[0] for r in src.uses("func_87F04894")})
ok(not any("hitmontop" in r for r in ed), "the debug value editor func_87F04894 is not run by this game (%s)" % ed)
g = text("game/src/fragments/hitmontop_game/fragment47_24E0A0.c")
ok("func_87C010AC(arg2, &sp18, &sp30)" in g and "sp18 = D_8600D970;" in g, "surface quaternion: from up (D_8600D970) to the normal")
ok("angle = func_87C00F9C(func_87C00208(arg1, arg2));" in f and "func_87C00BF4(arg0, &cross, (-angle) * arg3);" in f
   and "return -MathUtil_Atan2d_fragment48(arg0, root);" in f, "rotation angle = asin(up.n) about up x n (not normalised)")

# stick magnitudes: every source of the f32 pair at +0x1800/+0x1804
a = text(H + "fragment47_24AE60.c")
ok("func_86005A00(controller, &axis_x, &axis_y);" in a and "*((f32 *) (player + 0x1800)) = axis_x;" in a, "stick: the pad or the COM callback")
cbs = set(re.findall(r"inputCallback = \(void \*\)(\w+)", c)) | ({"func_8600062C"} if "&func_8600062C" in a else set())
ok(cbs == {"func_86000AE0", "func_8600062C"}, "COM callbacks: %s" % sorted(cbs))
s = text(H + "fragment47_246640.c")
ok("D_8600D198 = 250.0;" in s and "D_8600D188 = {0.65f, 0.00605f, 28.0f" in s and s.count("* 64.0)") == 2,
   "COM clamps: 250 (func_86000AE0), 28 default, 64 when dodging")
first = struct.pack(">fff", 0.9, 1e-4, 20.0)
at = rom.find(first)
speeds = [struct.unpack(">f", rom[at + 16 * i + 8:at + 16 * i + 12])[0] for i in range(16)] if at >= 0 else []
ok(at >= 0 and rom.find(first, at + 1) < 0 and max(speeds) <= 60, "ROM table D_8600D2CC speeds %s" % sorted(set(speeds)))
stick = max(250.0, math.hypot(128, 128), math.hypot(64, 64))
turn = math.degrees(stick * 0.3 * 0.01 / 2)

# base angle: tan = |tan(a/2)| * sin(theta), a = asin(cos(theta)), theta in [0, 180) degrees
def base(t):
    ah = math.asin(math.cos(t)) / 2
    return math.degrees(math.atan(abs(math.sin(ah)) * math.sin(t) / math.cos(ah)))


b = max(base(math.pi * i / 1e6) for i in range(1000000))
ok(b + turn < 45.0, "base %.2f + turn %.2f = %.2f degrees < 45" % (b, turn, b + turn))
print("open premise: up.n is never exactly -1.0 (see the docstring)")
ok.finish()
