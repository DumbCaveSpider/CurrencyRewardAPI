#include <Geode/Geode.hpp>
#include <Geode/loader/Setting.hpp>
#include <Geode/utils/random.hpp>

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

    auto winSize = CCDirector::sharedDirector()->getWinSize();
    auto layer = CurrencyRewardLayer::create(
        randomBetween(1, 500), // orbs
        randomBetween(1, 10),  // stars
        randomBetween(1, 10),  // moons
        randomBetween(1, 12),  // diamonds
        CurrencySpriteType::DemonKey, randomBetween(0, 2),
        shard, randomBetween(0, 5),
        winSize / 2.f, CurrencyRewardType::Default, 0.f, 1.f
    );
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
