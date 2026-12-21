// In-game manager: a list of the main levels and a list of the songs, each with
// add / edit / delete. Only compiled when MLM_UI is defined (see CMakeLists.txt).
#ifdef MLM_UI

#include "UI.hpp"
#include "Data.hpp"
#include "Apply.hpp"
#include <Geode/Geode.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/ScrollLayer.hpp>
#include <Geode/ui/TextInput.hpp>
#include <filesystem>
#include <functional>

using namespace geode::prelude;

namespace {

int toInt(std::string const& s, int def) {
    try {
        size_t n = 0;
        int v = std::stoi(s, &n);
        return n ? v : def;
    } catch (...) {
        return def;
    }
}

CCMenuItemSpriteExtra* makeBtn(char const* text, float scale, CCObject* target, SEL_MenuHandler sel, int tag = 0) {
    auto spr = ButtonSprite::create(text);
    spr->setScale(scale);
    auto btn = CCMenuItemSpriteExtra::create(spr, target, sel);
    btn->setTag(tag);
    return btn;
}

CCLabelBMFont* makeLabel(std::string const& text, char const* font, float scale, float maxWidth) {
    auto l = CCLabelBMFont::create(text.c_str(), font);
    l->setScale(scale);
    float w = l->getContentSize().width * scale;
    if (maxWidth > 0.f && w > maxWidth) l->setScale(maxWidth / l->getContentSize().width);
    return l;
}

void alertMsg(char const* title, std::string const& msg) {
    FLAlertLayer::create(title, msg, "OK")->show();
}

TextInput* makeInput(float width, char const* placeholder, std::string const& value, char const* filter, int maxChars) {
    auto in = TextInput::create(width, placeholder, "bigFont.fnt");
    in->setString(value);
    if (filter) in->setFilter(filter);
    in->setMaxCharCount(maxChars);
    return in;
}

CCNode* makeRowBackground(float w, float h) {
    auto bg = CCScale9Sprite::create("square02b_001.png", {0.f, 0.f, 80.f, 80.f});
    bg->setColor({0, 0, 0});
    bg->setOpacity(80);
    bg->setScale(0.5f);
    bg->setContentSize({w * 2.f, h * 2.f});
    bg->setPosition({w / 2.f, h / 2.f});
    return bg;
}

std::string songDisplayTitle(mlm::SongEntry const& e) {
    if (!e.title.empty()) return e.title;
    std::string t = LevelTools::getAudioTitle(e.id);
    return t.empty() ? std::string("(unnamed)") : t;
}

// ---------------------------------------------------------------- songs

class EditSongPopup : public Popup {
public:
    static EditSongPopup* create(int id, bool isNew, std::function<void()> onDone) {
        auto ret = new EditSongPopup();
        if (ret->init(id, isNew, std::move(onDone))) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }

protected:
    int m_id = 0;
    bool m_isNew = false;
    std::function<void()> m_onDone;
    TextInput* m_title = nullptr;
    TextInput* m_file = nullptr;

    bool init(int id, bool isNew, std::function<void()> onDone) {
        if (!Popup::init(340.f, 230.f)) return false;
        m_id = id;
        m_isNew = isNew;
        m_onDone = std::move(onDone);
        this->setTitle(isNew ? "Add Song" : fmt::format("Edit Song {}", id));

        mlm::SongEntry cur;
        if (!isNew) {
            if (auto* s = mlm::findSong(id)) cur = *s;
        }

        auto l1 = makeLabel("Title (empty = original)", "goldFont.fnt", 0.5f, 0.f);
        l1->setAnchorPoint({0.f, 0.5f});
        m_mainLayer->addChildAtPosition(l1, Anchor::TopLeft, {20.f, -52.f});
        m_title = makeInput(300.f, "Title", cur.title, nullptr, 60);
        m_mainLayer->addChildAtPosition(m_title, Anchor::TopLeft, {170.f, -76.f});

        auto l2 = makeLabel("File (empty = original)", "goldFont.fnt", 0.5f, 0.f);
        l2->setAnchorPoint({0.f, 0.5f});
        m_mainLayer->addChildAtPosition(l2, Anchor::TopLeft, {20.f, -108.f});
        m_file = makeInput(300.f, "song.mp3", cur.file, nullptr, 120);
        m_mainLayer->addChildAtPosition(m_file, Anchor::TopLeft, {170.f, -132.f});

        auto hint = makeLabel("Put audio files in: " + mlm::saveDir() + "/songs", "chatFont.fnt", 0.45f, 310.f);
        m_mainLayer->addChildAtPosition(hint, Anchor::Bottom, {0.f, 56.f});

        m_buttonMenu->addChildAtPosition(makeBtn("Save", 0.8f, this, menu_selector(EditSongPopup::onSave)), Anchor::Bottom, {-50.f, 26.f});
        m_buttonMenu->addChildAtPosition(makeBtn("Cancel", 0.8f, this, menu_selector(EditSongPopup::onCancel)), Anchor::Bottom, {50.f, 26.f});
        return true;
    }

