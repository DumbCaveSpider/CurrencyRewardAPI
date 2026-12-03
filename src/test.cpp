#include <Geode/Geode.hpp>
#include <Geode/modify/CreatorLayer.hpp>
#include "../include/API.hpp"
using namespace geode::prelude;

class $modify(CreatorLayer) {
    bool init() {
        if (!CreatorLayer::init()) {
            return false;
        }
        // test
        CCSize winSize = CCDirector::sharedDirector()->getWinSize();
        CCPoint position = {winSize.width / 2.f, winSize.height / 2.f};
        arcticwoof::currency::appendCurrency(CCSprite::createWithSpriteFrameName("GJ_hammerIcon_001.png"), 0, 100, false, ccColor3B{ 0, 255, 115 }, true);
        arcticwoof::currency::appendCurrency(CCSprite::createWithSpriteFrameName("modBadge_01_001.png"), 1, 266, false, ccColor3B{ 0, 153, 255 }, false);
        auto reward = CurrencyRewardLayer::create(0, 0, 0, 0, CurrencySpriteType::Icon, 0, CurrencySpriteType::Icon, 0, position, CurrencyRewardType::Default, 0.f, 1.f);
        if (reward) addChild(reward, 100);
        
        return true;
    }
};