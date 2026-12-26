#include "global.h"
#include "641E0.h"
#include "4C2E0.h"
#include "638E0.h"
#include "4CC20.h"
#include "enhancements/gags.h" // PORT: the gags (joke enhancements, off by default)
#include "rules/port_rules.h" // PORT: the battle rules (src/port/rules)


#include "moves.h"
#include "pokemon.h"


// PORT: Text_GetString is declared in port_types.h
/* Original read-only fallback records, including their measured zero words. */
const u32 D_800A5150[] = { 0 };
const u32 D_800A5154[] = { 0, 0, 0 };
const u32 D_800A5160[] = { 0 };
s32 *Item_GetName(u8 arg0) {
    s32 *temp_v0;
    s32 *var_v1;

    temp_v0 = (s32 *)Text_GetString(8, arg0 - 1);
    if (temp_v0 != NULL) {
        var_v1 = temp_v0;
    } else {
        var_v1 = (s32 *)&D_800A5150;
    }
    return var_v1;
}

s32 *Item_GetGen1Name(u8 arg0) {
    s32 *temp_v0;
    s32 *var_v1;

    temp_v0 = (s32 *)Text_GetString(0xA, arg0 - 1);
    if (temp_v0 != NULL) {
        var_v1 = temp_v0;
    } else {
        var_v1 = (s32 *)&D_800A5154;
    }
    return var_v1;
}

u8 Item_GetEffect(u8 arg0) { return arg0 == 0 ? 0 : D_80097FED[arg0 * 3]; }

u8 Item_GetEffectParam(u8 arg0) { return arg0 == 0 ? 0 : D_80097FEE[arg0 * 3]; }

s32 Item_BoostsType(u8 arg0, u8 arg1) {
    u8 *p = D_800982F0;
    while (*p != 0xFF) {
        if (p[0] == Item_GetEffect(arg0) && arg1 == p[1]) {
            return PortRule_ItemBoosts(arg0, arg1); // PORT: rule: item for Dragon moves, was 1
        }
        p += 2;
    }
    return 0;
}

s32 Item_IsMail(s32 arg0) { s32 *value = &arg0; arg0 &= 0xFF; if (arg0 == 0x9E || (arg0 >= 0xB5 && arg0 < 0xBE)) return 1; return 0; }

u8 func_8006378C(u8 arg0) { return arg0 == 0 ? 1 : D_80097FEF[arg0 * 3]; }

u8 Pokemon_GetJohtoDexNumber(u8 arg0) { s32 index = arg0; if ((arg0 > 0) && (arg0 < 0xFC)) return D_8009830A[index * 22]; return 0; }

u8 Pokemon_GetSpeciesByJohtoDexNumber(u8 arg0) { s32 index = arg0; if ((arg0 > 0) || (arg0 < 0xFC)) return D_80099E03[index]; return 0; }

u8 Pokemon_GetBaseStat(u8 species, u8 stat) {
    s32 index = species;
    if (Port_Gags_IsMissingno(species)) { // PORT: the Missingno Rental
        return Port_Gags_MissingnoBaseStat(stat);
    }
    if (species > 0 && species < 252) {
        switch (stat) {
        case 0:
            return PortRule_BaseStat(D_8009830B[index * 22], species, stat); // PORT: rule: base stats
        case 1:
            return PortRule_BaseStat(D_8009830C[index * 22], species, stat); // PORT: rule: base stats
        case 2:
            return PortRule_BaseStat(D_8009830D[index * 22], species, stat); // PORT: rule: base stats
        case 3:
            return PortRule_BaseStat(D_8009830E[index * 22], species, stat); // PORT: rule: base stats
        case 4:
            return PortRule_BaseStat(D_8009830F[index * 22], species, stat); // PORT: rule: base stats
        case 5:
            return PortRule_BaseStat(D_80098310[index * 22], species, stat); // PORT: rule: base stats
        case 6:
            if (index < 152) {
                return D_800998AB[index * 9];
            }
            break;
        }
    }
    return 0;
}

u8 Pokemon_GetType1(u8 arg0) { s32 index = arg0; if (Port_Gags_IsMissingno(arg0)) return Port_Gags_MissingnoType(0); /* PORT */ if ((arg0 > 0) && (arg0 < 0xFC)) return PortRule_SpeciesType(D_80098311[index * 22], arg0, 0); /* PORT: rule: types of Pokémon */ return 0; }

u8 Pokemon_GetType2(u8 arg0) { s32 index = arg0; if (Port_Gags_IsMissingno(arg0)) return Port_Gags_MissingnoType(1); /* PORT */ if ((arg0 > 0) && (arg0 < 0xFC)) return PortRule_SpeciesType(D_80098312[index * 22], arg0, 1); /* PORT: rule: types of Pokémon */ return 0; }