    void onCancel(CCObject*) { this->onClose(nullptr); }

    void onSave(CCObject*) {
        std::string title = mlm::trim(m_title->getString());
        std::string file = mlm::trim(m_file->getString());
        if (m_isNew && (title.empty() || file.empty())) {
            alertMsg("Missing data", "A new song needs a title and a file name.");
            return;
        }
        if (!file.empty()) {
            std::string path = file[0] == '/' ? file : mlm::saveDir() + "/songs/" + file;
            std::error_code ec;
            if (!std::filesystem::exists(path, ec)) {
                alertMsg("File not found", "Copy the audio file here first:\n" + mlm::saveDir() + "/songs/\n\nMissing: " + path);
                return;
            }
        }
        if (m_isNew) {
            mlm::SongEntry s;
            s.id = mlm::nextCustomSongId();
            s.title = title;
            s.file = file;
            mlm::songs().push_back(s);
        } else if (auto* s = mlm::findSong(m_id)) {
            s->title = title;
            s->file = file;
        }
        mlm::save();
        if (m_onDone) m_onDone();
        this->onClose(nullptr);
    }
};

class SongsPopup : public Popup {
public:
    static SongsPopup* create() {
        auto ret = new SongsPopup();
        if (ret->init()) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }

protected:
    ScrollLayer* m_scroll = nullptr;

    bool init() {
        if (!Popup::init(430.f, 280.f)) return false;
        this->setTitle("Songs");
        float w = m_size.width - 30.f;
        float h = m_size.height - 105.f;
        m_scroll = ScrollLayer::create({w, h});
        m_scroll->m_contentLayer->setLayout(ColumnLayout::create()
                                                ->setAxisReverse(true)
                                                ->setAxisAlignment(AxisAlignment::End)
                                                ->setAutoGrowAxis(h)
                                                ->setGap(3.f));
        m_mainLayer->addChildAtPosition(m_scroll, Anchor::Center, {-w / 2.f, -h / 2.f + 4.f});

        auto hint = makeLabel("Songs folder: " + mlm::saveDir() + "/songs", "chatFont.fnt", 0.4f, 400.f);
        m_mainLayer->addChildAtPosition(hint, Anchor::Bottom, {0.f, 50.f});

        m_buttonMenu->addChildAtPosition(makeBtn("Add Song", 0.8f, this, menu_selector(SongsPopup::onAdd)), Anchor::Bottom, {-50.f, 24.f});
        m_buttonMenu->addChildAtPosition(makeBtn("Close", 0.8f, this, menu_selector(SongsPopup::onCloseBtn)), Anchor::Bottom, {50.f, 24.f});
        this->refresh();
        return true;
    }

    void onCloseBtn(CCObject*) { this->onClose(nullptr); }

    void onAdd(CCObject*) {
        EditSongPopup::create(0, true, [this] { this->refresh(); })->show();
    }

    void onEdit(CCObject* sender) {
        int id = static_cast<CCNode*>(sender)->getTag();
        EditSongPopup::create(id, false, [this] { this->refresh(); })->show();
    }

    void onDelete(CCObject* sender) {
        int id = static_cast<CCNode*>(sender)->getTag();
        auto* s = mlm::findSong(id);
        if (!s) return;
        bool builtin = s->builtin;
        std::string shown = songDisplayTitle(*s);
        std::string msg = builtin ? fmt::format("Reset the changes of <cy>{}</c>?", shown)
                                  : fmt::format("Delete <cy>{}</c>?", shown);
        createQuickPopup(
            builtin ? "Reset song" : "Delete song", msg,
            "Cancel", builtin ? "Reset" : "Delete",
            [this, id](FLAlertLayer*, bool yes) {
                if (!yes) return;
                mlm::removeSong(id);
                mlm::save();
                this->refresh();
            });
    }

