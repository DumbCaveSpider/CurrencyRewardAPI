#pragma once

#include <Geode/cocos/include/ccTypes.h>
#include <Geode/cocos/sprite_nodes/CCSprite.h>
#include <Geode/loader/Event.hpp>
#include <Geode/loader/EventExport.hpp>
#include <Geode/loader/Loader.hpp>
#include <Geode/loader/Mod.hpp>
#include <Geode/loader/ModEvent.hpp>
#include <string_view>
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

// id of the mod the calling code was compiled into
// Mod::get() is per binary, so from inside this inline function it resolves to the caller, not to us
inline std::string_view callerModID() {
    auto mod = geode::Mod::get();
    if (!mod) return {};
    return mod->getID();
}

namespace internal {
    // the ownerID param is the id of the mod doing the call, filled in by the wrappers below
    GEODE_EVENT_EXPORT(void, appendCurrencyForMod, (cocos2d::CCSprite * icon, cocos2d::CCSprite * currency, int value, int count, bool blending, cocos2d::ccColor3B color, bool shine, std::string_view ownerID), (icon, currency, value, count, blending, color, shine, ownerID));

    GEODE_EVENT_EXPORT(void, clearAllPendingCurrencyForMod, (std::string_view ownerID), (ownerID));
} // namespace internal

/**
 * @brief Appends a currency to the pending queue for the next CurrencyRewardLayer to display.
 * @param icon The sprite drawn next to the counter label.
 * @param currency The sprite that flies into the counter, can be nullptr to reuse the icon.
 * @param value The initial value of the currency.
 * @param count The count of the currency to increment.
 * @param blending Whether the flying currency sprites should use additive blending. The icon is never blended.
 * @param color The color of the currency.
 * @param shine Whether the currency should have a shine effect.
 */
inline void appendCurrency(cocos2d::CCSprite* icon, cocos2d::CCSprite* currency, int value, int count, bool blending, cocos2d::ccColor3B color, bool shine) {
    internal::appendCurrencyForMod(icon, currency, value, count, blending, color, shine, callerModID());
}

/**
 * @brief Clears the pending currency that the calling mod appended
 * @note Currency queued by other mods is kept, so mods can not clear each other's rewards.
 */
inline void clearAllPendingCurrency() {
    internal::clearAllPendingCurrencyForMod(callerModID());
}

} // namespace arcticwoof::currency