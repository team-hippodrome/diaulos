#!/usr/bin/env python3 -I
"""Writes src/port/gb_gen2_layouts.inc: how a Japanese or Korean Gold/Silver/Crystal save maps onto the western one that
the US Stadium 2 reads, field by field, from the games' disassemblies.

Usage: tools/gb_layout/gen_gen2_layouts.py <out.inc> PAIR...
  PAIR = <C name>:<cartridge repo>:<define>:<western repo>:<define>
  e.g.  kJapaneseGoldSilver:/src/pokesilver:_GOLD:/src/pokegold:_GOLD
  The cartridge repos "korean" and "japanese-crystal" derive Korean Gold/Silver and Japanese Crystal from the
  western one (no disassembly exists; see korean_layout() and japanese_crystal_layout()).

Repos are pret-style disassemblies (pret/pokegold, pret/pokecrystal; Japanese Gold/Silver: Narishma-gb/pokesilver).
Nothing in them is built or run: tools/gb_layout/rgbds_layout.py reads ram/*.asm and the constants with a small
RGBDS evaluator, and layout.link places the SRAM sections.

Every save field the western layout has is matched by its label:
  - same size on both sides: copied as it is (neighbouring copies are merged);
  - a name (…Name, …Nickname, …OT, …Author) of a different size: converted by name (a trainer name holds 7 letters,
    a nickname 10);
  - the structures with their own conversion (party, PC boxes, box names, mail messages, Magikarp record, the
    daylight-saving fields only the western games have): listed as offsets for gb_gen2_save.cpp.
Anything else that differs stops the generator, so a layout difference is never silently copied.
"""
import os
import re
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))


def layout(repo, define):
    out = subprocess.run([sys.executable, "-I", os.path.join(HERE, "rgbds_layout.py"), repo, "--define", define],
                         capture_output=True, text=True, check=True).stdout
    secs, labels = {}, {}
    for line in out.splitlines():
        a = line.split("\t")
        if a[0] == "SECTION":
            secs[a[1]] = int(a[2], 16)
        else:
            labels[a[0]] = (a[1], int(a[2], 16))
    base = {}
    bank = addr = None
    for raw in open(os.path.join(repo, "layout.link"), encoding="utf-8"):
        line = raw.split(";")[0].strip()
        m = re.match(r"^SRAM\s+\$([0-9a-fA-F]+)", line)
        if m:
            bank, addr = int(m.group(1), 16), 0xA000
            continue
        if re.match(r"^(ROM0|ROMX|VRAM|WRAM0|WRAMX|HRAM|OAM)\b", line):
            bank = None
            continue
        if bank is None:
            continue
        m = re.match(r"^org\s+\$([0-9a-fA-F]+)", line)
        if m:
            addr = int(m.group(1), 16)
            continue
        m = re.match(r'^"([^"]+)"', line)
        if m:
            base[m.group(1)] = bank * 0x2000 + (addr - 0xA000)
            addr += secs.get(m.group(1), 0)
    sram = {n: base[s] + o for n, (s, o) in labels.items() if s in base}

    def wmap(start, end, saved):
        sec, s0 = labels[start]
        e = labels[end][1]
        for n, (s, o) in labels.items():
            if s == sec and s0 <= o <= e and n.startswith("w"):
                sram.setdefault(n, sram[saved] + o - s0)
    wmap("wPlayerData", "wPlayerDataEnd", "sPlayerData")
    wmap("wCurMapData", "wCurMapDataEnd", "sCurMapData")
    wmap("wPokemonData", "wPokemonDataEnd", "sPokemonData")
    return sram


def spans(sram):
    offsets = sorted(set(sram.values()))
    nxt = {a: b for a, b in zip(offsets, offsets[1:])}
    return {n: (o, nxt.get(o, o) - o) for n, o in sram.items()}


def canonical(names):
    """Of several labels at one offset, the one that names the field (not a struct start or end marker)."""
    def rank(n):
        bad = n.endswith("End") or n.endswith("BoxEnd") or re.search(r"(Data|Data\d)$", n) is not None
        return (bad, len(n))
    return sorted(names, key=rank)[0]


