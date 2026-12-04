#define GEODE_DEFINE_EVENT_EXPORTS
#include "API.hpp"
#include "CurrencyQueue.hpp"
#include <Geode/Geode.hpp>

using namespace geode::prelude;

namespace arcticwoof::currency::internal {
void appendCurrencyForMod(CCSprite* icon, CCSprite* currency, int value, int count, bool blending, ccColor3B color, bool shine, std::string_view ownerID) {
    CurrencyQueue::get()->appendCurrency(icon, currency, value, count, blending, color, shine, ownerID);
}

void clearAllPendingCurrencyForMod(std::string_view ownerID) {
    CurrencyQueue::get()->clearAllPendingCurrency(ownerID);
}
} // namespace arcticwoof::currency::internal
