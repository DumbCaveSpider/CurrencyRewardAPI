# Currency Reward API

**API for adding custom currency on the Currency Reward Layer**

---

### About

This API mod allows mod developers to add their own custom currency rewards with ease. It handles all of the vanilla currency logic like the animation and the node positioning.

This makes adding custom currency to your mod as simple as calling `appendCurrency` with your own currency sprite and call `CurrencyRewardLayer::create` and it will handle the rest.

---

### Developers Use
Add the depecency to your `mod.json`:

```json
{
    "dependencies": {
        "arcticwoof.currency-reward-api": ">=v1.0.0"
    }
}
```

To use this API mod, use this example on how to add your own currency at the end level layer:

```cpp
// Append your custom currency to the list, then call the vanilla EndLevelLayer::showLayer
// This handles the rewards container and display your custom currency with the vanilla currency container
// Cool thing is that you can use the appendCurrency function in any layer and will display your custom currency in the End Level Layer when EndLevelLayer::showLayer is called

#include <arcticwoof.currency-reward-api/API.hpp>

using namespace arcticwoof::currency;

class $modify(EndLevelLayer) {
    void showLayer() {
        appendCurrency(CCSprite::createWithSpriteFrameName("GJ_hammerIcon_001.png"), 0, 100, false, ccColor3B{ 0, 255, 115 }, true);
        EndLevelLayer::showLayer();
    }
};
```
Or you can manually call `CurrencyRewardLayer::create` and add your own custom currency sprite to the layer.
```cpp
// First append your custom currency to the list
// Then call the CurrencyRewardLayer::create AFTER you have appended your currency, and it will handle the rest
// If you only want to display your custom currency without the vanilla currency, you can call CurrencyRewardLayer::create and put all of the stars, diamonds, coins, and vanilla currencies as 0, and it will only display your custom currency

#include <arcticwoof.currency-reward-api/API.hpp>

using namespace arcticwoof::currency;

void showReward() {
    appendCurrency(CCSprite::createWithSpriteFrameName("GJ_hammerIcon_001.png"), 0, 100, false, ccColor3B{ 0, 255, 115 }, true);
    auto reward = CurrencyRewardLayer::create(0, 0, 0, 0, CurrencySpriteType::Icon, 0, CurrencySpriteType::Icon, 0, cocos2d::CCPoint{}, CurrencyRewardType::Default, 0.f, 1.f); 
}
```

### Clear Pending Custom Currencies
You can clear all pending custom currencies by calling `clearPendingCurrencies()` and that will remove all pending custom currencies that have been appended to the list. <cy>This is useful if you want to reset the list of custom currencies before appending new ones.</c>


![King Clawthorne](arcticwoof.currency-reward-api/king.png)