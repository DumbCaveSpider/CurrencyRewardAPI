#pragma once

#include <Geode/cocos/include/ccTypes.h>
#include <Geode/cocos/sprite_nodes/CCSprite.h>
#include <Geode/binding/CurrencyRewardLayer.hpp>
#include <Geode/cocos/particle_nodes/CCParticleSystemQuad.h>
#include <Geode/loader/Event.hpp>
#include <Geode/loader/EventExport.hpp>
#include <Geode/loader/Loader.hpp>
#include <Geode/loader/Mod.hpp>
#include <Geode/loader/ModEvent.hpp>
#include <Geode/binding/CurrencyRewardLayer.hpp>
#include <Geode/utils/cocos.hpp>
#include <string>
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

} // namespace arcticwoof::currency

namespace arcticwoof {

/**
 * @brief A custom currency queued for the next CurrencyRewardLayer.
 *
 * Create one with createWithSprite: it is queued right away, and the API keeps it alive while it is queued.
 * Every CurrencyRewardLayer::create (including the one EndLevelLayer makes) shows all queued currencies,
 * then clears the temporary ones. Non-temporary currencies stay queued and show on every reward layer.
 */
class CurrencyQueue : public cocos2d::CCObject {
public:
    /**
     * @brief Creates and queues a currency.
     * @param sprite The icon drawn next to the counter. Also the flying sprite unless setFlyingCurrencySprite is used.
     * @param id Identifies the currency. Creating one with an id that is already queued replaces the old one.
     * @param temporary If true, the currency is cleared from the queue once a CurrencyRewardLayer is created.
     * @return The queued currency, or nullptr if sprite is null, id is empty or the API is not loaded.
     *         The queue owns it: retain it if you keep the pointer past a reward layer that clears it.
     */
    GEODE_EVENT_EXPORT_MEMBER_STATIC(CurrencyQueue*, createWithSprite, (cocos2d::CCSprite * sprite, std::string_view id, bool temporary), (sprite, id, temporary));

    /// @return The queued currency with this id, or nullptr.
    GEODE_EVENT_EXPORT_MEMBER_STATIC(CurrencyQueue*, getID, (std::string_view id), (id));

    /// @return The queued currency at this position in the queue, or nullptr if out of range.
    GEODE_EVENT_EXPORT_MEMBER_STATIC(CurrencyQueue*, getPendingIndex, (int index), (index));

    /**
     * @brief Shows the queued currencies on their own, with no vanilla currency.
     * @param position Where the currencies burst out from, in screen space.
     * @return The CurrencyRewardLayer, already added to the running scene, or nullptr if there is no running scene or the API is not loaded.
     * @note Same as CurrencyRewardLayer::create with every vanilla amount at 0, so temporary currencies are cleared afterwards.
     */
    GEODE_EVENT_EXPORT_MEMBER_STATIC(CurrencyRewardLayer*, createEmptyLayer, (cocos2d::CCPoint position = cocos2d::CCPointZero), (position));

    /// Sets how much of the currency the player already has (the counter starts from it). Negative becomes 0.
    void setValue(int value) { m_value = value < 0 ? 0 : value; }
    /// Sets how much of the currency the reward adds. A currency with a count below 1 is not shown.
    void setCount(int count) { m_count = count < 0 ? 0 : count; }
    /// Additive blending on the flying currency.
    void setBlending(bool blend) { m_blending = blend; }
    /// Spinning shine effect around the flying currency.
    void setShine(bool shine) { m_shine = shine; }
    /// Tint of the counter label and effects (white by default).
    void setColor(cocos2d::ccColor3B color) { m_color = color; }
    /**
     * @brief Makes the counter label pulse between two colors forever, like the vanilla orbs/stars/moons labels.
     * @param duration Seconds each tint step takes (vanilla uses 0.3). 0 or less turns the pulse off.
     */
    void setPulseColor(cocos2d::ccColor3B start, cocos2d::ccColor3B end, float duration) {
        m_pulseStart = start;
        m_pulseEnd = end;
        m_pulseDuration = duration;
    }
    /**
     * @brief Sets the particle trail that follows each flying currency, in place of the default fireball.
     * @param particle Used as a template: each flying sprite gets its own copy of its settings, so do not add it to a node.
     *                 nullptr goes back to the default fireball.
     */
    void setParticle(cocos2d::CCParticleSystemQuad* particle) { m_particle = particle; }
    /**
     * @brief Whether the currency shows on the EndLevelLayer (its reward column and the reward layer it creates). True by default.
     * @note When false, the currency stays queued through the end screen, so it still shows on the next other reward layer.
     */
    void showOnEnd(bool show = true) { m_showOnEnd = show; }
    /// Sprite that flies into the counter. nullptr goes back to the sprite given to createWithSprite.
    void setFlyingCurrencySprite(cocos2d::CCSprite* sprite) { m_flyingSprite = sprite; }

