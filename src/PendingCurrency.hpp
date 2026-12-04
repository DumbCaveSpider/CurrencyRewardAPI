#pragma once

#include <Geode/Geode.hpp>
#include <string>
#include <vector>

namespace arcticwoof::currency {
    struct PendingCurrency {
        cocos2d::CCSprite* icon = nullptr;      // drawn next to the counter label
        cocos2d::CCSprite* currency = nullptr;  // the sprite that flies into the counter, falls back to icon
        int value = 0;  // how much of it the player already has
        int count = 0;  // how much of it the reward adds
        cocos2d::ccColor3B color = cocos2d::ccWHITE;
        bool blending = false;
        bool shine = true;  // draw the spinning sparkles around the flying currency
        std::string ownerID;  // id of the mod that appended this currency
    };
}