    CCNode* makeRow(mlm::SongEntry const& e, float w) {
        auto row = CCNode::create();
        row->setContentSize({w, 28.f});
        row->addChild(makeRowBackground(w, 28.f));

        std::string text = fmt::format("{}  {}", e.id, songDisplayTitle(e));
        if (!e.file.empty()) text += "  [" + e.file + "]";
        auto label = makeLabel(text, "bigFont.fnt", 0.4f, w - 150.f);
        label->setAnchorPoint({0.f, 0.5f});
        label->setPosition({10.f, 14.f});
        row->addChild(label);

        auto menu = CCMenu::create();
        menu->setContentSize(row->getContentSize());
        menu->setPosition({0.f, 0.f});
        auto edit = makeBtn("Edit", 0.5f, this, menu_selector(SongsPopup::onEdit), e.id);
        edit->setPosition({w - 85.f, 14.f});
        menu->addChild(edit);
        auto del = makeBtn(e.builtin ? "Reset" : "Delete", 0.5f, this, menu_selector(SongsPopup::onDelete), e.id);
        del->setPosition({w - 30.f, 14.f});
        menu->addChild(del);
        row->addChild(menu);
        return row;
    }

    void refresh() {
        m_scroll->m_contentLayer->removeAllChildren();
        float w = m_scroll->getContentSize().width;
        for (auto& e : mlm::songs()) {
            if (e.deleted && !e.builtin) continue;
            m_scroll->m_contentLayer->addChild(makeRow(e, w));
        }
        m_scroll->m_contentLayer->updateLayout();
        m_scroll->scrollToTop();
    }
};

// ---------------------------------------------------------------- levels

class EditLevelPopup : public Popup {
public:
    static EditLevelPopup* create(int id, bool isNew, std::function<void()> onDone) {
        auto ret = new EditLevelPopup();
        if (ret->init(id, isNew, std::move(onDone))) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }

protected:
    mlm::LevelEntry m_e;
    bool m_isNew = false;
    std::function<void()> m_onDone;
    TextInput *m_name = nullptr, *m_desc = nullptr, *m_stars = nullptr, *m_song = nullptr, *m_coins = nullptr;
    TextInput *m_file = nullptr, *m_clone = nullptr;
    CCLabelBMFont *m_diffLabel = nullptr, *m_lenLabel = nullptr;
    int m_diffIdx = 0;
    int m_lenIdx = 0;   // 0 = keep, 1..5 = Tiny..XL

    void addField(char const* caption, CCNode* input, float x, float y, float inputWidth) {
        auto lbl = makeLabel(caption, "goldFont.fnt", 0.45f, 0.f);
        lbl->setAnchorPoint({0.f, 0.5f});
        m_mainLayer->addChildAtPosition(lbl, Anchor::TopLeft, {x, -y});
        m_mainLayer->addChildAtPosition(input, Anchor::TopLeft, {x + inputWidth / 2.f, -(y + 20.f)});
    }

    void addCycler(char const* caption, CCLabelBMFont*& labelOut, std::string const& value, float x, float y, float width,
                   SEL_MenuHandler prev, SEL_MenuHandler next) {
        auto lbl = makeLabel(caption, "goldFont.fnt", 0.45f, 0.f);
        lbl->setAnchorPoint({0.f, 0.5f});
        m_mainLayer->addChildAtPosition(lbl, Anchor::TopLeft, {x, -y});

        labelOut = makeLabel(value, "bigFont.fnt", 0.5f, width - 50.f);
        m_mainLayer->addChildAtPosition(labelOut, Anchor::TopLeft, {x + width / 2.f, -(y + 20.f)});

        auto l = CCSprite::createWithSpriteFrameName("GJ_arrow_03_001.png");
        l->setScale(0.5f);
        auto lb = CCMenuItemSpriteExtra::create(l, this, prev);
        m_buttonMenu->addChildAtPosition(lb, Anchor::TopLeft, {x + 12.f, -(y + 20.f)});
        auto r = CCSprite::createWithSpriteFrameName("GJ_arrow_03_001.png");
        r->setFlipX(true);
        r->setScale(0.5f);
        auto rb = CCMenuItemSpriteExtra::create(r, this, next);
        m_buttonMenu->addChildAtPosition(rb, Anchor::TopLeft, {x + width - 12.f, -(y + 20.f)});
    }

