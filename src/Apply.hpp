// Geode-dependent helpers that turn the data model into real GJGameLevel objects.
#pragma once
#include <Geode/Geode.hpp>
#include "Data.hpp"

namespace mlm {
void ensureLoaded();                                                   // loads the lists once
void applyToLevel(GJGameLevel* level, LevelEntry const& e);            // edits an original level
GJGameLevel* makeCustomLevel(LevelEntry const& e, bool withData);      // builds a custom level
void editPages(cocos2d::CCArray* pages);                               // hide / add pages on the levels screen
}
