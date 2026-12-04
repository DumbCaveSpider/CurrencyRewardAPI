#include "CurrencyQueue.hpp"
#include <Geode/Geode.hpp>

using namespace geode::prelude;

CurrencyQueue* CurrencyQueue::get() {
    static CurrencyQueue queue;
    return &queue;
}

std::vector<arcticwoof::currency::PendingCurrency> const& CurrencyQueue::pending() const {
    return m_pending;
}

bool CurrencyQueue::hasPending() const {
    return !m_pending.empty();
}

// queues a currency so the next currency reward layer shows it as its own counter row
// icon is drawn next to the label, currency is what flies into it (nullptr reuses the icon)
// value is what the player already has, count is what the reward adds on top of it
// ownerID is the mod that appended it, used to only let that mod clear it again
void CurrencyQueue::appendCurrency(CCSprite* icon, CCSprite* currency, int value, int count, bool blending, ccColor3B color, bool shine, std::string_view ownerID) {
    if (!icon || count < 1) return;
    if (!currency) currency = icon;
    icon->retain();
    if (currency != icon) currency->retain();
    arcticwoof::currency::PendingCurrency pending;
    pending.icon = icon;
    pending.currency = currency;
    pending.value = value < 0 ? 0 : value;
    pending.count = count;
    pending.color = color;
    pending.blending = blending;
    pending.shine = shine;
    pending.ownerID = ownerID;
    m_pending.push_back(pending);
    log::info("Appended {}x currency from {} with icon {} and currency {}, blending {}, shine {}, color ({}, {}, {})", count, ownerID, icon, currency, blending, shine, color.r, color.g, color.b);
}

// drops everything that is queued and frees the sprites it was holding on to
void CurrencyQueue::clear() {
    for (auto const& pending : m_pending) {
        if (pending.icon)
            pending.icon->release();
        if (pending.currency && pending.currency != pending.icon)
            pending.currency->release();
    }
    m_pending.clear();
}

// drops the pending currency appended by the given mod and frees the sprites it was holding on to
// currency queued by other mods is left alone
void CurrencyQueue::clearAllPendingCurrency(std::string_view ownerID) {
    log::info("Clearing all pending currency from {}", ownerID);
    for (auto it = m_pending.begin(); it != m_pending.end();) {
        if (std::string_view(it->ownerID) != ownerID) {
            ++it;
            continue;
        }
        if (it->icon)
            it->icon->release();
        if (it->currency && it->currency != it->icon)
            it->currency->release();
        it = m_pending.erase(it);
    }
}
