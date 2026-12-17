#include <Geode/Geode.hpp>
#include <Geode/loader/Setting.hpp>
#include <Geode/utils/random.hpp>
#include "API.hpp"

using namespace geode::prelude;

static int randomBetween(int low, int high) {
    return utils::random::generate<int>(low, high + 1);
}

static void spawnTestCurrencyRewardLayer() {
    auto scene = CCDirector::sharedDirector()->getRunningScene();
    if (!scene) return;

    // one random vanilla shard type, keys use the demon key
    static constexpr CurrencySpriteType kShards[] = {
        CurrencySpriteType::FireShard, CurrencySpriteType::IceShard, CurrencySpriteType::PoisonShard,
        CurrencySpriteType::ShadowShard, CurrencySpriteType::LavaShard, CurrencySpriteType::EarthShard,
        CurrencySpriteType::BloodShard, CurrencySpriteType::MetalShard, CurrencySpriteType::LightShard,
    };
    auto shard = utils::random::choice(kShards);

    // a temporary custom currency, cleared again once the layer below is created
    if (auto custom = arcticwoof::CurrencyQueue::createWithSprite(CCSprite::create("king.png"_spr), "test-currency", true)) {
        custom->setValue(randomBetween(0, 100));
        custom->setCount(randomBetween(1, 50));
        custom->setColor(ccColor3B{0, 255, 115});
        custom->setPulseColor(ccColor3B{0, 255, 115}, ccColor3B{150, 255, 200}, 0.3f);
    }

    auto winSize = CCDirector::sharedDirector()->getWinSize();
    // auto layer = CurrencyRewardLayer::create(
    //     randomBetween(1, 500), // orbs
    //     randomBetween(1, 10),  // stars
    //     randomBetween(1, 10),  // moons
    //     randomBetween(1, 12),  // diamonds
    //     CurrencySpriteType::DemonKey, randomBetween(0, 2),
    //     shard, randomBetween(0, 5),
    //     winSize / 2.f, CurrencyRewardType::Default, 0.f, 1.f
    // );
    auto layer = arcticwoof::CurrencyQueue::createEmptyLayer(winSize / 2.f);
    if (!layer) return;
    scene->addChild(layer, 1000);
}

$on_mod(Loaded) {
    ButtonSettingPressedEvent(Mod::get(), "test-currency-button")
        .listen([](std::string_view button) {
            if (button == "test") spawnTestCurrencyRewardLayer();
            return false; // let other listeners see the press too
        })
        .leak();
}
