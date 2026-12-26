"""Exercise the real ring initializers through their typed float call boundary."""
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parent.parent
CALLERS = ('BattleAnim_EndEffectLassoStrip400_Init', 'BattleAnim_TrapResidualStrip400_Init',
           'BattleAnim_EndEffect32Radial20_Init', 'BattleAnim_EndEffect33Radial20_Init')


def initializer(source, name):
    start = source.index('void ' + name + '(void)')
    brace = source.index('{', start)
    depth, end = 1, brace + 1
    while depth:
        depth += (source[end] == '{') - (source[end] == '}')
        end += 1
    return source[start:end]


FIXTURE = r'''
#include <assert.h>
typedef float f32;
typedef int s32;
typedef unsigned char u8;
typedef struct { f32 x, y, z; } Vec3f;
static f32 expected_scale;
static int calls;
void BattleAnim_ResetSharedEffectMatrix(void) {}
void BattleAnim_EffectPrimaryOwnerBonePosition(Vec3f *out) { *out = (Vec3f){1.25f, 2.5f, 3.75f}; }
void BattleAnim_EffectPrimaryOwnerAnimAnchorPos(Vec3f *out) { BattleAnim_EffectPrimaryOwnerBonePosition(out); }
void BattleAnim_EffectSecondaryOwnerBonePosition(Vec3f *out) { BattleAnim_EffectPrimaryOwnerBonePosition(out); }
f32 BattleAnim_EffectPrimaryOwnerModelScale(void) { return 1.5f; }
f32 BattleAnim_EffectPrimaryOwnerAnimScale(void) { return .5f; }
f32 BattleAnim_EffectTertiaryOwnerModelScale(void) { return .75f; }
void Strip400_Initialize(f32 x, f32 y, f32 z, f32 scale,
                        u8 r, u8 g, u8 b, u8 er, u8 eg, u8 eb) {
    assert(x == 1.25f); assert(y == 2.5f); assert(z == 3.75f);
    assert(scale == expected_scale);
    calls++;
}
FUNCTIONS
int main(void) {
    expected_scale = 1.5f; BattleAnim_EndEffectLassoStrip400_Init();
    expected_scale = .5f; BattleAnim_TrapResidualStrip400_Init();
    expected_scale = .75f; BattleAnim_EndEffect32Radial20_Init();
    BattleAnim_EndEffect33Radial20_Init();
    assert(calls == 4);
    return 0;
}
'''


class Strip400Callers(unittest.TestCase):
    def test_anchor_and_scale_cross_the_native_float_boundary(self):
        compiler = shutil.which('clang') or shutil.which('cc')
        if not compiler:
            self.skipTest('a C compiler is required for the native argument fixture')
        source = (ROOT / 'game/src/fragments/battle_engine/fragment79_3C60B0.c').read_text()
        bodies = '\n'.join(initializer(source, name) for name in CALLERS)
        with tempfile.TemporaryDirectory() as tmp:
            code, exe = Path(tmp) / 'callers.c', Path(tmp) / 'callers'
            code.write_text(FIXTURE.replace('FUNCTIONS', bodies))
            built = subprocess.run([compiler, '-std=c11', '-O1', str(code), '-o', str(exe)],
                                   capture_output=True, text=True)
            self.assertEqual(built.returncode, 0, built.stderr)
            ran = subprocess.run([str(exe)], capture_output=True, text=True)
            self.assertEqual(ran.returncode, 0, ran.stderr)


if __name__ == '__main__':
    unittest.main()