NAME = re.compile(r"(Name|Nickname|OT|Author)$")
# Fields gb_gen2_save.cpp converts itself, and scratch space that only matters while the game runs.
SPECIAL = [r"^sGameDataEnd$", r"^wParty(Count|Species|End|Mon)", r"^wBoxNames$", r"^wDST", r"^wBestMagikarpLength", r"Mail",
           r"^sMailbox\d", r"^sPlayerData\d$", r"^sCheckValue"]
# Same structure on both sides, followed by padding of a different size: the western length is copied.
SAME_STRUCT = {"sMysteryGiftTrainer"}  # 1 + 6 * (species, level, 4 moves) + 1; Japanese G/S pad it with 5 bytes
SCRATCH_AFTER = "wMagikarpRecordHoldersName"  # the rest of wPokemonData is link/battle scratch (a union)


# Korean Gold/Silver is a one-off localization of the western Gold/Silver (not of the Japanese games, and not part
# of any shared Asian release). It has no disassembly. Its save is the
# western one with these differences, read from the
# Korean ROM's own save code (SavePlayerData/SaveBackup*/SaveBackupChecksum copy and sum the blocks with literal
# addresses: player data 0x891 bytes, map data 0x32, Pokemon data 0x4DF) and from where the Korean code addresses each
# WRAM field compared with the same code in the US ROM:
#   - no daylight-saving block (wDSTBackupDay..wDST, 6 bytes), 2 fewer padding bytes before wTimeOfDayPal, 32 fewer
#     after wTradeFlags (ds 33 -> ds 1), 1 fewer after wHappinessStepCount, 3 fewer before wLuckyNumberShowFlag
#     (ds 22 -> ds 19), 2 fewer after wLastSpawnMapNumber;
#   - box names of 17 bytes (8 two-byte letters), default 박스N;
#   - names are 11 bytes as in the western games, but in the Korean character set (two bytes per Hangul);
#   - mail of 79 bytes (a 65-byte message), so everything after the mail in SRAM bank 0 sits 0x400 later;
#   - the Magikarp record in millimetres, like the Japanese games.
# These match every Korean offset PKHeX lists (SAV2Offsets.LoadOffsetsKorean).
KOREAN_MAIL = 79


def korean_layout(western):
    L = western
    rules = [  # [start, end) in western offsets -> delta, or None for bytes the Korean save doesn't have
        (0x0BE2, 0x0C6B, 0x400),
        (0x2000, L["wDSTBackupDay"], 0),
        (L["wDSTBackupDay"], L["wGameTimeCap"], None),
        (L["wGameTimeCap"], L["wUnusedReanchorBGMapFlags"] + 1, -6),
        (L["wUnusedReanchorBGMapFlags"] + 1, L["wTimeOfDayPal"], None),
        (L["wTimeOfDayPal"], L["wTradeFlags"] + 1, -8),
        (L["wTradeFlags"] + 1, L["wMooMooBerries"] - 1, None),
        (L["wMooMooBerries"] - 1, L["wBoxNames"] + 1, -40),
        (L["wBoxNames"] + 1, L["wBoxNames"] + 14 * 9, None),  # converted by gb_gen2_save.cpp
        (L["wBoxNames"] + 14 * 9, L["wHappinessStepCount"] + 1, -40 + 14 * 8),
        (L["wHappinessStepCount"] + 1, L["wParkBallsRemaining"], None),
        (L["wParkBallsRemaining"], L["wPhoneList"] + 11 + 19, 71),
        (L["wPhoneList"] + 11 + 19, L["wLuckyNumberShowFlag"], None),
        (L["wLuckyNumberShowFlag"], L["wLastSpawnMapNumber"] + 1, 68),
        (L["wLastSpawnMapNumber"] + 1, L["wWarpNumber"], None),
        (L["wWarpNumber"], 0x4000, 66),
        (0x4000, 0x8000, 0),
    ]
    cart = {}
    for n, o in western.items():
        for lo, hi, d in rules:
            if lo <= o < hi:
                if d is not None:
                    cart[n] = o + d
                break
    for n in list(cart):
        if "Mail" in n or n.startswith("sMailbox") or n.startswith("sBackupMailbox"):
            del cart[n]
    for k in range(6):
        cart["sPartyMon%dMail" % (k + 1)] = 0x600 + k * KOREAN_MAIL
        cart["sPartyMon%dMailBackup" % (k + 1)] = 0x600 + (6 + k) * KOREAN_MAIL
    cart["sMailboxCount"] = 0x600 + 12 * KOREAN_MAIL
    cart["sBackupMailboxCount"] = cart["sMailboxCount"] + 1 + 10 * KOREAN_MAIL
    for k in range(10):
        cart["sMailbox%d" % (k + 1)] = cart["sMailboxCount"] + 1 + k * KOREAN_MAIL
        cart["sMailbox%dBackup" % (k + 1)] = cart["sBackupMailboxCount"] + 1 + k * KOREAN_MAIL
    cart["sPartyMon1MailAuthor"] = cart["sPartyMon1Mail"] + KOREAN_MAIL - 14
    # millimetres in two bytes where the western games keep feet and inches
    cart["wBestMagikarpLength"] = cart.pop("wBestMagikarpLengthFeet")
    cart.pop("wBestMagikarpLengthInches")
    return cart


