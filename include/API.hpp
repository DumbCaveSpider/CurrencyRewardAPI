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

    GEODE_EVENT_EXPORT(void, addInfoCurrencyRow, (std::string_view id, cocos2d::CCSprite * currency, int current, int total), (id, currency, current, total));

    GEODE_EVENT_EXPORT(void, updateInfoCurrencyRow, (std::string_view id, int current), (id, current));
} // namespace internal

/**
 * @brief Adds a currency row ("current/total" next to the sprite) to the level info stats.
 * @param id Id of the row, used by updateInfoCurrencyRow. Adding again with the same id updates that row.
 * @param currency The sprite shown as the row's icon.
 * @param current The amount collected.
 * @param total The amount the level awards.
 * @note Goes on the LevelInfoLayer currently shown, or the next one set up if none is.
 *       The vanilla rows shrink and move closer together to fit the extra rows.
 */
inline void addInfoCurrencyRow(std::string_view id, cocos2d::CCSprite* currency, int current, int total) {
    internal::addInfoCurrencyRow(id, currency, current, total);
}

/**
 * @brief Sets the current amount of a row added with addInfoCurrencyRow.
 * @param id The id the row was added with.
 * @param current The new amount collected; the total stays the same.
 * @note Does nothing if no row has this id.
 */
inline void updateInfoCurrencyRow(std::string_view id, int current) {
    internal::updateInfoCurrencyRow(id, current);
}

} // namespace arcticwoof::currency