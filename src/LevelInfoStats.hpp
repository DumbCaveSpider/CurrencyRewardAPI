#pragma once

#include <Geode/Geode.hpp>
#include <string_view>

// adds a currency stat row (icon + "current/total") to the current LevelInfoLayer,
// or to the next one that gets set up if none is showing yet;
// a row with the same id is updated instead of added twice
void addLevelInfoCurrencyRow(std::string_view id, cocos2d::CCSprite* currency, int current, int total);

// sets the current value of the row added with this id; does nothing if there is none
void updateLevelInfoCurrencyRow(std::string_view id, int current);

// removes the row added with this id, from the layer or from the rows waiting for one
void removeLevelInfoCurrencyRow(std::string_view id);