# Japanese Crystal has no disassembly either. Compared with US Crystal (pret/pokecrystal), the Japanese ROM's code
# addresses every WRAM field at a shift that changes only where a name is (6 bytes instead of 11), at the
# daylight-saving bytes (5 fewer), at the box names (9 boxes) and after the party (10 more bytes before the Pokedex);
# its save code copies player data 0x7DF bytes, map data 0x32, Pokemon data 0x2C9 to the same SRAM addresses as
# Japanese Gold/Silver, and mirrors them at 0x7200 (bank 3). Mail, Mystery Gift, the boxes and their address table
# (ROM 0xE92B) are as in Japanese Gold/Silver. The RTC flags and lucky number sit at 0xC80/0xC90 (code at
# ROM 0x14B69-0x15123 and the Mystery Gift/RTC routines, matched against the same code in US Crystal). Its Crystal
# data (player gender) is at 0x8000 (SRAM bank 4), where US Crystal keeps it at 0x3E3D. PKHeX's Japanese Crystal
# offsets (SAV2Offsets.LoadOffsetsJapanese) all agree.
def japanese_crystal_layout(western):
    L = western
    rules = [
        (0x0BE2, L["sMysteryGiftPartnerName"] + 1, -146),
        (L["sMysteryGiftUnusedFlag"], L["sBackupMysteryGiftItemEnd"], -151),
        (L["sRTCStatusFlags"], L["sRTCStatusFlags"] + 1, 0x20),
        (L["sLuckyNumberDay"], L["sLuckyNumberDay"] + 3, 0x28),
        (0x2000, L["wMomsName"], 0),
        (L["wMomsName"], L["wRivalName"], -5),
        (L["wRivalName"], L["wRedsName"], -10),
        (L["wRedsName"], L["wGreensName"], -15),
        (L["wGreensName"], L["wSavedAtLeastOnce"], -20),
        (L["wSavedAtLeastOnce"], L["wRTC"] + 4, -25),
        (L["wRTC"] + 4, L["wGameTime"], None),
        (L["wGameTime"], L["wBoxNames"] + 1, -30),
        (L["wBoxNames"] + 1, L["wBoxNames"] + 14 * 9, None),  # converted by gb_gen2_save.cpp
        (L["wBoxNames"] + 14 * 9, L["wPokedexCaught"], -75),
        (L["wPokedexCaught"], L["wBreedMon1OT"], -125),
        (L["wBreedMon1OT"], L["wBreedMon1"], -130),
        (L["wBreedMon1"], L["wBreedMon2OT"], -135),
        (L["wBreedMon2OT"], L["wBreedMon2"], -140),
        (L["wBreedMon2"], L["wEggMonOT"], -145),
        (L["wEggMonOT"], L["wEggMon"], -150),
        (L["wEggMon"], L["wMagikarpRecordHoldersName"] + 1, -155),
        (L["wMagikarpRecordHoldersName"] + 1, L["wPokemonDataEnd"] + 1, -160),
        (L["sChecksum"], L["sBox"] + 1, 0),
        (0x3E3D, 0x3E44, 0x8000 - 0x3E3D),  # sCrystalData
        (0x4000, 0x8000, 0),
    ]
    cart = {}
    for n, o in western.items():
        for lo, hi, d in rules:
            if lo <= o < hi:
                if d is not None:
                    cart[n] = o + d
                break
    for n in list(cart):
        if "Mail" in n or n.startswith("sMailbox") or n.startswith("sBackupMailbox") or re.match(r"^sBox\d", n):
            del cart[n]
    mail = 42
    for k in range(6):
        cart["sPartyMon%dMail" % (k + 1)] = 0x600 + k * mail
        cart["sPartyMon%dMailBackup" % (k + 1)] = 0x600 + (6 + k) * mail
    cart["sMailboxCount"] = 0x600 + 12 * mail
    cart["sBackupMailboxCount"] = cart["sMailboxCount"] + 1 + 10 * mail
    for k in range(10):
        cart["sMailbox%d" % (k + 1)] = cart["sMailboxCount"] + 1 + k * mail
        cart["sMailbox%dBackup" % (k + 1)] = cart["sBackupMailboxCount"] + 1 + k * mail
    cart["sPartyMon1MailAuthor"] = cart["sPartyMon1Mail"] + 0x21
    for k, o in enumerate([0x4000, 0x454A, 0x4A94, 0x4FDE, 0x5528, 0x5A72, 0x6000, 0x654A, 0x6A94]):
        cart["sBox%d" % (k + 1)] = o
    for n, o in western.items():  # the party: converted by gb_gen2_save.cpp
        if L["wPartyCount"] < o < L["wPokedexCaught"]:
            cart.pop(n, None)
    cart["sGameDataEnd"] = L["wPokemonDataEnd"] - 160
    cart["_crystal_data_end"] = 0x8007
    cart["sBackupOptions"] = 0x7200
    cart["wBestMagikarpLength"] = cart.pop("wBestMagikarpLengthFeet")
    cart.pop("wBestMagikarpLengthInches")
    return cart


