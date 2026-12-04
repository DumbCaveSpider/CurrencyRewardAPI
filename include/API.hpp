#pragma once

#include <Geode/cocos/include/ccTypes.h>
#include <Geode/cocos/sprite_nodes/CCSprite.h>
#include <Geode/loader/Event.hpp>
#include <Geode/loader/EventExport.hpp>
#include <Geode/loader/Loader.hpp>
#include <Geode/loader/ModEvent.hpp>
#include <utility>

#define MY_MOD_ID "arcticwoof.currency-reward-api"

namespace arcticwoof::currency {

// true while the Currency Reward API mod is loaded
inline bool isLoaded() {
    return geode::Loader::get()->getLoadedMod(MY_MOD_ID) != nullptr;
}

// runs the callback once the API is loaded, right away if it already is
template <typename F>
void waitForCurrencyRewardAPI(F&& callback) {
    if (isLoaded()) {
        callback();
    } else {
        auto api = geode::Loader::get()->getInstalledMod(MY_MOD_ID);
        if (!api) return;

        geode::ModStateEvent(geode::ModEventType::Loaded, api)
            .listen([callback = std::forward<F>(callback)]() { callback(); })
            .leak();
    }
}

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

} // namespace arcticwoof::currency