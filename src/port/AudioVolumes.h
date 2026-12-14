/**
 * Per-game volume profiles for the webOS port. Keep these separate from
 * Plus.ini and Settings.ini, which the engine rewrites itself.
 */
#ifndef SWM_AUDIO_VOLUMES_H
#define SWM_AUDIO_VOLUMES_H

#include "IniEdit.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <fstream>
#include <map>
#include <mutex>
#include <string>
#include <utility>

namespace swm
{
struct AudioVolume {
    int music = 80;
    int effects = 100;
    bool operator==(const AudioVolume &other) const { return music == other.music && effects == other.effects; }
};

class AudioVolumes
{
public:
    static constexpr std::array<const char *, 5> games = { "mania", "sonic1", "sonic2", "soniccd", "nexus" };

    AudioVolumes(std::string path, const std::string &engineSettings) : path_(std::move(path))
    {
        const auto initial = ReadSection(engineSettings, "Audio");
        defaults_.music = ReadPercent(initial, "streamVolume", 80, 100);
        defaults_.effects = ReadPercent(initial, "sfxVolume", 100, 100);
        const auto saved = ReadSection(path_, "Volumes");
        enabled_ = !saved.empty();
        defaults_.music = ReadPercent(saved, "defaultMusic", defaults_.music);
        defaults_.effects = ReadPercent(saved, "defaultEffects", defaults_.effects);
        profiles_.fill(defaults_);
        for (std::size_t i = 0; i < games.size(); ++i) {
            profiles_[i].music = ReadPercent(saved, std::string(games[i]) + ".music", defaults_.music);
            profiles_[i].effects = ReadPercent(saved, std::string(games[i]) + ".effects", defaults_.effects);
        }
    }

    static int Index(const std::string &game)
    {
        for (std::size_t i = 0; i < games.size(); ++i)
            if (game == games[i])
                return static_cast<int>(i);
        return -1;
    }

    AudioVolume Defaults() const { return defaults_; }

    // Only the server writes; the engine's frame callback reads a snapshot.
    bool Get(int index, AudioVolume &volume) const
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (index < 0 || index >= static_cast<int>(games.size()))
            return false;
        volume = profiles_[static_cast<std::size_t>(index)];
        return enabled_;
    }

    bool Set(int index, AudioVolume volume, std::string *error)
    {
        if (index < 0 || index >= static_cast<int>(games.size()) ||
            volume.music < 0 || volume.music > 100 || volume.effects < 0 || volume.effects > 100)
            return false;
        std::lock_guard<std::mutex> writer(writeMutex_);
        std::array<AudioVolume, games.size()> next;
        {
            std::lock_guard<std::mutex> lock(mutex_);
            next = profiles_;
        }
        next[static_cast<std::size_t>(index)] = volume;
        IniValues keys = { { "defaultMusic", std::to_string(defaults_.music) },
                           { "defaultEffects", std::to_string(defaults_.effects) } };
        for (std::size_t i = 0; i < games.size(); ++i) {
            keys.emplace_back(std::string(games[i]) + ".music", std::to_string(next[i].music));
            keys.emplace_back(std::string(games[i]) + ".effects", std::to_string(next[i].effects));
        }
        if (!UpdateIniFile(path_, "", "Volumes", keys, error))
            return false;
        {
            std::lock_guard<std::mutex> lock(mutex_);
            profiles_ = next;
            enabled_ = true;
        }
        return true;
    }

private:
    static std::string Trim(const std::string &s)
    {
        const auto begin = s.find_first_not_of(" \t\r\n");
        if (begin == std::string::npos)
            return {};
        return s.substr(begin, s.find_last_not_of(" \t\r\n") - begin + 1);
    }

    static std::map<std::string, std::string> ReadSection(const std::string &path, const std::string &section)
    {
        std::ifstream in(path);
        std::map<std::string, std::string> values;
        std::string line, current;
        while (std::getline(in, line)) {
            line = Trim(line);
            if (line.empty() || line[0] == ';' || line[0] == '#')
                continue;
            if (line.front() == '[' && line.back() == ']') {
                current = Trim(line.substr(1, line.size() - 2));
                continue;
            }
            const auto eq = line.find('=');
            if (current == section && eq != std::string::npos)
                values[Trim(line.substr(0, eq))] = Trim(line.substr(eq + 1));
        }
        return values;
    }

    static int ReadPercent(const std::map<std::string, std::string> &values, const std::string &key,
                           int fallback, int scale = 1)
    {
        const auto found = values.find(key);
        if (found == values.end())
            return fallback;
        try {
            std::size_t used = 0;
            const double n = std::stod(found->second, &used) * scale;
            if (used == found->second.size() && std::isfinite(n))
                return static_cast<int>(std::lround(std::clamp(n, 0.0, 100.0)));
        }
        catch (const std::exception &) {}
        return fallback;
    }

    const std::string path_;
    AudioVolume defaults_;
    std::array<AudioVolume, games.size()> profiles_{};
    bool enabled_ = false;
    mutable std::mutex mutex_;
    std::mutex writeMutex_;
};
} // namespace swm

#endif
