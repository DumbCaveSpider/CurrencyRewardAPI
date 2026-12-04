#define GEODE_DEFINE_EVENT_EXPORTS
#include "API.hpp"
#include "CurrencyQueue.hpp"
#include <Geode/Geode.hpp>

using namespace geode::prelude;

namespace arcticwoof::currency {
void appendCurrency(CCSprite* sprite, int value, int count, bool blending, ccColor3B color, bool shine) {
    CurrencyQueue::get()->appendCurrency(sprite, value, count, blending, color, shine);
}

void clearAllPendingCurrency() {
    CurrencyQueue::get()->clearAllPendingCurrency();
}
} // namespace arcticwoof::currency