    bool init(int id, bool isNew, std::function<void()> onDone) {
        if (!Popup::init(450.f, 300.f)) return false;
        m_isNew = isNew;
        m_onDone = std::move(onDone);
        if (isNew) {
            m_e.id = 0;
            m_e.builtin = false;
            m_e.difficulty = "Normal";
            m_e.stars = 0;
            m_e.song = 0;
            m_e.coins = 0;
            m_e.length = 2;
        } else if (auto* e = mlm::findLevel(id)) {
            m_e = *e;
        }
        this->setTitle(isNew ? "Add Level" : fmt::format("Edit Level {}", id));

        auto const& diffs = mlm::difficultyNames();
        for (size_t i = 0; i < diffs.size(); ++i)
            if (diffs[i] == m_e.difficulty) m_diffIdx = static_cast<int>(i);
        m_lenIdx = m_e.length >= 0 ? m_e.length + 1 : 0;

        float lx = 18.f, rx = 236.f, wL = 196.f, wR = 196.f, y0 = 44.f, pitch = 44.f;
        bool custom = !m_e.builtin;

        m_name = makeInput(wL, "Name", m_e.name, nullptr, 40);
        this->addField(custom ? "Name" : "Name (empty = original)", m_name, lx, y0, wL);
        m_desc = makeInput(wL, "Description", m_e.desc, nullptr, 140);
        this->addField("Description", m_desc, lx, y0 + pitch, wL);
        m_stars = makeInput(wL, "Stars", std::to_string(m_e.stars), "0123456789-", 4);
        this->addField(custom ? "Stars" : "Stars (-1 = original)", m_stars, lx, y0 + pitch * 2, wL);
        m_song = makeInput(wL, "Song id", std::to_string(m_e.song), "0123456789-", 5);
        this->addField(custom ? "Song id" : "Song id (-1 = original)", m_song, lx, y0 + pitch * 3, wL);
        m_coins = makeInput(wL, "Coins", std::to_string(m_e.coins), "0123456789-", 2);
        this->addField(custom ? "Coins (0-3)" : "Coins (-1 = original)", m_coins, lx, y0 + pitch * 4, wL);

        this->addCycler("Difficulty", m_diffLabel, diffs[m_diffIdx], rx, y0, wR,
                        menu_selector(EditLevelPopup::onDiffPrev), menu_selector(EditLevelPopup::onDiffNext));
        std::string lenText = m_lenIdx == 0 ? std::string("Original") : mlm::lengthNames()[m_lenIdx - 1];
        this->addCycler("Length", m_lenLabel, lenText, rx, y0 + pitch, wR,
                        menu_selector(EditLevelPopup::onLenPrev), menu_selector(EditLevelPopup::onLenNext));

        if (custom) {
            m_file = makeInput(wR, "level.gmd", m_e.file, nullptr, 100);
            this->addField("Level file (levels folder)", m_file, rx, y0 + pitch * 2, wR);
            m_clone = makeInput(wR, "1-22", m_e.cloneOf > 0 ? std::to_string(m_e.cloneOf) : std::string(), "0123456789", 2);
            this->addField("...or copy main level id", m_clone, rx, y0 + pitch * 3, wR);
            auto hint = makeLabel(mlm::saveDir() + "/levels", "chatFont.fnt", 0.35f, wR);
            hint->setAnchorPoint({0.f, 0.5f});
            m_mainLayer->addChildAtPosition(hint, Anchor::TopLeft, {rx, -(y0 + pitch * 4 + 6.f)});
        }

        m_buttonMenu->addChildAtPosition(makeBtn("Save", 0.8f, this, menu_selector(EditLevelPopup::onSave)), Anchor::Bottom, {-50.f, 22.f});
        m_buttonMenu->addChildAtPosition(makeBtn("Cancel", 0.8f, this, menu_selector(EditLevelPopup::onCancel)), Anchor::Bottom, {50.f, 22.f});
        return true;
    }

    void onCancel(CCObject*) { this->onClose(nullptr); }

