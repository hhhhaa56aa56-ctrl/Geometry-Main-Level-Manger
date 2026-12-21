#include <Geode/Geode.hpp>
#include <Geode/modify/LevelTools.hpp>
#include <Geode/modify/BoomScrollLayer.hpp>
#include <Geode/modify/LevelSelectLayer.hpp>
#include "Apply.hpp"
#ifdef MLM_UI
#include "UI.hpp"
#endif

using namespace geode::prelude;

// ---- level data + song names/files ----
class $modify(MLMLevelTools, LevelTools) {
    static GJGameLevel* getLevel(int levelID, bool dontLoadString) {
        mlm::ensureLoaded();
        auto* e = mlm::findLevel(levelID);
        if (e && !e->builtin && !e->deleted) return mlm::makeCustomLevel(*e, !dontLoadString);
        auto* level = LevelTools::getLevel(levelID, dontLoadString);
        if (level && e && e->builtin) mlm::applyToLevel(level, *e);
        return level;
    }

    static gd::string getAudioFileName(int track) {
        mlm::ensureLoaded();
        if (auto* s = mlm::findSong(track)) {
            if (!s->deleted && !s->file.empty()) return mlm::resolveSongPath(*s);
        }
        return LevelTools::getAudioFileName(track);
    }

    static gd::string getAudioTitle(int track) {
        mlm::ensureLoaded();
        if (auto* s = mlm::findSong(track)) {
            if (!s->deleted && !s->title.empty()) return s->title;
        }
        return LevelTools::getAudioTitle(track);
    }
};

// ---- the levels screen: hide pages, add pages for custom levels ----
class $modify(MLMBoomScrollLayer, BoomScrollLayer) {
    static BoomScrollLayer* create(CCArray* pages, int p1, bool p2, CCArray* p3, DynamicScrollDelegate* p4) {
        if (pages && pages->count() > 0 && typeinfo_cast<LevelPage*>(pages->objectAtIndex(0))) {
            mlm::ensureLoaded();
            mlm::editPages(pages);
        }
        return BoomScrollLayer::create(pages, p1, p2, p3, p4);
    }
};

#ifdef MLM_UI
// ---- "Manage" button on the main levels screen ----
class $modify(MLMLevelSelectLayer, LevelSelectLayer) {
    bool init(int page) {
        if (!LevelSelectLayer::init(page)) return false;
        auto spr = ButtonSprite::create("Manage");
        spr->setScale(0.6f);
        auto btn = CCMenuItemSpriteExtra::create(spr, this, menu_selector(MLMLevelSelectLayer::onManage));
        auto menu = CCMenu::create();
        menu->addChild(btn);
        auto win = CCDirector::get()->getWinSize();
        menu->setPosition({win.width - 42.f, 18.f});
        this->addChild(menu, 100);
        return true;
    }

    void onManage(CCObject*) {
        mlm::ensureLoaded();
        mlm::openLevelsPopup();
    }
};
#endif