u8 Pokemon_GetGrowthRate(u8 arg0) { s32 index = arg0; if ((arg0 > 0) && (arg0 < 0xFC)) return D_80098316[index * 22]; return 0; }

u8 Pokemon_GetEggGroups(u8 arg0) { s32 index = arg0; if ((arg0 > 0) && (arg0 < 0xFC)) return D_80098317[index * 22]; return 0; }

u8 Pokemon_FindEvolutionMethod(u8 species, u8 target, u8 level) {
    s32 species_index = species;
    s32 target_index = target;
    s32 current_level = level;
    u8 *record;

    if (species <= 0 || species >= 252) {
        return 0;
    }
    if (target <= 0 || target >= 252) {
        return 0;
    }
    if (level <= 0 || level >= 101) {
        return 0;
    }
    record = D_8009D278[species_index].evolutions;
    if (record == NULL) {
        return 0;
    }
    while (record[0] != 0) {
        if (target_index == record[2]) {
            if (record[0] == 1) {
                if (current_level >= record[1]) {
                    return 1;
                }
            } else {
                return record[0];
            }
        }
        record += 3;
    }
    return 0;
}

u8 Pokemon_GetPreEvolution(u8 arg0) { s32 index = arg0; if ((arg0 > 0) && (arg0 < 0xFC)) return D_8009D278[index].preEvolution; return 0; }

u8 *Pokemon_GetEvolutions(u8 arg0) { s32 index = arg0; if ((arg0 > 0) && (arg0 < 0xFC)) return D_8009D278[index].evolutions; return 0; } // PORT: returned the pointer as s32

s32 Pokemon_CanLearnGen2Machine(u8 arg0, u8 arg1) { s32 index = arg0; s32 bit_index; if ((arg0 > 0) && (arg0 < 0xFC) && (arg1 > 0) && (arg1 < 0x3A)) { bit_index = arg1 - 1; return (D_80098318[index * 22 + (bit_index / 8)] & (1 << (bit_index % 8))) != 0; } return 0; }

s32 Pokemon_CanLearnGen2MachineMove(u8 arg0, u8 arg1) {
    u8 a = arg0;
    return Pokemon_CanLearnGen2Machine(a, func_80062F98(arg1));
}

s32 Pokemon_CheckGen1MachineTable(u8 arg0, u8 arg1) { s32 index = arg0; s32 bit_index; if ((arg0 > 0) && (arg0 < 0x98) && (arg1 > 0) && (arg1 < 0x38)) { bit_index = arg1 - 1; return (D_800998AC[index * 9 + (bit_index / 8)] & (1 << (bit_index % 8))) != 0; } return 0; }

s32 Pokemon_CanLearnGen1Machine(u8 species, u8 machine)
{
    if (species > 0 && species < 152) {
        switch (species) {
        case CHARIZARD: {
            s32 compatible;
            compatible = machine == 52;
            if (compatible == 0) {
                compatible = Pokemon_CheckGen1MachineTable(species, machine) != 0;
            }
            return compatible;
        }
        case BUTTERFREE: {
            s32 compatible;
            compatible = machine == 55;
            if (compatible == 0) {
                compatible = Pokemon_CheckGen1MachineTable(species, machine) != 0;
            }
            return compatible;
        }
        case VENONAT: {
            s32 compatible;
            compatible = machine == 55;
            if (compatible == 0) {
                compatible = Pokemon_CheckGen1MachineTable(species, machine) != 0;
            }
            return compatible;
        }
        case VENOMOTH: {
            s32 compatible;
            compatible = machine == 55;
            if (compatible == 0) {
                compatible = Pokemon_CheckGen1MachineTable(species, machine) != 0;
            }
            return compatible;
        }
        case DIGLETT: {
            s32 compatible;
            compatible = machine == 51;
            if (compatible == 0) {
                compatible = Pokemon_CheckGen1MachineTable(species, machine) != 0;
            }
            return compatible;
        }
        case DUGTRIO: {
            s32 compatible;
            compatible = machine == 51;
            if (compatible == 0) {
                compatible = Pokemon_CheckGen1MachineTable(species, machine) != 0;
            }
            return compatible;
        }
        case KABUTOPS: {
            s32 compatible;
            compatible = machine == 51;
            if (compatible == 0) {
                compatible = Pokemon_CheckGen1MachineTable(species, machine) != 0;
            }
            return compatible;
        }
        default:
            return Pokemon_CheckGen1MachineTable(species, machine);
        }
    }
    return 0;
}

s32 func_80063EE4(u8 arg0, u8 arg1) { // PORT: was void; callers read v0
    u8 a = arg0;
    return Pokemon_CheckGen1MachineTable(a, func_80063044(arg1));
}

s32 Pokemon_CanLearnMoveByGen1Machine(u8 arg0, u8 arg1) {
    u8 a = arg0;
    return Pokemon_CanLearnGen1Machine(a, func_80063044(arg1));
}


