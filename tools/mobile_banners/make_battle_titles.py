#!/usr/bin/env python3 -I
"""Draws the chrome battle titles in Portuguese, Korean and Japanese: assets/textures/battle_titles/<title>_<lang>.png.

The titles over the VS, battle prep and battle won screens (POKé CUP, VIOLET GYM BATTLE, SEMIFINAL, CLEAR!...) are pictures
in the game's texture archive. The European and Japanese ROMs have their own, but no ROM has Portuguese or Korean ones,
and the Japanese ROM writes everything in kana. These are the titles in Portuguese and Korean, and the Japanese ones
whose words are written with kanji (the others are kana in any spelling, so they have no picture here).
src/port/localized_textures.cpp (kTitles: which texture each one replaces) shows them with the port's translations.

Usage: tools/mobile_banners/make_battle_titles.py <google/fonts checkout> [out dir]

The words are translation/en.csv's for the same thing (Portuguese gym titles are its GINÁSIO DE ..., without "battle", to
fit); the Japanese ones are the Japanese ROM's own titles spelled with kanji. Nothing is taken from a ROM: the chrome is
make_mobile_banners.py's, as on the Mobile Stadium VS title. Accented capitals are small letters as there.

Fonts (SIL OFL): ofl/barlowcondensed (Portuguese), ofl/blackhansans (Korean), ofl/mplus1p (Japanese). Needs Pillow, numpy.
"""
import pathlib, sys

import numpy as np
from PIL import Image, ImageDraw

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent)) # -I leaves the script's folder out
from make_mobile_banners import SS, vs_title

TITLES = {
    # name: (Portuguese, Korean, Japanese with kanji or None)
    "poke_ball": ("POKé BOLA", "몬스터볼", None),
    "great_ball": ("GRANDE BOLA", "슈퍼볼", None),
    "ultra_ball": ("ULTRA BOLA", "하이퍼볼", None),
    "master_ball": ("BOLA MESTRA", "마스터볼", None),
    "little_cup": ("COPA PEQUENA", "리틀컵", None),
    "poke_cup": ("COPA POKé", "포케컵", None),
    "challenge_cup": ("COPA DESAFIO", "챌린지컵", None),
    "prime_cup": ("COPA SUPREMA", "프라임컵", None),
    "battle": ("BATALHA", "배틀", None),
    "semifinal": ("SEMIFINAL", "준결승", None),
    "final_battle": ("BATALHA FINAL", "결승 배틀", None),
    "clear": ("VITóRIA!", "클리어!", None),
    "event_battle": ("BATALHA DE EVENTO", "이벤트 배틀", None),
    "free_battle": ("BATALHA LIVRE", "자유 배틀", None),
    "edit_rule": ("EDITAR REGRAS", "규칙 편집", None),
    "anything_goes": ("VALE TUDO", "무엇이든 가능", None),
    "skill_test": ("TESTE DE HABILIDADE", "실력 시험", "力を試す"),
    "battle_now": ("BATALHE AGORA!", "지금 바로 배틀!", None),
    "vs_rival": ("VS. RIVAL", "라이벌 대결", "ライバルを倒せ"),
    "violet_gym": ("GINáSIO DE VIOLET", "도라지 체육관 배틀", None),
    "azalea_gym": ("GINáSIO DE AZALEA", "고동 체육관 배틀", None),
    "goldenrod_gym": ("GINáSIO DE GOLDENROD", "금빛 체육관 배틀", None),
    "ecruteak_gym": ("GINáSIO DE ECRUTEAK", "인주 체육관 배틀", None),
    "cianwood_gym": ("GINáSIO DE CIANWOOD", "진청 체육관 배틀", None),
    "olivine_gym": ("GINáSIO DE OLIVINE", "담청 체육관 배틀", None),
    "mahogany_gym": ("GINáSIO DE MAHOGANY", "황토 체육관 배틀", None),
    "blackthorn_gym": ("GINáSIO DE BLACKTHORN", "검은먹 체육관 배틀", None),
    "pewter_gym": ("GINáSIO DE PEWTER", "회색 체육관 배틀", None),
    "cerulean_gym": ("GINáSIO DE CERULEAN", "블루 체육관 배틀", None),
    "vermilion_gym": ("GINáSIO DE VERMILION", "갈색 체육관 배틀", None),
    "celadon_gym": ("GINáSIO DE CELADON", "무지개 체육관 배틀", None),
    "fuchsia_gym": ("GINáSIO DE FUCHSIA", "연분홍 체육관 배틀", None),
    "saffron_gym": ("GINáSIO DE SAFFRON", "노랑 체육관 배틀", None),
    "cinnabar_gym": ("GINáSIO DE CINNABAR", "홍련 체육관 배틀", None),
    "viridian_gym": ("GINáSIO DE VIRIDIAN", "상록 체육관 배틀", None),
    "team_rocket": ("EQUIPE ROCKET", "로켓단", "ロケット団"),
    "elite_four_battle": ("ELITE DOS QUATRO", "사천왕 배틀", "四天王バトル"),
    "elite_four": ("ELITE DOS QUATRO", "사천왕", "四天王"),
    "champion": ("CAMPEãO", "챔피언", None),
    "lance": ("LANCE", "목호", None),
    "red": ("RED", "레드", None),
    "leader": ("LíDER", "관장", None),
    "trainer": ("TREINADOR", "트레이너", None),
}
ROUND2 = {"pt": "R-2", "ko": "R-2", "jp": "裏"}  # the framed mark before the title in round 2 (RD-2, うら)

