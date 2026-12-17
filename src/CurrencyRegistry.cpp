#include "CurrencyRegistry.hpp"
#include <Geode/Geode.hpp>

using namespace geode::prelude;

CurrencyRegistry* CurrencyRegistry::get() {
    static CurrencyRegistry registry;
    return &registry;
}

std::vector<Ref<arcticwoof::CurrencyQueue>> const& CurrencyRegistry::pending() const {
    return m_pending;
}

bool CurrencyRegistry::hasPending() const {
    return !m_pending.empty();
}

void CurrencyRegistry::add(arcticwoof::CurrencyQueue* currency) {
    if (!currency) return;
    auto id = currency->getCurrencyID();
    for (auto& queued : m_pending) {
        if (queued->getCurrencyID() == id) {
            log::info("Replacing queued currency {}", id);
            queued = currency;
            return;
        }
    }
    m_pending.push_back(currency);
    log::info("Queued currency {} (temporary: {})", id, currency->isTemporary());
}

arcticwoof::CurrencyQueue* CurrencyRegistry::find(std::string_view id) const {
    for (auto const& queued : m_pending) {
        if (queued->getCurrencyID() == id) return queued;
    }
    return nullptr;
}

arcticwoof::CurrencyQueue* CurrencyRegistry::at(int index) const {
    if (index < 0 || static_cast<size_t>(index) >= m_pending.size()) return nullptr;
    return m_pending[index];
}

void CurrencyRegistry::clearTemporary() {
    std::erase_if(m_pending, [](auto const& queued) { return queued->isTemporary(); });
}

void CurrencyRegistry::remove(arcticwoof::CurrencyQueue* currency) {
    if (!currency) return;
    log::info("Removing queued currency {}", currency->getCurrencyID());
    std::erase_if(m_pending, [currency](auto const& queued) { return queued.data() == currency; });
}

bool CurrencyRegistry::showsNow(arcticwoof::CurrencyQueue* currency) const {
    return currency && (!endLevelActive || currency->showsOnEnd());
}
