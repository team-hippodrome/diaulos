// Says one line with a UTAU voicebank, without the game (src/port/announcer_utau.cpp). From the diaulos checkout:
//   clang++ -std=c++20 -O2 -Isrc/port tools/announcer/speak_utau.cpp src/port/announcer_utau.cpp -lSDL3 -o /tmp/speak_utau
//   /tmp/speak_utau <voicebank folder> <en|jp> "Oh, it's Pikachu!" out.wav
#include <cstdio>
#include <fstream>
#include <iterator>

#include "announcer_voice.h"
#include "app_file.h"

bool Port::ReadAppFile(const std::string& path, std::string& out, std::string*) {
    std::ifstream in(path, std::ios::binary);
    out.assign(std::istreambuf_iterator<char>(in), {});
    return in.good() || in.eof();
}

int main(int argc, char** argv) {
    if (argc != 5) {
        fprintf(stderr, "usage: speak_utau <voicebank folder> <en|jp> <text> <out.wav>\n");
        return 2;
    }
    const std::string error = Port::SpeakWithUtauVoice(argv[3], argv[2], argv[1], argv[4]);
    if (!error.empty()) fprintf(stderr, "%s\n", error.c_str());
    return error.empty() ? 0 : 1;
}