HEIGHT = 37
MAX_WIDTH = 352  # the widest title of the ROMs (BLACKTHORN GYM BATTLE)
# as the castle cup names (make_castle_cup_titles.py), which share the plates with these: vs_title's settings
STYLES = {
    "pt": dict(font="barlowcondensed/BarlowCondensed-ExtraBold.ttf", condense=0.96),
    "ko": dict(font="blackhansans/BlackHanSans-Regular.ttf"),
    "jp": dict(font="mplus1p/MPLUS1p-Black.ttf", condense=0.88, shear=0.35),
}


def title(text, fonts, lang):
    """The title, cut to its letters: the game centres a picture by its width, which the N64 texture needs in eights."""
    style = dict(STYLES[lang], font=str(fonts / STYLES[lang]["font"]))
    image = Image.fromarray(vs_title(text, size=(MAX_WIDTH, HEIGHT), **style))
    left, _, right, _ = image.getchannel("A").getbbox()
    width = (right - left + 2 + 7) // 8 * 8
    left -= (width - (right - left)) // 2
    return image.crop((left, 0, left + width, HEIGHT))


def round2_mark(text, fonts, lang):
    """The words in a slanted frame with rounded corners, lit from the top left: 80x37 as in the ROMs."""
    w = 80
    style = dict(STYLES[lang], font=str(fonts / STYLES[lang]["font"]), cap=23, baseline=29)
    if lang == "jp":
        style.update(cap=22, baseline=27, condense=1.1)
    out = vs_title(text, size=(w, HEIGHT), **style)
    top, bottom, left, right, r = 1.5, 33.5, 11.5, 67.5, 5.0
    corners = [(right - r, top + r, -90), (right - r, bottom - r, 0), (left + r, bottom - r, 90), (left + r, top + r, 180)]
    points = []
    for cx, cy, start in corners:
        for a in np.radians(np.linspace(start, start + 90, 8)):
            x, y = cx + r * np.cos(a), cy + r * np.sin(a)
            points.append((x + 0.3 * (HEIGHT / 2 - y), y))
    lit, dark = (Image.new("L", (w * SS, HEIGHT * SS), 0) for _ in range(2))
    for i, a in enumerate(points):
        b = points[(i + 1) % len(points)]
        side = lit if i >= 20 or i < 4 else dark  # from the lower left corner's middle to the upper right one's
        ImageDraw.Draw(side).line([(a[0] * SS, a[1] * SS), (b[0] * SS, b[1] * SS)], fill=255, width=SS + 1)
    for side, light in ((dark, 0), (lit, 221)):
        cover = np.asarray(side.resize((w, HEIGHT), Image.BOX))
        on = cover > out[..., 3]
        out[on] = np.stack([np.full_like(cover, light)] * 3 + [cover], -1)[on]
    return out


def main():
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    fonts = pathlib.Path(sys.argv[1]) / "ofl"
    out = pathlib.Path(sys.argv[2]) if len(sys.argv) > 2 else \
        pathlib.Path(__file__).resolve().parents[2] / "assets/textures/battle_titles"
    out.mkdir(parents=True, exist_ok=True)
    for name, texts in TITLES.items():
        for lang, text in zip(("pt", "ko", "jp"), texts):
            if text:
                title(text, fonts, lang).save(out / f"{name}_{lang}.png")
    for lang, text in ROUND2.items():
        Image.fromarray(round2_mark(text, fonts, lang)).save(out / f"round2_{lang}.png")
    print("wrote", out)


if __name__ == "__main__":
    main()