    void onDiffPrev(CCObject*) { this->stepDiff(-1); }
    void onDiffNext(CCObject*) { this->stepDiff(1); }
    void stepDiff(int d) {
        int n = static_cast<int>(mlm::difficultyNames().size());
        m_diffIdx = (m_diffIdx + d + n) % n;
        m_diffLabel->setString(mlm::difficultyNames()[m_diffIdx].c_str());
        m_diffLabel->setScale(0.5f);
    }
    void onLenPrev(CCObject*) { this->stepLen(-1); }
    void onLenNext(CCObject*) { this->stepLen(1); }
    void stepLen(int d) {
        int n = static_cast<int>(mlm::lengthNames().size()) + 1;
        m_lenIdx = (m_lenIdx + d + n) % n;
        m_lenLabel->setString(m_lenIdx == 0 ? "Original" : mlm::lengthNames()[m_lenIdx - 1].c_str());
    }

    void onSave(CCObject*) {
        mlm::LevelEntry e = m_e;
        e.name = mlm::trim(m_name->getString());
        e.desc = mlm::trim(m_desc->getString());
        e.stars = toInt(m_stars->getString(), -1);
        e.song = toInt(m_song->getString(), -1);
        e.coins = toInt(m_coins->getString(), -1);
        e.difficulty = mlm::difficultyNames()[m_diffIdx];
        e.length = m_lenIdx == 0 ? -1 : m_lenIdx - 1;
        if (!e.builtin) {
            e.file = mlm::trim(m_file->getString());
            e.cloneOf = toInt(m_clone->getString(), 0);
            if (e.name.empty()) {
                alertMsg("Missing data", "Give the level a name.");
                return;
            }
            bool fileOk = false;
            if (!e.file.empty()) {
                std::string path = e.file[0] == '/' ? e.file : mlm::saveDir() + "/levels/" + e.file;
                std::error_code ec;
                fileOk = std::filesystem::exists(path, ec);
                if (!fileOk) {
                    alertMsg("File not found", "Copy the level file here first:\n" + mlm::saveDir() + "/levels/\n\nMissing: " + path);
                    return;
                }
            }
            if (!fileOk && !(e.cloneOf >= 1 && e.cloneOf <= 22)) {
                alertMsg("Missing level data", "Enter a level file name, or the id (1-22) of a main level to copy.");
                return;
            }
            if (e.stars < 0) e.stars = 0;
        }
        if (m_isNew) {
            e.id = mlm::nextCustomLevelId();
            mlm::levels().push_back(e);
        } else if (auto* cur = mlm::findLevel(m_e.id)) {
            *cur = e;
        }
        mlm::save();
        if (m_onDone) m_onDone();
        this->onClose(nullptr);
    }
};

class LevelsPopup : public Popup {
public:
    static LevelsPopup* create() {
        auto ret = new LevelsPopup();
        if (ret->init()) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }

protected:
    ScrollLayer* m_scroll = nullptr;

    bool init() {
        if (!Popup::init(450.f, 290.f)) return false;
        this->setTitle("Main Levels");
        float w = m_size.width - 30.f;
        float h = m_size.height - 105.f;
        m_scroll = ScrollLayer::create({w, h});
        m_scroll->m_contentLayer->setLayout(ColumnLayout::create()
                                                ->setAxisReverse(true)
                                                ->setAxisAlignment(AxisAlignment::End)
                                                ->setAutoGrowAxis(h)
                                                ->setGap(3.f));
        m_mainLayer->addChildAtPosition(m_scroll, Anchor::Center, {-w / 2.f, -h / 2.f + 4.f});

        auto hint = makeLabel("Changes are saved right away. Press Apply to reload the levels screen.", "chatFont.fnt", 0.4f, 420.f);
        m_mainLayer->addChildAtPosition(hint, Anchor::Bottom, {0.f, 50.f});

        m_buttonMenu->addChildAtPosition(makeBtn("Add Level", 0.7f, this, menu_selector(LevelsPopup::onAdd)), Anchor::Bottom, {-140.f, 24.f});
        m_buttonMenu->addChildAtPosition(makeBtn("Songs", 0.7f, this, menu_selector(LevelsPopup::onSongs)), Anchor::Bottom, {-45.f, 24.f});
        m_buttonMenu->addChildAtPosition(makeBtn("Apply", 0.7f, this, menu_selector(LevelsPopup::onApply)), Anchor::Bottom, {45.f, 24.f});
        m_buttonMenu->addChildAtPosition(makeBtn("Close", 0.7f, this, menu_selector(LevelsPopup::onCloseBtn)), Anchor::Bottom, {135.f, 24.f});
        this->refresh();
        return true;
    }

    void onCloseBtn(CCObject*) { this->onClose(nullptr); }

