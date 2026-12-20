// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include <filesystem>
#include <stdexcept>
namespace setup {
namespace fs = std::filesystem;
// Keep the previous plugin outside OBS's scan directory. Rename on the
// same volume so no partial installation is visible to the loader.
inline void commit(const fs::path &stage, const fs::path &dest, const fs::path &backup) {
    if (fs::exists(backup))
        throw std::runtime_error("Backup already exists");
    bool previous = fs::exists(dest);
    if (previous) {
        if (!fs::is_directory(dest) || fs::is_symlink(dest))
            throw std::runtime_error("Unexpected plugin path");
        fs::rename(dest, backup);
    }
    try {
        fs::rename(stage, dest);
    } catch (...) {
        if (previous && !fs::exists(dest))
            fs::rename(backup, dest);
        throw;
    }
}
} // namespace setup
