#pragma once
// Which of the eight supported languages (en, es, jp, pt, de, ko, fr, it) the player's system asks for:
//  1. the first entry of the system's ordered preferred-language list that is one of them, region left aside
//     (es-MX is es, pt-BR is pt);
//  2. when none is, the first entry whose speakers Unicode CLDR says can use one of them (Catalan is es);
//  3. "" otherwise: the port is in English, and the launcher has a language menu.
#include <string>
#include <vector>

namespace Port {

// The system's preferred languages, most wanted first, as locales ("es-MX", "ja_JP.UTF-8")
std::vector<std::string> PreferredLocales();

// Steps 1 to 3 above on a list of locales
std::string SupportedLanguage(const std::vector<std::string>& locales);

// Both, worked out once. PORT_LOCALE=<locale[,locale...]> stands in for the system's list.
const std::string& SystemLanguage();

} // namespace Port
