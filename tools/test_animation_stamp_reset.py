#!/usr/bin/env python3
"""Exercise both production fixture helpers without changing animation frames."""
from pathlib import Path
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]


def function(path, signature):
    source = (ROOT / path).read_text()
    start = source.index(signature)
    brace = source.index('{', start)
    depth = 1
    end = brace + 1
    while depth:
        depth += (source[end] == '{') - (source[end] == '}')
        end += 1
    return source[start:end]


class AnimationStampReset(unittest.TestCase):
    def test_native_and_reference_preserve_frames(self):
        native = function('game/src/fragments/battle_engine/fragment79_381170.c',
                          'void Port_XcheckInvalidateActorAnimationStamps(')
        reference = function('tools/ares_ref/ares_ref.cpp',
                             'void invalidateActorAnimationStamps(')
        harness = r'''
#include <cassert>
#include <cstdint>
#include <cstring>
using u16 = uint16_t; using u32 = uint32_t; using s32 = int32_t;
struct Curve { int frame; u16 unk_12; };
struct Events { int frame; u16 unk_0A; };
struct Model { Curve unk_040; Events unk_054; };
struct ActivePokemon { Model displayObject; };
ActivePokemon *sSide0BattleActor, *sSide1BattleActor;
uint8_t memory[1024];
constexpr u32 kSide1Actor = 0x10;
u32 rt(u32 address) { return address; }
u32 rd32(u32 address) { u32 value; std::memcpy(&value, memory + address, 4); return value; }
void wr16(u32 address, u16 value) { std::memcpy(memory + address, &value, 2); }
''' + native + '\n' + reference + r'''
int main() {
    for (unsigned clock : {0u, 1u, 1000u, 65535u}) {
        ActivePokemon one = {{{12345, 1}, {23456, 2}}};
        ActivePokemon two = {{{34567, 3}, {45678, 4}}};
        sSide0BattleActor = &one; sSide1BattleActor = &two;
        Port_XcheckInvalidateActorAnimationStamps(clock);
        assert(one.displayObject.unk_040.frame == 12345);
        assert(one.displayObject.unk_054.frame == 23456);
        assert(two.displayObject.unk_040.frame == 34567);
        assert(two.displayObject.unk_054.frame == 45678);
        assert(one.displayObject.unk_040.unk_12 == u16(clock - 1));
        assert(one.displayObject.unk_054.unk_0A == u16(clock - 1));
        assert(two.displayObject.unk_040.unk_12 == u16(clock - 1));
        assert(two.displayObject.unk_054.unk_0A == u16(clock - 1));
        std::memset(memory, 0xA5, sizeof memory);
        u32 first = 0x100, second = 0x200;
        std::memcpy(memory + 0x10, &first, 4); std::memcpy(memory + 0x14, &second, 4);
        uint8_t before[1024]; std::memcpy(before, memory, sizeof memory);
        invalidateActorAnimationStamps(clock);
        for (unsigned i = 0; i < sizeof memory; ++i) {
            const unsigned offset = i & 0xFF;
            if ((i >= 0x100 && i < 0x300) && (offset == 0x52 || offset == 0x53 || offset == 0x5E || offset == 0x5F)) continue;
            assert(memory[i] == before[i]);
        }
        for (u32 actor : {first, second}) {
            u16 curve, event;
            std::memcpy(&curve, memory + actor + 0x52, 2);
            std::memcpy(&event, memory + actor + 0x5E, 2);
            assert(curve == one.displayObject.unk_040.unk_12);
            assert(event == one.displayObject.unk_054.unk_0A);
        }
        sSide0BattleActor = sSide1BattleActor = nullptr;
        Port_XcheckInvalidateActorAnimationStamps(clock);
        u32 zero = 0; std::memcpy(memory + 0x10, &zero, 4); std::memcpy(memory + 0x14, &zero, 4);
        std::memcpy(before, memory, sizeof memory);
        invalidateActorAnimationStamps(clock);
        assert(!std::memcmp(before, memory, sizeof memory));
    }
}
'''
        with tempfile.TemporaryDirectory() as tmp:
            source = Path(tmp) / 'stamps.cpp'
            source.write_text('#include <initializer_list>\n' + harness)
            binary = Path(tmp) / 'stamps'
            subprocess.run(['c++', '-std=c++17', str(source), '-o', str(binary)], check=True)
            subprocess.run([str(binary)], check=True)


if __name__ == '__main__':
    unittest.main()