    /**
     * @brief Takes this currency out of the queue, so no further reward layer shows it.
     * @note The queue releases it: do not use this pointer afterwards unless you retained it.
     */
    GEODE_EVENT_EXPORT_MEMBER(CurrencyQueue, void, removeFromQueue, (), (this));

    /// @return This currency's id, or an empty string if it has none.
    std::string getCurrencyID() const { return m_id; }

    int getValue() const { return m_value; }
    int getCount() const { return m_count; }
    bool isBlending() const { return m_blending; }
    bool hasShine() const { return m_shine; }
    bool isTemporary() const { return m_temporary; }
    bool showsOnEnd() const { return m_showOnEnd; }
    cocos2d::ccColor3B getColor() const { return m_color; }
    bool hasPulse() const { return m_pulseDuration > 0.f; }
    cocos2d::ccColor3B getPulseStart() const { return m_pulseStart; }
    cocos2d::ccColor3B getPulseEnd() const { return m_pulseEnd; }
    float getPulseDuration() const { return m_pulseDuration; }
    cocos2d::CCSprite* getSprite() const { return m_sprite; }
    cocos2d::CCParticleSystemQuad* getParticle() const { return m_particle; }
    /// @return The flying sprite, or the sprite given to createWithSprite if none was set.
    cocos2d::CCSprite* getFlyingCurrencySprite() const { return m_flyingSprite ? m_flyingSprite.data() : m_sprite.data(); }

protected:
    std::string m_id;
    geode::Ref<cocos2d::CCSprite> m_sprite;
    geode::Ref<cocos2d::CCSprite> m_flyingSprite;
    geode::Ref<cocos2d::CCParticleSystemQuad> m_particle;
    int m_value = 0;
    int m_count = 1;
    bool m_blending = false;
    bool m_shine = true;
    bool m_temporary = true;
    bool m_showOnEnd = true;
    cocos2d::ccColor3B m_color = {255, 255, 255};
    cocos2d::ccColor3B m_pulseStart = {255, 255, 255};
    cocos2d::ccColor3B m_pulseEnd = {255, 255, 255};
    float m_pulseDuration = 0.f;
};

} // namespace arcticwoof

namespace arcticwoof::currency::info {

namespace internal {
    GEODE_EVENT_EXPORT(void, addCurrencyInfo, (arcticwoof::CurrencyQueue * currency, int current, int total), (currency, current, total));

    GEODE_EVENT_EXPORT(void, updateCurrencyInfo, (arcticwoof::CurrencyQueue * currency, int current), (currency, current));

    GEODE_EVENT_EXPORT(void, removeCurrencyInfo, (arcticwoof::CurrencyQueue * currency), (currency));
} // namespace internal

/**
 * @brief Adds a currency row ("current/total" next to the currency's sprite) to the level info stats.
 * @param currency The currency to show. Its id identifies the row; adding it again updates that row.
 *                 The row shows a copy of its sprite, so the currency can still be shown on a reward layer.
 * @param current The amount collected.
 * @param total The amount the level awards.
 * @note Goes on the LevelInfoLayer currently shown, or the next one set up if none is.
 *       The vanilla rows shrink and move closer together to fit the extra rows.
 */
inline void addCurrencyInfo(arcticwoof::CurrencyQueue* currency, int current, int total) {
    internal::addCurrencyInfo(currency, current, total);
}

/**
 * @brief Sets the current amount of the row added for this currency; the total stays the same.
 * @note Does nothing if the currency has no row.
 */
inline void updateCurrencyInfo(arcticwoof::CurrencyQueue* currency, int current) {
    internal::updateCurrencyInfo(currency, current);
}

/**
 * @brief Removes the row added for this currency, and moves the other rows back up.
 * @note Does nothing if the currency has no row.
 */
inline void removeCurrencyInfo(arcticwoof::CurrencyQueue* currency) {
    internal::removeCurrencyInfo(currency);
}

} // namespace arcticwoof::currency::info
