#pragma once
#include <Geode/cocos/include/ccTypes.h>
#include <Geode/loader/EventExport.hpp>
#include "PendingCurrency.hpp"

#define MY_MOD_ID "arcticwoof.currency-reward-api"

namespace arcticwoof::currency {
    GEODE_EVENT_EXPORT(void, appendCurrency, (cocos2d::CCSprite * sprite, int value, int count, bool blending, cocos2d::ccColor3B color, bool shine), (sprite, value, count, blending, color, shine));
    GEODE_EVENT_EXPORT(void, clearAllPendingCurrency, (), ());
}