    void onAdd(CCObject*) {
        EditLevelPopup::create(0, true, [this] { this->refresh(); })->show();
    }

    void onSongs(CCObject*) { SongsPopup::create()->show(); }

    void onApply(CCObject*) {
        mlm::save();
        this->onClose(nullptr);
        CCDirector::get()->replaceScene(CCTransitionFade::create(0.4f, LevelSelectLayer::scene(0)));
    }

    void onEdit(CCObject* sender) {
        int id = static_cast<CCNode*>(sender)->getTag();
        EditLevelPopup::create(id, false, [this] { this->refresh(); })->show();
    }

    void onToggleShow(CCObject* sender) {
        auto t = static_cast<CCMenuItemToggler*>(sender);
        if (auto* e = mlm::findLevel(t->getTag())) {
            e->show = !t->isToggled();   // the toggler flips after the callback
            mlm::save();
        }
    }

    void onDelete(CCObject* sender) {
        int id = static_cast<CCNode*>(sender)->getTag();
        auto* e = mlm::findLevel(id);
        if (!e) return;
        bool builtin = e->builtin;
        std::string name = e->name.empty() ? std::string(mlm::originalLevelName(id)) : e->name;
        std::string msg = builtin ? fmt::format("Reset all changes of <cy>{}</c>?", name)
                                  : fmt::format("Delete <cy>{}</c>?", name);
        createQuickPopup(
            builtin ? "Reset level" : "Delete level", msg,
            "Cancel", builtin ? "Reset" : "Delete",
            [this, id, builtin](FLAlertLayer*, bool yes) {
                if (!yes) return;
                if (builtin) {
                    if (auto* cur = mlm::findLevel(id)) {
                        mlm::LevelEntry fresh;
                        fresh.id = id;
                        fresh.builtin = true;
                        *cur = fresh;
                    }
                } else {
                    mlm::removeLevel(id);
                }
                mlm::save();
                this->refresh();
            });
    }

    CCNode* makeRow(mlm::LevelEntry const& e, float w) {
        auto row = CCNode::create();
        row->setContentSize({w, 28.f});
        row->addChild(makeRowBackground(w, 28.f));

        std::string name = e.name.empty() ? std::string(mlm::originalLevelName(e.id)) : e.name;
        if (name.empty()) name = "(unnamed)";
        std::string text = (e.builtin ? std::to_string(e.id) + ". " : std::string("NEW  ")) + name;
        if (e.difficulty != "Default") text += "  - " + e.difficulty;
        if (e.stars >= 0) text += "  " + std::to_string(e.stars) + "*";
        auto label = makeLabel(text, "bigFont.fnt", 0.4f, w - 190.f);
        label->setAnchorPoint({0.f, 0.5f});
        label->setPosition({10.f, 14.f});
        if (!e.show) label->setOpacity(110);
        row->addChild(label);

        auto menu = CCMenu::create();
        menu->setContentSize(row->getContentSize());
        menu->setPosition({0.f, 0.f});

        auto toggle = CCMenuItemToggler::createWithStandardSprites(this, menu_selector(LevelsPopup::onToggleShow), 0.5f);
        toggle->toggle(e.show);
        toggle->setTag(e.id);
        toggle->setPosition({w - 150.f, 14.f});
        menu->addChild(toggle);

        auto edit = makeBtn("Edit", 0.5f, this, menu_selector(LevelsPopup::onEdit), e.id);
        edit->setPosition({w - 95.f, 14.f});
        menu->addChild(edit);

        auto del = makeBtn(e.builtin ? "Reset" : "Delete", 0.5f, this, menu_selector(LevelsPopup::onDelete), e.id);
        del->setPosition({w - 36.f, 14.f});
        menu->addChild(del);
        row->addChild(menu);
        return row;
    }

    void refresh() {
        m_scroll->m_contentLayer->removeAllChildren();
        float w = m_scroll->getContentSize().width;
        for (auto& e : mlm::levels()) {
            if (e.deleted && !e.builtin) continue;
            m_scroll->m_contentLayer->addChild(makeRow(e, w));
        }
        m_scroll->m_contentLayer->updateLayout();
        m_scroll->scrollToTop();
    }
};

}  // namespace

namespace mlm {
void openLevelsPopup() {
    if (auto* p = LevelsPopup::create()) p->show();
}
}  // namespace mlm

#endif  // MLM_UI
