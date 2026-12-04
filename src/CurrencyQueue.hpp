#pragma once

#include "PendingCurrency.hpp"
#include <Geode/Geode.hpp>
#include <vector>

using namespace geode::prelude;

// holds the currencies queued through the public API until a currency reward layer drains them
class CurrencyQueue {
public:
    static CurrencyQueue* get();

    void appendCurrency(cocos2d::CCSprite* sprite, int value, int count, bool blending, cocos2d::ccColor3B color, bool shine);
    void clearAllPendingCurrency();
    void clear();

    std::vector<arcticwoof::currency::PendingCurrency> const& pending() const;
    bool hasPending() const;

private:
    std::vector<arcticwoof::currency::PendingCurrency> m_pending;
};
