#pragma once
#include <Geode/cocos/include/ccTypes.h>
#include <vector>
#include <Geode/Geode.hpp>

namespace arcticwoof::currency {
    struct PendingCurrency {
        cocos2d::CCSprite* sprite = nullptr;
        int value = 0;  // how much of it the player already has
        int count = 0;  // how much of it the reward adds
        cocos2d::ccColor3B color = cocos2d::ccWHITE;
        bool blending = false;
        bool shine = true;  // draw the spinning sparkles around the icon
    };

    // queued by appendCurrency, drained by whichever currency reward layer shows it
    std::vector<PendingCurrency>& pendingCurrencyQueue();

    // drops everything that is queued and frees the sprites it was holding on to
    void clearPendingCurrency();
}
