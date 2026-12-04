#pragma once

#include <Geode/Geode.hpp>
#include <vector>

namespace arcticwoof::currency {
    struct PendingCurrency {
        cocos2d::CCSprite* sprite = nullptr;
        int value = 0;  // how much of it the player already has
        int count = 0;  // how much of it the reward adds
        cocos2d::ccColor3B color = cocos2d::ccWHITE;
        bool blending = false;
        bool shine = true;  // draw the spinning sparkles around the icon
    };
}
