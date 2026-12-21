#include "Data.hpp"
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <sstream>

namespace mlm {
namespace {
std::string g_dir;
std::vector<LevelEntry> g_levels;
std::vector<SongEntry> g_songs;

const char* kNames[22] = {
    "Stereo Madness", "Back On Track", "Polargeist", "Dry Out", "Base After Base",
    "Can't Let Go", "Jumper", "Time Machine", "Cycles", "xStep", "Clutterfunk",
    "Theory of Everything", "Electroman Adventures", "Clubstep", "Electrodynamix",
    "Hexagon Force", "Blast Processing", "Theory of Everything 2", "Geometrical Dominator",
    "Deadlocked", "Fingerdash", "Dash"};

bool readAll(const std::string& p, std::string& out) {
    std::ifstream f(p, std::ios::binary);
    if (!f) return false;
    std::stringstream ss; ss << f.rdbuf(); out = ss.str();
    return true;
}
bool writeAll(const std::string& p, const std::string& data) {
    std::ofstream f(p, std::ios::binary | std::ios::trunc);
    if (!f) return false;
    f << data;
    return (bool)f;
}
bool parseBool(const std::string& v, bool def) {
    std::string s = v; for (auto& c : s) c = (char)tolower((unsigned char)c);
    if (s == "1" || s == "yes" || s == "true" || s == "on") return true;
    if (s == "0" || s == "no" || s == "false" || s == "off") return false;
    return def;
}
int parseInt(const std::string& v, int def) {
    try { size_t n = 0; int r = std::stoi(v, &n); return n ? r : def; } catch (...) { return def; }
}
const char* yn(bool b) { return b ? "yes" : "no"; }

void addDefaults() {
    for (int i = 1; i <= 22; ++i)
        if (!findLevel(i)) { LevelEntry e; e.id = i; e.builtin = true; g_levels.push_back(e); }
    for (int i = 0; i <= 21; ++i)
        if (!findSong(i)) { SongEntry e; e.id = i; e.builtin = true; g_songs.push_back(e); }
    std::sort(g_levels.begin(), g_levels.end(), [](auto& a, auto& b) { return a.id < b.id; });
    std::sort(g_songs.begin(), g_songs.end(), [](auto& a, auto& b) { return a.id < b.id; });
}
}  // namespace

std::string trim(const std::string& s) {
    size_t a = s.find_first_not_of(" \t\r\n"), b = s.find_last_not_of(" \t\r\n");
    return a == std::string::npos ? "" : s.substr(a, b - a + 1);
}

const char* originalLevelName(int id) { return (id >= 1 && id <= 22) ? kNames[id - 1] : ""; }

const std::vector<std::string>& difficultyNames() {
    static const std::vector<std::string> v = {"Default", "Auto", "Easy", "Normal", "Hard", "Harder", "Insane",
                                               "Easy Demon", "Medium Demon", "Hard Demon", "Insane Demon", "Extreme Demon"};
    return v;
}
const std::vector<std::string>& lengthNames() {
    static const std::vector<std::string> v = {"Tiny", "Short", "Medium", "Long", "XL"};
    return v;
}

const std::string& saveDir() { return g_dir; }
std::vector<LevelEntry>& levels() { return g_levels; }
std::vector<SongEntry>& songs() { return g_songs; }

LevelEntry* findLevel(int id) { for (auto& e : g_levels) if (e.id == id) return &e; return nullptr; }
SongEntry* findSong(int id) { for (auto& e : g_songs) if (e.id == id) return &e; return nullptr; }

int nextCustomLevelId() { int m = kFirstCustomLevelId - 1; for (auto& e : g_levels) m = std::max(m, e.id); return m + 1; }
int nextCustomSongId() { int m = kFirstCustomSongId - 1; for (auto& e : g_songs) m = std::max(m, e.id); return m + 1; }

bool removeLevel(int id) {
    auto* e = findLevel(id);
    if (!e) return false;
    if (e->builtin) e->show = false; else e->deleted = true;
    return true;
}
bool removeSong(int id) {
    auto* e = findSong(id);
    if (!e) return false;
    if (e->builtin) { e->title.clear(); e->file.clear(); } else e->deleted = true;
    return true;
}

void reset() { g_levels.clear(); g_songs.clear(); addDefaults(); }

void init(const std::string& dir) {
    g_dir = dir;
    std::error_code ec;
    std::filesystem::create_directories(g_dir + "/levels", ec);
    std::filesystem::create_directories(g_dir + "/songs", ec);
    load();
}

void load() {
    g_levels.clear(); g_songs.clear();
    std::string txt;
    if (readAll(g_dir + "/levels.ini", txt)) {
        std::istringstream is(txt); std::string line; LevelEntry* cur = nullptr;
        while (std::getline(is, line)) {
            line = trim(line);
            if (line.empty() || line[0] == '#' || line[0] == ';') continue;
            if (line == "[level]") { g_levels.emplace_back(); cur = &g_levels.back(); continue; }
            if (line[0] == '[') { cur = nullptr; continue; }
            auto eq = line.find('=');
            if (!cur || eq == std::string::npos) continue;
            std::string k = trim(line.substr(0, eq)), v = trim(line.substr(eq + 1));
            if (k == "id") cur->id = parseInt(v, 0);
            else if (k == "builtin") cur->builtin = parseBool(v, false);
            else if (k == "show") cur->show = parseBool(v, true);
            else if (k == "deleted") cur->deleted = parseBool(v, false);
            else if (k == "name") cur->name = v;
            else if (k == "desc") cur->desc = v;
            else if (k == "difficulty") cur->difficulty = v.empty() ? "Default" : v;
            else if (k == "stars") cur->stars = parseInt(v, -1);
            else if (k == "song") cur->song = parseInt(v, -1);
            else if (k == "coins") cur->coins = parseInt(v, -1);
            else if (k == "length") cur->length = parseInt(v, -1);
            else if (k == "file") cur->file = v;
            else if (k == "clone") cur->cloneOf = parseInt(v, 0);
        }
        g_levels.erase(std::remove_if(g_levels.begin(), g_levels.end(), [](auto& e) { return e.id <= 0; }), g_levels.end());
        for (auto& e : g_levels) e.builtin = (e.id >= 1 && e.id <= 22);   // ids decide, not the file
    }
    if (readAll(g_dir + "/songs.ini", txt)) {
        std::istringstream is(txt); std::string line; SongEntry* cur = nullptr;
        while (std::getline(is, line)) {
            line = trim(line);
            if (line.empty() || line[0] == '#' || line[0] == ';') continue;
            if (line == "[song]") { g_songs.emplace_back(); cur = &g_songs.back(); continue; }
            if (line[0] == '[') { cur = nullptr; continue; }
            auto eq = line.find('=');
            if (!cur || eq == std::string::npos) continue;
            std::string k = trim(line.substr(0, eq)), v = trim(line.substr(eq + 1));
            if (k == "id") cur->id = parseInt(v, -1);
            else if (k == "deleted") cur->deleted = parseBool(v, false);
            else if (k == "title") cur->title = v;
            else if (k == "file") cur->file = v;
        }
        g_songs.erase(std::remove_if(g_songs.begin(), g_songs.end(), [](auto& e) { return e.id < 0; }), g_songs.end());
        for (auto& e : g_songs) e.builtin = (e.id >= 0 && e.id <= 21);
    }
    addDefaults();
}

bool save() {
    std::ostringstream L;
    L << "# Main Levels Manager - levels. One [level] block per level.\n"
         "# difficulty: Default, Auto, Easy, Normal, Hard, Harder, Insane, Easy Demon, Medium Demon, Hard Demon, Insane Demon, Extreme Demon (no quotes)\n"
         "# -1 means \"keep the original value\". Custom levels need either file= (inside the levels folder) or clone=<main level id>.\n\n";
    for (auto& e : g_levels) {
        if (e.deleted && !e.builtin) continue;            // really gone
        L << "[level]\nid = " << e.id << "\nshow = " << yn(e.show) << "\nname = " << e.name
          << "\ndesc = " << e.desc << "\ndifficulty = " << e.difficulty << "\nstars = " << e.stars
          << "\nsong = " << e.song << "\ncoins = " << e.coins << "\nlength = " << e.length;
        if (!e.builtin) L << "\nfile = " << e.file << "\nclone = " << e.cloneOf;
        L << "\n\n";
    }
    std::ostringstream S;
    S << "# Main Levels Manager - songs. A song needs a title and a file (inside the songs folder, or an absolute path).\n"
         "# Ids 0-21 are the original songs (title/file empty = keep). Custom songs use ids from 1000.\n\n";
    for (auto& e : g_songs) {
        if (e.deleted && !e.builtin) continue;
        S << "[song]\nid = " << e.id << "\ntitle = " << e.title << "\nfile = " << e.file << "\n\n";
    }
    bool a = writeAll(g_dir + "/levels.ini", L.str());
    bool b = writeAll(g_dir + "/songs.ini", S.str());
    return a && b;
}

std::string extractGmdLevelString(const std::string& xml) {
    auto k = xml.find("<k>k4</k>");
    if (k == std::string::npos) return "";
    auto s = xml.find("<s>", k);
    if (s == std::string::npos) return "";
    auto e = xml.find("</s>", s + 3);
    if (e == std::string::npos) return "";
    return trim(xml.substr(s + 3, e - (s + 3)));
}

std::string readLevelData(const LevelEntry& e) {
    if (e.file.empty()) return "";
    std::string p = e.file;
    if (p.empty() || p[0] != '/') p = g_dir + "/levels/" + p;
    std::string txt;
    if (!readAll(p, txt)) return "";
    if (txt.find("<k>k4</k>") != std::string::npos) return extractGmdLevelString(txt);
    return trim(txt);
}

std::string resolveSongPath(const SongEntry& e) {
    if (e.file.empty()) return "";
    if (e.file[0] == '/') return e.file;
    return g_dir + "/songs/" + e.file;
}
}  // namespace mlm
