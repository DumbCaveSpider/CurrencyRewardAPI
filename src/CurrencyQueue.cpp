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
void CurrencyQueue::appendCurrency(CCSprite* sprite, int value, int count, bool blending, ccColor3B color, bool shine) {
    if (!sprite || count < 1) return;
    sprite->retain();
    arcticwoof::currency::PendingCurrency pending;
    pending.sprite = sprite;
    pending.value = value < 0 ? 0 : value;
    pending.count = count;
    pending.color = color;
    pending.blending = blending;
    pending.shine = shine;
    m_pending.push_back(pending);
    log::info("Appended {}x currency with sprite {}, blending {}, shine {}, color ({}, {}, {})", count, sprite, blending, shine, color.r, color.g, color.b);
}

// drops everything that is queued and frees the sprites it was holding on to
void CurrencyQueue::clear() {
    for (auto const& pending : m_pending) {
        if (pending.sprite)
            pending.sprite->release();
    }
    m_pending.clear();
}

// clears all pending currency that has been appended, so the next currency reward layer create will not have any of it
void CurrencyQueue::clearAllPendingCurrency() {
    log::info("Clearing all pending currency");
    this->clear();
}
