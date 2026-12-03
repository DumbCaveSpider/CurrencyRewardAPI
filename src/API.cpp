#define GEODE_DEFINE_EVENT_EXPORTS
#include <Geode/Geode.hpp>
#include "../include/API.hpp"

using namespace geode::prelude;

namespace arcticwoof::currency {
    std::vector<PendingCurrency>& pendingCurrencyQueue() {
        static std::vector<PendingCurrency> queue;
        return queue;
    }

    void clearPendingCurrency() {
        for (auto const& pending : pendingCurrencyQueue()) {
            if (pending.sprite)
                pending.sprite->release();
        }
        pendingCurrencyQueue().clear();
    }

    // queues a currency so the next currency reward layer shows it as its own counter row
    // value is what the player already has, count is what the reward adds on top of it
    void appendCurrency(CCSprite* sprite, int value, int count, bool blending, ccColor3B color, bool shine) {
        if (!sprite || count < 1) return;
        sprite->retain();
        PendingCurrency pending;
        pending.sprite = sprite;
        pending.value = value < 0 ? 0 : value;
        pending.count = count;
        pending.color = color;
        pending.blending = blending;
        pending.shine = shine;
        pendingCurrencyQueue().push_back(pending);
        log::info("Appended {}x currency with sprite {}, blending {}, shine {}, color ({}, {}, {})", count, sprite, blending, shine, color.r, color.g, color.b);
    }

    // clears all pending currency that has been appended, so the next currency reward layer create will not have any of it
    void clearAllPendingCurrency() {
        log::info("Clearing all pending currency");
        clearPendingCurrency();
    }
}