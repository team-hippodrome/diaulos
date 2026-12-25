// Written by tools/gen_rules.py from src/port/rules/rules.json. Do not edit.
const RuleSet kRuleSets[] = {
    { "stadium2", "Stadium 2", "The original game's own rules." },
    { "crystal", "Crystal", "Battles as in Pokémon Crystal, outside its Battle Tower. Gold and Silver battle the same way." },
};
const RuleOption kRuleOptions[] = { // id, rule sets (bits), label, detail
    { "one_to_three", 0x1, "1 to 3 turns", "Mostly 2 or 3 turns: losing only 1 is rare (1 in 19)." },
    { "one_to_six", 0x2, "1 to 6 turns", "Each length is equally likely. Rest still costs 2 turns." },
    { "lost", 0x1, "Lost when the stat changes", "A move that changes the stat works it out anew without the cut." },
    { "stay", 0x2, "They stay", "Burn keeps Attack halved and paralysis keeps Speed at a quarter, even after a move changes that stat." },
    { "both", 0x1, "Dragon Fang and Dragon Scale", "Either one adds 10%." },
    { "dragon_scale", 0x2, "Dragon Scale", "Only the Dragon Scale adds 10%. The Dragon Fang does nothing." },
    { "not_taken", 0x1, "Not taken", "The battle is over before the recoil." },
    { "taken", 0x2, "Taken", "The user is hurt as always, and can faint from it." },
    { "exploder_loses", 0x1, "Whoever exploded loses", "Self-Destruct and Explosion lose the battle for their user. Anything else is a draw." },
    { "draw", 0x2, "A draw", "Always a draw, after Explosion too. Against the game, a draw counts as a loss." },
    { "fails", 0x1, "It fails", "Nothing changes." },
    { "raises_attack_2", 0x2, "Attack rises 2 stages", "The game says that it failed, but Attack goes up 2 stages at no cost." },
};
const Rule kRules[] = { // id, title, options (first, count)
    { "sleep.length", "Length of sleep", 0, 2 },
    { "status.stat_cuts", "Burn and paralysis cuts", 2, 2 },
    { "items.dragon_boost", "Item for Dragon moves", 4, 2 },
    { "recoil.winning_hit", "Recoil on the winning hit", 6, 2 },
    { "end.both_last_faint", "Both last Pokémon faint", 8, 2 },
    { "moves.belly_drum_low_hp", "Belly Drum at half HP or less", 10, 2 },
};
