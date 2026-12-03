#pragma once
#include <Geode/cocos/include/ccTypes.h>
#include <Geode/loader/EventExport.hpp>
#include "PendingCurrency.hpp"

#define MY_MOD_ID "arcticwoof.currency-reward-api"

namespace arcticwoof::currency {
    /**
     * @brief Appends a currency to the pending queue for the next CurrencyRewardLayer to display.
     * @param sprite The sprite for the currency.
     * @param value The initial value of the currency.
     * @param count The count of the currency to increment.
     * @param blending Whether the currency should use blending.
     * @param color The color of the currency.
     * @param shine Whether the currency should have a shine effect.
     */
    GEODE_EVENT_EXPORT(void, appendCurrency, (cocos2d::CCSprite * sprite, int value, int count, bool blending, cocos2d::ccColor3B color, bool shine), (sprite, value, count, blending, color, shine));
    /**
     * @brief Clears all pending currency that has been appended
     */
    GEODE_EVENT_EXPORT(void, clearAllPendingCurrency, (), ());
}