# Currency Reward API

**<co>API</c> for adding <cg>custom currency</c> on the <cy>Currency Reward Layer</c>**

---

### About

This <co>API mod</c> allows mod developers to add their own <cg>custom currency rewards</c> with ease. It handles all of the <cy>vanilla currency logic</c> like the <cj>animation</c> and the <cl>node positioning</c>.

This makes adding <cg>custom currency</c> to your mod as simple as calling `appendCurrency` with your own <cg>icon</c> and <cy>currency sprite</c> and call `CurrencyRewardLayer::create` and it will handle the rest.

It also handles the <cy>currency reward container</c> in the <cg>EndLevelLayer</c> for you in a nice and clean way.

It also includes some quality of life features like <cg>formatted counter labels</c>, <cp>custom colors</c>, and <cc>blending</c> for the <cy>flying currency sprites</c>.

---

### <cj>Developers Use</c>

Add the following <cy>dependency</c> to your `mod.json`:

```json
{
  "dependencies": {
    "arcticwoof.currency-reward-api": ">=v1.0.0"
  }
}
```

To use this <co>API mod</c>, use this example on how to add your own <cg>currency</c> at the <cy>end level layer</c>:

```cpp
// Cool thing is that you can use the appendCurrency function in any layer/function and will display your custom currency in the End Level Layer when EndLevelLayer::showLayer is called
// Be sure that you call appendCurrency before EndLevelLayer::showLayer is called, otherwise your custom currency will not be displayed
// appendCurrency(icon, currency, value, count, blending, color, shine)
//   icon     = the sprite shown next to the counter label
//   currency = the sprite that flies into the counter, pass nullptr to reuse the icon
//   blending = additive blending for the flying currency sprites only, the icon is never blended

#include <arcticwoof.currency-reward-api/API.hpp>

using namespace arcticwoof::currency;

class $modify(PlayLayer) {
    void levelComplete() {
        appendCurrency(
            CCSprite::createWithSpriteFrameName("GJ_hammerIcon_001.png"),
            nullptr, // no separate flying sprite, the icon is reused
            0, 100, false, ccColor3B{ 0, 255, 115 }, true);
        PlayLayer::levelComplete();
    }
};
```

Or you can <cl>manually</c> call `CurrencyRewardLayer::create` and add your own <cg>custom currency sprite</c> to the layer.

```cpp
// First append your custom currency to the list
// Then call the CurrencyRewardLayer::create AFTER you have appended your currency, and it will handle the rest
// If you only want to display your custom currency without the vanilla currency, you can call CurrencyRewardLayer::create and put all of the stars, diamonds, coins, and vanilla currencies as 0, and it will only display your custom currency

#include <arcticwoof.currency-reward-api/API.hpp>

using namespace arcticwoof::currency;

void showReward() {
    auto icon = CCSprite::createWithSpriteFrameName("GJ_bigMoon_noShadow_001.png");
    auto sparkle = CCSprite::createWithSpriteFrameName("GJ_moonsIcon_001.png");
    appendCurrency(icon, sparkle, 0, 100, true, ccColor3B{ 0, 255, 115 }, true);
    auto reward = CurrencyRewardLayer::create(0, 0, 0, 0, CurrencySpriteType::Icon, 0, CurrencySpriteType::Icon, 0, cocos2d::CCPoint{}, CurrencyRewardType::Default, 0.f, 1.f);
    if (reward) addChild(reward, 100);
}
```

### <cr>Clear Pending Custom Currencies</c>
You can clear the <cg>pending custom currencies</c> your mod has appended by calling `clearAllPendingCurrency()`. This only removes the currency <cg>your mod</c> queued, so currency appended by other mods is left alone and mods can not clear each other's rewards.

---

### <cs>Credits</c>

- <cg>**Mod Logo Design**:</c> [Darkore](user:3595559)

![King Clawthorne](arcticwoof.currency-reward-api/king.png)