s32 Pokemon_FindLevelUpMoveLevel(u8 species, u8 move, u8 level, u8 mask, u8 flag) {
    u8 limit = level;
    LearnEntry *p;
    s32 m;
    u32 result;
    u8 entryLevel;
    u8 *e;

    if (species > 0 && species < 0xFC && move > 0 && move < 0xFC && level > 0 && level < 0x65) {
        e = (u8 *)&D_8009D278[species];
        if (e[1] == species) {
            if (level >= 5 && flag) {
                limit = 0x64;
            }
        }
        p = ((PokemonEvolutionEntry *)e)->learnset;
        while ((entryLevel = p->level) != 0) {
            result = entryLevel;
            if (entryLevel > limit) {
                break;
            }
            if (move == p->move) {
                m = p->mask & mask;
                if ((m & 0x7F) != 0) {
                    return result;
                }
                if ((m & 0x80) && level >= entryLevel) {
                    return result;
                }
            }
            p++;
        }
    }
    return 0;
}

s32 Pokemon_CanLearnByLevelAnyVersion(u8 arg0, u8 arg1, u8 arg2) {
    return Pokemon_FindLevelUpMoveLevel(arg0, arg1, arg2, 0xF, 1) != 0;
}

s32 Pokemon_CanLearnByLevelGoldSilver(u8 arg0, u8 arg1, u8 arg2) {
    return Pokemon_FindLevelUpMoveLevel(arg0, arg1, arg2, 4, 1) != 0;
}

s32 Pokemon_GetMoveLearnLevelForVersion(u8 version, u8 species, u8 move, u8 level) {
    switch (version) {
    case 1:
    case 2:
    case 3:
        return Pokemon_FindLevelUpMoveLevel(species, move, level, 1, 0);
    case 4:
        return Pokemon_FindLevelUpMoveLevel(species, move, level, 2, 0);
    case 5:
    case 6:
        return Pokemon_FindLevelUpMoveLevel(species, move, level, 4, 0);
    case 7:
        return Pokemon_FindLevelUpMoveLevel(species, move, level, 8, 0);
    default:
        return 0;
    }
}

s32 Pokemon_IsSmeargleMoveAllowed(u8 move) {
    switch (move) {
    case MIMIC:
    case METRONOME:
    case MIRROR_MOVE:
    case TRANSFORM:
    case STRUGGLE:
    case SKETCH:
    case SLEEP_TALK:
    // PORT: Baton Pass is a developer oversight here: Smeargle can Sketch it on the cartridge (Sketch copies a Baton
    // Pass that fails because its user has nothing to switch to). The list is kept as is because random teams and
    // demo battles draw their moves through it too; only the illegal-move check (Port_MoveIsLegal,
    // src/port/enhancements/legal_moves.c) lets a Smeargle know Baton Pass.
    case BATON_PASS:
        return 0;
    default:
        return 1;
    }
}

extern s32 func_80064248(u8, u8, u8, u8);

s32 func_80064248(arg0, arg1, arg2, arg3)
u8 arg0;
u8 arg1;
u8 arg2;
u8 arg3;
{
  u8 *temp_s1;
  u8 temp_a0;
  s32 temp_v0;
  u8 cur;
  if ((arg0 > 0) && (arg0 < 252))
  {
    if (1) { }
    cur = arg0;
loop_3:
    if ((cur == 235) && (Pokemon_IsSmeargleMoveAllowed(arg1) != 0))
    {
      return 1;
    }

    if (Pokemon_FindLevelUpMoveLevel(arg0, arg1, arg2, arg3, 1) != 0)
    {
      return 1;
    }
    if (0)
    {
    }
    if (Pokemon_CanLearnGen2MachineMove(arg0, arg1) != 0)
    {
      return 1;
    }
    if ((arg3 & 2) && (Pokemon_CanLearnMoveByGen1Machine(arg0, arg1) != 0))
    {
      return 1;
    }
    temp_s1 = (u8 *)&D_8009D278[cur + 1];
    temp_a0 = ((PokemonEvolutionEntry *)temp_s1)[-1].preEvolution;
    if (temp_a0 != 0)
    {
      switch (Pokemon_FindEvolutionMethod(temp_a0, arg0, arg2))
      {
        case 0:
          return 0;

        case 1:
          arg2--;

        default:
          break;
      }

      cur = (arg0 = ((PokemonEvolutionEntry *)temp_s1)[-1].preEvolution);
      goto loop_3;
    }
    return 0;
  }
  return 0;
}

s32 Pokemon_IsMoveLegal(s32 arg0, s32 arg1, s32 arg2) {
    return func_80064248(arg0 & 0xFF, arg1 & 0xFF, arg2 & 0xFF, 0xFF);
}


