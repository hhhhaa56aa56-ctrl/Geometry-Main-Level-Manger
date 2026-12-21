// Pure C++ data layer (no Geode dependency). Stores the editable main-levels / songs lists
// in two small text files so they can also be edited by hand.
#pragma once
#include <string>
#include <vector>

namespace mlm {

struct LevelEntry {
    int id = 0;                       // 1..22 = original main levels, >= 90001 = custom levels
    bool builtin = false;
    bool show = true;                 // visible on the main levels screen
    bool deleted = false;             // custom levels only: removed from the list
    std::string name;                 // empty = keep the original
    std::string desc;                 // empty = keep the original
    std::string difficulty = "Default";
    int stars = -1;                   // -1 = keep the original
    int song = -1;                    // audio track id, -1 = keep the original
    int coins = -1;                   // -1 = keep the original
    int length = -1;                  // 0 tiny .. 4 XL, -1 = keep the original
    std::string file;                 // custom: level data file inside <save>/levels
    int cloneOf = 0;                  // custom: copy the level data of this main level
};

struct SongEntry {
    int id = 0;                       // audio track id: 0..21 original, >= 1000 custom
    bool builtin = false;
    bool deleted = false;             // custom: removed
    std::string title;                // empty = keep the original title
    std::string file;                 // empty = keep the original file; relative to <save>/songs, or absolute
};

constexpr int kFirstCustomLevelId = 90001;
constexpr int kFirstCustomSongId = 1000;

const char* originalLevelName(int id);          // "" if unknown
const std::vector<std::string>& difficultyNames();
const std::vector<std::string>& lengthNames();

void init(const std::string& saveDir);           // sets the folder and loads the files
void load();
bool save();
void reset();                                    // back to defaults (does not save)
const std::string& saveDir();

std::vector<LevelEntry>& levels();
std::vector<SongEntry>& songs();
LevelEntry* findLevel(int id);
SongEntry* findSong(int id);
int nextCustomLevelId();
int nextCustomSongId();
bool removeLevel(int id);                        // custom: deleted flag; builtin: just hidden
bool removeSong(int id);

// Reads the level-data string of a custom level from its file (.gmd or plain text).
std::string readLevelData(const LevelEntry& e);
// Absolute path (or the original name) to play for a song entry.
std::string resolveSongPath(const SongEntry& e);

// helpers exposed for tests
std::string extractGmdLevelString(const std::string& xml);
std::string trim(const std::string& s);
}
