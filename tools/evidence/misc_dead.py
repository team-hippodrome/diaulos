#!/usr/bin/env python3 -I
"""Proves that a handful of unreferenced functions are never called.

Usage: ROM=/path/to/baserom.z64 tools/evidence/misc_dead.py

1. func_829062B0_padding (fragment67_342DB0.c): an empty function the source keeps only so the fragment's layout matches
   the retail ROM (see its comment); nothing in the sources names it and no ROM word holds its address.
"""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import proof_lib as P

ok = P.Check()
src = P.Src()
P.rom_words()
print("1. layout padding")
u = src.uses("func_829062B0_padding")
ok(not u, "func_829062B0_padding is used nowhere: %s" % u)
ok(P.rom_hits("func_829062B0_padding") in (0, None), "no ROM word names it")
ok.finish()
