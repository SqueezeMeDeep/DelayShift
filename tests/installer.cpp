// SPDX-License-Identifier: GPL-2.0-or-later
#include "../tools/install.hpp"
#include <cassert>
#include <iostream>
#include <fstream>
using namespace setup;
int main() {
    fs::create_directories("plugins");
    fs::path dest = "plugins/DelayShift";
    auto stage = [](const char *label) {
        fs::create_directories("stage/data/media");
        std::ofstream("stage/data/media/example.clock") << label;
        std::ofstream("stage/DelayShift.dll") << label;
    };
    auto get = [](fs::path p) {
        std::string v;
        std::ifstream(p / "DelayShift.dll") >> v;
        return v;
    };
    stage("old");
    commit("stage", dest, "backup");
    assert(!fs::exists("backup") && get(dest) == "old");
    stage("new");
    commit("stage", dest, "backup");
    assert(get(dest) == "new" && get("backup") == "old");
    bool rejected = false;
    try {
        commit("absent", dest, "restore");
    } catch (...) {
        rejected = true;
    }
    assert(rejected && get(dest) == "new" && !fs::exists("restore"));
    rejected = false;
    stage("third");
    try {
        commit("stage", dest, "backup");
    } catch (...) {
        rejected = true;
    }
    assert(rejected && get(dest) == "new" && get("backup") == "old" && get("stage") == "third");
    std::cout << "PASS setup first install, update, backup collision and rollback\n";
}
