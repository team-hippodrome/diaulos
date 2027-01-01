#!/usr/bin/env python3
"""Compiles src/port/save_file.cpp alone and checks that a watched save notices other programs' changes only."""
import os, subprocess, tempfile, unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCE = r"""#include "save_file.h"
#include <fstream>
#include <iostream>
#include <thread>
int main(int, char** argv) {
    const std::filesystem::path file = argv[1];
    std::string error;
    auto put = [&](int value) { std::ofstream(file, std::ios::binary) << std::string(32768, char(value)); };
    auto look = [&](Port::SaveFileWatch& w) {
        bool changed = false;
        for (int i = 0; i < 3; i++) { std::this_thread::sleep_for(std::chrono::milliseconds(260)); changed = w.Changed(); }
        return changed;
    };
    auto say = [&](const char* what, bool changed) { std::cout << what << "=" << changed << "\n"; };
    {
        Port::SaveFileWatch w;
        say("starts empty", w.Start(file).empty());
        say("no file", look(w));
        put(1);
        say("a file appears", look(w));
    }
    {
        Port::SaveFileWatch w;
        say("reads the file", w.Start(file).size() == 32768);
        put(1);
        say("same bytes again", look(w));
        std::filesystem::remove(file);
        say("removed", look(w) || w.ChangedNow());
        put(1);
        say("back again", look(w));
        std::vector<uint8_t> own(32768, 2);
        say("writes", Port::WriteProtectedSave(file, own.data(), own.size(), error));
        w.Wrote(own.data(), own.size());
        say("own write", look(w) || w.ChangedNow());
        put(3);
        say("another program's write", look(w));
        put(2);
        say("stays changed", look(w));
    }
    {
        Port::SaveFileWatch w;
        w.Start(file);
        const auto time = std::filesystem::last_write_time(file);
        put(4);
        std::filesystem::last_write_time(file, time);
        say("same time and size", look(w));
        say("compared before a write", w.ChangedNow());
    }
}
"""
EXPECTED = {
    "starts empty": 1, "no file": 0, "a file appears": 1, "reads the file": 1, "same bytes again": 0, "removed": 0,
    "back again": 0, "writes": 1, "own write": 0, "another program's write": 1, "stays changed": 1,
    "same time and size": 0, "compared before a write": 1,
}


class SaveFileWatchTest(unittest.TestCase):
    def test_sees_other_programs_changes_only(self):
        with tempfile.TemporaryDirectory() as tmp:
            source, binary = Path(tmp, "watch.cpp"), Path(tmp, "watch")
            source.write_text(SOURCE)
            subprocess.run([os.environ.get("CXX", "clang++"), "-std=c++20", "-Wall", "-Wno-deprecated-declarations",
                            "-I", ROOT / "src/port", source, ROOT / "src/port/save_file.cpp", "-pthread", "-o", binary], check=True)
            out = subprocess.run([binary, Path(tmp, "red.sav")], check=True, capture_output=True, text=True).stdout
            self.assertEqual(dict((k, int(v)) for k, v in (line.split("=") for line in out.splitlines())), EXPECTED)


if __name__ == "__main__":
    unittest.main()
