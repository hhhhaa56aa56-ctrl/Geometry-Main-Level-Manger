#include "Apply.hpp"
#include <Geode/binding/LevelTools.hpp>

using namespace geode::prelude;

namespace mlm {

void ensureLoaded() {
    static bool done = false;
    if (done) return;
    done = true;
    init(Mod::get()->getSaveDir().string());
    log::info("Main Levels Manager: {} levels, {} songs loaded from {}", levels().size(), songs().size(), saveDir());
}

static void applyDifficulty(GJGameLevel* level, std::string const& d) {
    if (d.empty() || d == "Default") return;
    auto normal = [&](int diff) {
        level->m_demon = 0;
        level->m_autoLevel = false;
        level->m_difficulty = static_cast<GJDifficulty>(diff);
    };
    auto demon = [&](int demonDiff) {
        level->m_demon = 1;
        level->m_demonDifficulty = demonDiff;
        level->m_autoLevel = false;
        level->m_difficulty = static_cast<GJDifficulty>(6);
    };
    if (d == "Auto") { level->m_demon = 0; level->m_autoLevel = true; level->m_difficulty = static_cast<GJDifficulty>(-1); }
    else if (d == "Easy") normal(1);
    else if (d == "Normal") normal(2);
    else if (d == "Hard") normal(3);
    else if (d == "Harder") normal(4);
    else if (d == "Insane") normal(5);
    else if (d == "Easy Demon") demon(3);
    else if (d == "Medium Demon") demon(4);
    else if (d == "Hard Demon") demon(0);
    else if (d == "Insane Demon") demon(5);
    else if (d == "Extreme Demon") demon(6);
}

void applyToLevel(GJGameLevel* level, LevelEntry const& e) {
    if (!level) return;
    if (!e.name.empty()) level->m_levelName = e.name;
    if (!e.desc.empty()) level->m_levelDesc = e.desc;
    if (e.stars >= 0) level->m_stars = e.stars;
    if (e.song >= 0) level->m_audioTrack = e.song;
    if (e.coins >= 0) level->m_coins = e.coins;
    if (e.length >= 0) level->m_levelLength = e.length;
    applyDifficulty(level, e.difficulty);
}

GJGameLevel* makeCustomLevel(LevelEntry const& e, bool withData) {
    auto* level = GJGameLevel::create();
    if (!level) return nullptr;
    level->m_levelID = e.id;
    level->m_levelType = GJLevelType::Local;
    level->m_levelName = e.name.empty() ? std::string("Custom Level") : e.name;
    level->m_levelDesc = e.desc;
    level->m_stars = e.stars >= 0 ? e.stars : 0;
    level->m_audioTrack = e.song >= 0 ? e.song : 0;
    level->m_coins = e.coins >= 0 ? e.coins : 0;
    level->m_levelLength = e.length >= 0 ? e.length : 2;
    applyDifficulty(level, e.difficulty == "Default" ? std::string("Normal") : e.difficulty);
    if (withData) {
        std::string data;
        if (!e.file.empty()) data = readLevelData(e);
        else if (e.cloneOf >= 1 && e.cloneOf <= 22) {   // only original levels, never itself
            if (auto* src = LevelTools::getLevel(e.cloneOf, false)) data = std::string(src->m_levelString);
        }
        if (data.empty()) log::warn("Custom level {} ({}) has no level data - check its file or clone setting", e.id, e.name);
        level->m_levelString = data;
    }
    return level;
}

void editPages(CCArray* pages) {
    if (!pages) return;
    // 1) remove pages of hidden / deleted levels
    for (int i = static_cast<int>(pages->count()) - 1; i >= 0; --i) {
        auto* page = typeinfo_cast<LevelPage*>(pages->objectAtIndex(i));
        if (!page || !page->m_level) continue;
        auto* e = findLevel(page->m_level->m_levelID.value());
        if (e && (!e->show || e->deleted)) pages->removeObjectAtIndex(i, true);
    }
    // 2) add pages for custom levels, after the last real level page
    unsigned int at = 0;
    for (unsigned int i = 0; i < pages->count(); ++i) {
        auto* page = typeinfo_cast<LevelPage*>(pages->objectAtIndex(i));
        if (page && page->m_level) at = i + 1;
    }
    for (auto& e : levels()) {
        if (e.builtin || e.deleted || !e.show) continue;
        auto* level = LevelTools::getLevel(e.id, true);
        if (!level) continue;
        auto* page = LevelPage::create(level);
        if (!page) continue;
        pages->insertObject(page, at++);
    }
}

}  // namespace mlm