s32 Pokemon_IsMoveLegalGoldSilver(u8 arg0, u8 arg1, u8 arg2) {
    return func_80064248(arg0, arg1, arg2, 4);
}


s32 Pokemon_IsMoveLegalAnyVersion(u8 arg0, u8 arg1, u8 arg2) {
    return func_80064248(arg0, arg1, arg2, 0x7F);
}

s32 func_80064474(arg0, arg1) u8 arg0; u16 arg1; { s32 index = arg0; u8 value; s32 threshold; if ((arg0 > 0) && (arg0 < 0xFC)) { value = D_80098313[index * 22]; if (value == 0xFF) return 0; if (value == 0) return 1; if (value == 0xFE) return 2; threshold = (((arg1 & 0xF000) >> 8) | ((arg1 & 0xF0) >> 4)) & 0xFF; if (value < threshold) return 1; return 2; } return 0; }

u8 Unown_GetLetter(u16 arg0) {
    u8 value = ((arg0 & 0x6000) >> 7) | ((arg0 & 0x600) >> 5) |
               ((arg0 & 0x60) >> 3) | ((arg0 & 6) >> 1);
    return value / 10 + 1;
}

s32 Pokemon_IsShinyDvs(s32 arg0) { s32 *value = &arg0; if (((*value) & 0x2FFF) == 0x2AAA) return 1; return 0; }

s32 HpBar_GetColorClass(u16 arg0, u16 arg1) { s32 value; if (arg0 == 0) return 3; value = ((s32)(arg0 * 0x30) / (s32)arg1) & 0xFFFF; if (value >= 0x18) return 0; if (value >= 0xA) return 1; return 2; }

s32 Pokemon_GetPokerusState(s32 arg0) { s32 temp_v0 = arg0 & 0xFF; s32 *value = &arg0; if (temp_v0 & 0xF) return 1; if (temp_v0 & 0xF0) return 2; return 0; }

s32 func_80064650(arg0, arg1) u16 arg0; u8 arg1; { s32 value = arg1; if (arg0 == 0) return 1; if (value == 0) return 0; if (value & 7) return 2; if (value & 8) return 3; if (value & 0x10) return 4; if (value & 0x20) return 5; return 6; }

s32 func_80064650();
const char *Pokemon_GetStatusText(s32 arg0, s32 arg1) { s32 *p0 = &arg0; s32 *p1 = &arg1; return Text_GetString(0xE, func_80064650((*p0) & 0xFFFF, (*p1) & 0xFF)); } // PORT: was void; callers read v0

s32 Unown_GetDisplaySpecies(s32 arg0) {
    s32 *ptr = &arg0;
    s32 value = *ptr & 0xFF;
    if (value == 1) {
        value = 0xC9;
    } else {
        value = value + 0xFC;
    }
    return value & 0xFFFF;
}

// ModelPreview_RefreshSelection and Icon_LoadForPokemon use this ID for models and icons.
//@src/43700.c
//@src/4CC20.c
u16 Pokemon_GetDisplaySpecies(u8 *mon) {
    u16 result = 252;

    if (((unk_Pokemon_GetDisplaySpecies *)mon)->unk_1E & 1) {
        result = 253;
    } else {
        switch (((unk_Pokemon_GetDisplaySpecies *)mon)->unk_00) {
        case 201:
            result = Unown_GetDisplaySpecies(Unown_GetLetter(((unk_Pokemon_GetDisplaySpecies *)mon)->unk_16) & 0xFF);
            break;
        case 25:
            if (((unk_Pokemon_GetDisplaySpecies *)mon)->unk_1E & 2) {
                result = 279;
            } else {
                result = 25;
            }
            break;
        default:
            if (((unk_Pokemon_GetDisplaySpecies *)mon)->unk_00 > 0 && ((unk_Pokemon_GetDisplaySpecies *)mon)->unk_00 < 252) {
                result = ((unk_Pokemon_GetDisplaySpecies *)mon)->unk_00;
            }
            break;
        }
    }
    return result;
}

extern void *Species_GetName(s32);
char *Pokemon_GetSpeciesName(u8 arg0) {
    void *v;
    v = Species_GetName(arg0);
    if (v) {
        return (char *)v;
    }
    return (char *)&D_800A5160;
}

u8 *Pokemon_GetLearnset(u8 arg0) { s32 index = arg0; if ((arg0 > 0) && (arg0 < 0xFC)) return (u8 *)D_8009D278[index].learnset; return 0; } // PORT: returned the pointer as s32

s32 Pokemon_GetEggHatchCategory(u8 *arg0) { s32 value; if (!(arg0[0x1E] & 1)) return 0; value = arg0[0x1C]; if (value < 6) return 1; if (value < 0xB) return 2; if (value < 0x29) return 3; return 4; }
