#pragma once
#include "Game3D.h"
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <sstream>
#include <string>
#ifdef _WIN32
#include <windows.h>
#endif

namespace galaga {
inline std::filesystem::path rogueProfilePath() {
#ifdef _WIN32
    const wchar_t* local = _wgetenv(L"LOCALAPPDATA");
    return (local ? std::filesystem::path(local) : std::filesystem::temp_directory_path()) / L"VGI" /
           L"Galaga3D-Rogue" / L"profile.v1";
#else
    const char* home = std::getenv("HOME");
    return (home ? std::filesystem::path(home) : std::filesystem::temp_directory_path()) /
           ".local/share/Galaga3D-Rogue/profile.v1";
#endif
}

inline std::uint32_t profileChecksum(const std::string& text) {
    std::uint32_t hash = 2166136261u;
    for (unsigned char c : text) {
        hash = (hash ^ c) * 16777619u;
    }
    return hash;
}

inline bool loadRogueProfile(Game3D& game, const std::filesystem::path& file) noexcept {
    try {
        std::error_code error;
        if (!std::filesystem::exists(file, error) || std::filesystem::file_size(file, error) > 4096) {
            return false;
        }
        std::ifstream input(file, std::ios::binary);
        std::string header, payload;
        std::getline(input, header);
        std::getline(input, payload);
        std::uint32_t checksum = 0;
        if (header != "GALAGA_ROGUE_PROFILE_1" || !(input >> checksum) ||
            checksum != profileChecksum(payload)) {
            return false;
        }
        PlayerProfile profile;
        int record = 0;
        std::istringstream values(payload);
        if (!(values >> profile.credits >> profile.unlockedSkins >> profile.bestLevel >> profile.runs >>
              profile.spins >> profile.pity >> profile.rngState >> record >> profile.selectedSkins[0] >>
              profile.selectedSkins[1] >> profile.selectedSkins[2])) {
            return false;
        }
        // Los perfiles de la demo anterior terminan en la tercera pintura.
        // El progreso ocupa las mismas posiciones en ambas versiones.
        values >> std::ws;
        if (!values.eof()) {
            int difficulty = 0;
            if (!(values >> profile.audio.music >> profile.audio.effects >> profile.audio.muted >>
                  difficulty)) {
                return false;
            }
            if (profile.audio.music < 0 || profile.audio.music > 100 || profile.audio.effects < 0 ||
                profile.audio.effects > 100 ||
                (difficulty != int(Difficulty::Normal) && difficulty != int(Difficulty::Hard))) {
                return false;
            }
            profile.difficulty = static_cast<Difficulty>(difficulty);
            values >> std::ws;
            if (!values.eof()) {
                return false;
            }
        }
        if (profile.credits < 0 || profile.credits > 1000000000 || profile.bestLevel < 0 ||
            profile.bestLevel > 1000000 || profile.runs < 0 || profile.spins < 0 || profile.pity < 0 ||
            profile.pity > 2 || record < 0) {
            return false;
        }
        profile.unlockedSkins = (profile.unlockedSkins & ((1u << Game3D::SkinCount) - 1u)) | 1u;
        for (int& skin : profile.selectedSkins) {
            if (skin < 0 || skin >= Game3D::SkinCount || !(profile.unlockedSkins & (1u << skin))) {
                skin = 0;
            }
        }
        if (!profile.rngState) {
            profile.rngState = 0xA17E5u;
        }
        profile.revision = 0;
        game.profile = profile;
        game.bestScore = record;
        return true;
    } catch (...) {
        return false;
    }
}

inline bool saveRogueProfile(const Game3D& game, const std::filesystem::path& file) noexcept {
    try {
        std::error_code error;
        std::filesystem::create_directories(file.parent_path(), error);
        if (error) {
            return false;
        }
        const auto& p = game.profile;
        std::ostringstream data;
        data << p.credits << ' ' << p.unlockedSkins << ' ' << p.bestLevel << ' ' << p.runs << ' ' << p.spins
             << ' ' << p.pity << ' ' << p.rngState << ' ' << game.bestScore << ' ' << p.selectedSkins[0]
             << ' ' << p.selectedSkins[1] << ' ' << p.selectedSkins[2] << ' ' << p.audio.music << ' '
             << p.audio.effects << ' ' << p.audio.muted << ' ' << int(p.difficulty);
        const std::string payload = data.str();
        const auto temporary = std::filesystem::path(file.wstring() + L".tmp");
        {
            std::ofstream output(temporary, std::ios::binary | std::ios::trunc);
            output << "GALAGA_ROGUE_PROFILE_1\n" << payload << '\n' << profileChecksum(payload) << '\n';
            output.flush();
            if (!output) {
                return false;
            }
        }
#ifdef _WIN32
        return MoveFileExW(temporary.c_str(), file.c_str(),
                           MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0;
#else
        std::filesystem::rename(temporary, file, error);
        return !error;
#endif
    } catch (...) {
        return false;
    }
}
}
