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
// value is what the player already has, count is what the reward adds on top of it
// ownerID is the mod that appended it, used to only let that mod clear it again
void CurrencyQueue::appendCurrency(CCSprite* sprite, int value, int count, bool blending, ccColor3B color, bool shine, std::string_view ownerID) {
    if (!sprite || count < 1) return;
    sprite->retain();
    arcticwoof::currency::PendingCurrency pending;
    pending.sprite = sprite;
    pending.value = value < 0 ? 0 : value;
    pending.count = count;
    pending.color = color;
    pending.blending = blending;
    pending.shine = shine;
    pending.ownerID = ownerID;
    m_pending.push_back(pending);
    log::info("Appended {}x currency from {} with sprite {}, blending {}, shine {}, color ({}, {}, {})", count, ownerID, sprite, blending, shine, color.r, color.g, color.b);
}

// drops everything that is queued and frees the sprites it was holding on to
void CurrencyQueue::clear() {
    for (auto const& pending : m_pending) {
        if (pending.sprite)
            pending.sprite->release();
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
        if (it->sprite)
            it->sprite->release();
        it = m_pending.erase(it);
    }
}
