# Currency Reward API

**API for adding custom currency on the Currency Reward Layer**

---

### About

This API mod allows mod developers to add their own custom currency. It handles all of the vanilla currency logic like the animation and the node positioning.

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

#include <arcticwoof.currency-reward-api/API.hpp>

using namespace arcticwoof::currency;

class $modify(EndLevelLayer) {
    void showLayer() {
        appendCurrency(CCSprite::createWithSpriteFrameName("GJ_hammerIcon_001.png"), 0, 100, false, ccColor3B{ 0, 255, 115 });
        EndLevelLayer::showLayer();
    }
};
```
or you can manually call `CurrencyRewardLayer::create` and add your own custom currency sprite to the layer.
```cpp
// First append your custom currency to the list
// Then call the CurrencyRewardLayer::create AFTER you have appended your currency, and it will handle the rest

#include <arcticwoof.currency-reward-api/API.hpp>

using namespace arcticwoof::currency;

void showReward() {
    appendCurrency(CCSprite::createWithSpriteFrameName("GJ_hammerIcon_001.png"), 0, 100, false, ccColor3B{ 0, 255, 115 });
    auto reward = CurrencyRewardLayer::create(0, 0, 0, 0, CurrencySpriteType::Icon, 0, CurrencySpriteType::Icon, 0, cocos2d::CCPoint{}, CurrencyRewardType::Default, 0.f, 1.f); 
}
```

![King Clawthorne](arcticwoof.currency-reward-api/king.png)