#pragma once
#include <Geode/Geode.hpp>

using namespace geode::prelude;

namespace arcticwoof::currency {
    CurrencySpriteType rewardToSpriteType(int rewardType);
    std::string spriteTypeToStat(CurrencySpriteType type);
    CurrencySprite* createSprite(CurrencySpriteType type, bool burst);
    CurrencySprite* createSprite(cocos2d::CCSprite* icon, cocos2d::ccColor3B tint, bool shine);
    CurrencySprite* createSpriteFromIcon(cocos2d::CCSprite* icon);
    void addGlowShine(cocos2d::CCSprite* glow, cocos2d::ccColor3B primary, cocos2d::ccColor3B accent);
    void addSpawnFlash(cocos2d::CCNode* parent, cocos2d::CCSprite* source, cocos2d::CCPoint position);
}
    