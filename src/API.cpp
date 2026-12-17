#define GEODE_DEFINE_EVENT_EXPORTS
#include "API.hpp"
#include "CurrencyRegistry.hpp"
#include "LevelInfoStats.hpp"
#include <Geode/Geode.hpp>

using namespace geode::prelude;

namespace arcticwoof::currency::info::internal {
// the info row gets its own sprite, the currency's sprite is also shown on reward layers and can only have one parent
void addCurrencyInfo(CurrencyQueue* currency, int current, int total) {
    if (!currency || !currency->getSprite()) return;
    auto sprite = CCSprite::createWithSpriteFrame(currency->getSprite()->displayFrame());
    if (!sprite) return;
    addLevelInfoCurrencyRow(currency->getCurrencyID(), sprite, current, total);
}

void updateCurrencyInfo(CurrencyQueue* currency, int current) {
    if (!currency) return;
    updateLevelInfoCurrencyRow(currency->getCurrencyID(), current);
}

void removeCurrencyInfo(CurrencyQueue* currency) {
    if (!currency) return;
    removeLevelInfoCurrencyRow(currency->getCurrencyID());
}
} // namespace arcticwoof::currency::info::internal

namespace arcticwoof {
    CurrencyQueue* CurrencyQueue::createWithSprite(CCSprite* sprite, std::string_view id, bool temporary) {
        if (!sprite || id.empty()) return nullptr;
        auto currency = new CurrencyQueue();
        currency->autorelease();
        currency->m_sprite = sprite;
        currency->m_id = std::string(id);
        currency->m_temporary = temporary;
        CurrencyRegistry::get()->add(currency);
        return currency;
    }

    CurrencyQueue* CurrencyQueue::getID(std::string_view id) {
        return CurrencyRegistry::get()->find(id);
    }

    CurrencyQueue* CurrencyQueue::getPendingIndex(int index) {
        return CurrencyRegistry::get()->at(index);
    }

    CurrencyRewardLayer* CurrencyQueue::createEmptyLayer(CCPoint position) {
        auto scene = CCDirector::sharedDirector()->getRunningScene();
        if (!scene) return nullptr;
        auto layer = CurrencyRewardLayer::create(0, 0, 0, 0, CurrencySpriteType::Icon, 0, CurrencySpriteType::Icon, 0, position, CurrencyRewardType::Default, 0.f, 1.f);
        if (!layer) return nullptr;
        scene->addChild(layer, 1000);
        return layer;
    }

    void CurrencyQueue::removeFromQueue() {
        CurrencyRegistry::get()->remove(this);
    }
}  // namespace arcticwoof
