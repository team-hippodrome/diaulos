"""The real ripple update must not overwrite the following lifted global."""
from pathlib import Path
import runpy
import shutil
import subprocess
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parent.parent


class EffectScratch(unittest.TestCase):
    def test_real_grid_writer_preserves_next_global(self):
        compiler = shutil.which('clang')
        if not compiler:
            self.skipTest('clang is required for the native layout fixture')
        includes = ['src/port', 'hippodrome-utils/include', 'game', 'src/port/sdk', 'src/port/sdk/PR',
                    'game/include', 'game/src', 'libultraship/include', 'libultraship/include/libultraship',
                    'game/lib/ultralib/include', 'game/lib/ultralib']
        defines = ['AVOID_UB', 'F3DEX_GBI_2', 'LANGUAGE_C', 'NON_MATCHING', 'N_MICRO',
                   'PORT_STATIC_FRAGMENTS', 'VERSION_US=1', '_FINALROM', '_LANGUAGE_C']
        generator = runpy.run_path(str(ROOT / 'tools/lift/gen_lift.py'))
        capacity = generator['storage_capacity']('sBattleVfxSharedArena', 6976)
        generated = (ROOT / 'src/port/generated/lift_data.c').read_text()
        self.assertIn('LIFT_STORAGE(sBattleVfxSharedArena, %d);' % capacity, generated)
        with tempfile.TemporaryDirectory() as tmp:
            exe = Path(tmp) / 'scratch'
            command = [compiler, '-O2', '-std=gnu11', '-ffunction-sections', '-fdata-sections',
                       '-Wno-incompatible-pointer-types', '-include', str(ROOT / 'src/port/sdk/port_compat.h')]
            command += ['-I' + str(ROOT / p) for p in includes] + ['-D' + d for d in defines]
            command += [str(ROOT / 'tools/test_effect_scratch.c'),
                        str(ROOT / 'game/src/fragments/battle_engine/fragment79_3CE960.c'),
                        '-Wl,-dead_strip' if sys.platform == 'darwin' else '-Wl,--gc-sections', '-lm', '-o', str(exe)]
            built = subprocess.run(command, capture_output=True, text=True)
            self.assertEqual(built.returncode, 0, built.stdout + built.stderr)
            old = subprocess.run([str(exe), '6976'], capture_output=True, text=True)
            self.assertEqual(old.returncode, 1, old.stdout + old.stderr)
            self.assertIn('overwritten', old.stdout)
            fixed = subprocess.run([str(exe), str(capacity)], capture_output=True, text=True)
            self.assertEqual(fixed.returncode, 0, fixed.stdout + fixed.stderr)
            self.assertIn('intact', fixed.stdout)


if __name__ == '__main__':
    unittest.main()