# Western fields followed by padding the Korean save doesn't have: the Korean (shorter) length is copied.
KOREAN_PADDED = {"wRTC", "wUnusedReanchorBGMapFlags", "wTradeFlags", "wHappinessStepCount", "wPhoneList", "wLastSpawnMapNumber"}


def pair(cart_repo, cart_def, western_repo, western_def):
    western = layout(western_repo, western_def)
    korean = cart_repo == "korean"
    derived = {"korean": korean_layout, "japanese-crystal": japanese_crystal_layout}.get(cart_repo)
    cart = derived(western) if derived else layout(cart_repo, cart_def)
    cs, isp = spans(cart), spans(western)
    regions = [(western["sOptions"], western["sChecksum"]),
               (western["sPartyMail"], western["sBackupMysteryGiftItemEnd"])]
    if "sCrystalData" in western and "sCrystalData" in cart:
        regions.append((western["sCrystalData"], western["sCrystalData"] + 7))  # the player's gender and friends
    scratch = (western[SCRATCH_AFTER] + isp[SCRATCH_AFTER][1], western["wPokemonDataEnd"])
    by_offset = {}
    for n, o in western.items():
        by_offset.setdefault(o, []).append(n)
    copies, names, problems = [], [], []
    for lo, hi in regions:
        for o in sorted(by_offset):
            if not lo <= o < hi or scratch[0] <= o < scratch[1]:
                continue
            n = canonical([x for x in by_offset[o] if isp[x][1] > 0] or by_offset[o])
            size = isp[n][1]
            if size == 0 or any(re.search(p, n) for p in SPECIAL):
                continue
            if korean and n in cs and NAME.search(n):
                names.append((cs[n][0], o, cs[n][1], size, 10 if n.endswith("Nickname") else 7, n))
            elif n in cs and (cs[n][1] == size or (n in SAME_STRUCT and cs[n][1] >= size)):
                copies.append([cs[n][0], o, size, n])
            elif derived and n in KOREAN_PADDED and n in cs and cs[n][1] < size:
                copies.append([cs[n][0], o, cs[n][1], n])
            elif n in cs and NAME.search(n):
                trainer = not n.endswith("Nickname")
                names.append((cs[n][0], o, cs[n][1], size, 7 if trainer else 10, n))
            else:
                problems.append("%s: western 0x%04X (%d bytes), cartridge %s" % (
                    n, o, size, "0x%04X (%d bytes)" % cs[n] if n in cs else "missing"))
    if problems:
        raise SystemExit("unmatched fields:\n  " + "\n  ".join(problems))
    merged = []
    for c in sorted(copies, key=lambda c: c[1]):
        if merged and merged[-1][0] + merged[-1][2] == c[0] and merged[-1][1] + merged[-1][2] == c[1]:
            merged[-1][2] += c[2]
        else:
            merged.append(list(c))

    def mails(sram):
        out = []
        for n in sorted((n for n in sram if re.match(r"^s(PartyMon\d+Mail(Backup)?|Mailbox\d+(Backup)?)$", n)), key=lambda n: sram[n]):
            out.append((sram[n], n))
        return out
    cm, im = mails(cart), mails(western)
    assert [n for _, n in cm] == [n for _, n in im][:len(cm)] and len(cm) == len(im), "mail lists differ"

    def boxes(sram):
        out, k = [], 1
        while "sBox%d" % k in sram:
            out.append(sram["sBox%d" % k])
            k += 1
        return out
    special = {}
    for side, s, sp in (("cart", cart, cs), ("western", western, isp)):
        special[side] = {
            "gameData": s["sGameData"], "gameDataEnd": s["sGameDataEnd"], "checksum": s["sChecksum"],
            "checkValue1": s["sCheckValue1"], "checkValue2": s["sCheckValue2"],
            "curBox": s["wCurBox"], "boxNames": s["wBoxNames"], "party": s["wPartyCount"],
            "currentBox": s["sBox"], "boxes": boxes(s),
            "magikarp": s.get("wBestMagikarpLength", s.get("wBestMagikarpLengthFeet")),
            "magikarpInMm": 1 if "wBestMagikarpLength" in s else 0,
            "mailAuthorOffset": s["sPartyMon1MailAuthor"] - s["sPartyMon1Mail"],
            "mails": [o for o, _ in (cm if side == "cart" else im)],
            "backupOptions": s.get("sBackupOptions", 0),
            "rtcFlags": s["sRTCStatusFlags"], "luckyNumber": s["sLuckyNumberDay"],
        }
    return merged, names, special


