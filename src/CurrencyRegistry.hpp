#pragma once

#include "API.hpp"
#include <Geode/Geode.hpp>
#include <string_view>
#include <vector>

using namespace geode::prelude;

class CurrencyRegistry {
public:
    static CurrencyRegistry* get();

    void add(arcticwoof::CurrencyQueue* currency);
    arcticwoof::CurrencyQueue* find(std::string_view id) const;
    arcticwoof::CurrencyQueue* at(int index) const;

    // drops the temporary currencies, called once a currency reward layer has shown them
    void clearTemporary();

    // takes the currency out of the queue, releasing the queue's reference
    void remove(arcticwoof::CurrencyQueue* currency);

    std::vector<Ref<arcticwoof::CurrencyQueue>> const& pending() const;
    bool hasPending() const;

    // true while EndLevelLayer::showLayer runs, so its reward layer can leave out the currencies hidden on the end screen
    bool endLevelActive = false;
    // whether a reward layer created right now should show this currency
    bool showsNow(arcticwoof::CurrencyQueue* currency) const;

private:
    std::vector<Ref<arcticwoof::CurrencyQueue>> m_pending;
};
