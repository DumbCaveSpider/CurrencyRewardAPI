# Currency Reward API

**<co>API</c> for adding <cg>custom currency</c> on the <cy>Currency Reward Layer</c>**

---

### About

This <co>API mod</c> allows mod developers to add their own <cg>custom currency rewards</c> with ease. It handles all of the <cy>vanilla currency logic</c> like the <cj>animation</c> and the <cl>node positioning</c>.

This makes adding <cg>custom currency</c> to your mod as simple as calling `CurrencyQueue::createWithSprite` with your own <cg>icon</c> and <cy>currency sprite</c> and call `CurrencyRewardLayer::create` and it will handle the rest.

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
// You can create a currency in any layer/function and it will display in the End Level Layer when EndLevelLayer::showLayer is called
// Be sure that you create it before EndLevelLayer::showLayer is called, otherwise your custom currency will not be displayed

#include <arcticwoof.currency-reward-api/API.hpp>

class $modify(PlayLayer) {
    void levelComplete() {
        // temporary = true: cleared once the reward layer has shown it
        if (auto hammers = arcticwoof::CurrencyQueue::createWithSprite(
                CCSprite::createWithSpriteFrameName("GJ_hammerIcon_001.png"), "hammers", true)) {
            hammers->setValue(0);
            hammers->setCount(100);
            hammers->setColor(ccColor3B{ 0, 255, 115 });
        }
        PlayLayer::levelComplete();
    }
};
```

Or you can <cl>manually</c> call `CurrencyRewardLayer::create` and add your own <cg>custom currency</c> sprite to the layer.
Alternatively you can use `CurrencyQueue::createEmptyLayer` to create a <cy>reward layer</c> with <cg>only the queued currencies</c>. Only use this if you want to display <cg>only your custom currencies</c> and <cr>not the vanilla ones</c>. It is <co>added to the running scene for you</c>, so do not add it yourself.

```cpp
// First create your custom currency, then call CurrencyRewardLayer::create AFTER it, and it will handle the rest
// If you only want to display your custom currency, put all of the vanilla currencies as 0

#include <arcticwoof.currency-reward-api/API.hpp>

void showReward() {
    auto moons = arcticwoof::CurrencyQueue::createWithSprite(
        CCSprite::createWithSpriteFrameName("GJ_bigMoon_noShadow_001.png"), "moons", true);
    if (moons) {
        moons->setCount(100);
        moons->setBlending(true);
        moons->setFlyingCurrencySprite(CCSprite::createWithSpriteFrameName("GJ_moonsIcon_001.png"));
    }
    // already added to the running scene, no addChild needed
    arcticwoof::CurrencyQueue::createEmptyLayer(CCDirector::sharedDirector()->getWinSize() / 2.f);
}
```

### <cr>CurrencyQueue Class</c>

| Function | Description |
| --- | --- |
| `static createWithSprite(sprite, id, temporary)` | <cg>Creates and queues</c> a currency. Reusing an id <co>replaces</c> the queued one. `temporary` currencies are <cr>cleared</c> once `CurrencyRewardLayer::create` is called; others <cg>stay queued</c>. |
| `static getID(id)` | The <cg>queued currency</c> with that <cy>id</c>, or `nullptr` |
| `static getPendingIndex(index)` | The <cg>queued currency</c> at that <cy>index</c>, or `nullptr` |
| `static createEmptyLayer(position)` | Creates a `CurrencyRewardLayer` showing <cg>only the queued currencies</c>, bursting from <cy>position</c> (default `CCPointZero`), and <co>adds it to the running scene</c> |
| `setValue(value)` | How much the player <cy>already has</c> |
| `setCount(count)` | How much the reward <cg>adds</c> |
| `setBlending(blend)` | <cc>Blending</c> on the <cy>flying currency</c> |
| `setShine(shine)` | <cj>Shine effect</c> on the <cy>flying currency</c> |
| `setColor(color)` | <cp>Tint</c> of the <cy>counter label</c> |
| `setPulseColor(start, end, duration)` | <cy>Counter label</c> <cp>pulses between two colors</c> forever (`duration` per tint step, <cg>vanilla is 0.3</c>; <cr>0 turns it off</c>) |
| `setFlyingCurrencySprite(sprite)` | <cy>Sprite</c> that <cl>flies into the counter</c> (defaults to the created sprite) |
| `setParticle(particle)` | <cj>Particle trail</c> behind each <cy>flying currency</c>, replacing the default fireball. Used as a <co>template</c> (each sprite gets a copy), so <cr>do not add it to a node</c> |
| `showOnEnd(show)` | Whether the currency <cg>shows on the EndLevelLayer</c> (default <cg>true</c>). When <cr>false</c> it <co>stays queued</c> through the end screen and shows on the next other reward layer |
| `getCurrencyID()` | The currency's <cy>id</c> |
| `removeFromQueue()` | <cr>Takes the currency out of the queue</c>. Do not use the pointer afterwards unless you <co>retained</c> it |

### <cr>Level Info Rows</c>

Show a <cg>currency</c> as a <cy>"current/total"</c> row in the <cy>LevelInfoLayer</c> stats. The functions are in `arcticwoof::currency::info` and the currency's <cy>id</c> identifies its <cl>row</c>.

```cpp
auto gems = arcticwoof::CurrencyQueue::createWithSprite(CCSprite::create("gem.png"_spr), "gems", false);
arcticwoof::currency::info::addCurrencyInfo(gems, 3, 10);  // shows 3/10
arcticwoof::currency::info::updateCurrencyInfo(gems, 5);   // now 5/10
arcticwoof::currency::info::removeCurrencyInfo(gems);      // row removed
```

---

### <cs>Credits</c>

- <cg>**Mod Logo Design**:</c> [Darkore](user:3595559)

![King Clawthorne](arcticwoof.currency-reward-api/king.png)