def emit(name, merged, names, special):
    c, i = special["cart"], special["western"]
    lines = ["static const Gen2Copy %sCopies[] = {" % name]
    for cart, western, size, label in merged:
        lines.append("    {0x%04X, 0x%04X, %d}, // %s" % (cart, western, size, label))
    lines += ["};", "static const Gen2Name %sNames[] = {" % name]
    for cart, western, cl, il, mx, label in names:
        lines.append("    {0x%04X, 0x%04X, %d, %d, %d}, // %s" % (cart, western, cl, il, mx, label))
    lines += ["};"]

    def side(s):
        boxes = ", ".join("0x%04X" % b for b in s["boxes"])
        mails = ", ".join("0x%04X" % m for m in s["mails"])
        return ("{0x%04X, 0x%04X, 0x%04X, 0x%04X, 0x%04X, 0x%04X, 0x%04X, 0x%04X, 0x%04X, %d, {%s}, 0x%04X, %d, %d, {%s}, 0x%04X, 0x%04X, 0x%04X}"
                % (s["gameData"], s["gameDataEnd"], s["checksum"], s["checkValue1"], s["checkValue2"], s["curBox"],
                   s["boxNames"], s["party"], s["currentBox"], len(s["boxes"]), boxes, s["magikarp"],
                   s["magikarpInMm"], s["mailAuthorOffset"], mails, s["backupOptions"], s["rtcFlags"], s["luckyNumber"]))
    lines += ["static const Gen2Pair %s = {" % name,
              "    %s," % side(c),
              "    %s," % side(i),
              "    %sCopies, sizeof(%sCopies) / sizeof(%sCopies[0])," % (name, name, name),
              "    %sNames, sizeof(%sNames) / sizeof(%sNames[0])," % (name, name, name),
              "};", ""]
    return lines


def main(argv):
    if len(argv) < 3:
        raise SystemExit(__doc__)
    out = ["// Generated by tools/gb_layout/gen_gen2_layouts.py from the Gold/Silver/Crystal disassemblies; see there.", ""]
    for spec in argv[2:]:
        name, cr, cd, ir, idf = spec.split(":")
        merged, names, special = pair(cr, cd, ir, idf)
        out += emit(name, merged, names, special)
    with open(argv[1], "w", encoding="utf-8") as f:
        f.write("\n".join(out))
    print("wrote", argv[1])


if __name__ == "__main__":
    main(sys.argv)
