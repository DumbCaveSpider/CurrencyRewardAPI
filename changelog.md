## v1.0.5

#### Had to refactor the API to be more modular and easier to use. This will break any mods that use the previous version of the API. sowy :<. Still unsure if this is a goog way but honestly for me, its much nicer lol

- **Breaking on the CurrencyRewardLayer:** replaced `appendCurrency` and `clearAllPendingCurrency` with the `arcticwoof::CurrencyQueue` class
  - `CurrencyQueue::createWithSprite(sprite, id, temporary)` creates and queues a currency
  - `CurrencyQueue::getID(id)` and `CurrencyQueue::getPendingIndex(index)` look up queued currencies
  - `setValue`, `setCount`, `setBlending`, `setShine`, `setColor` and `setFlyingCurrencySprite` configure it
  - `setPulseColor(start, end, duration)` pulses the counter label, `removeFromQueue()` dequeues a currency, `setParticle(particle)` replaces the flying currency trail
  - `CurrencyQueue::createEmptyLayer(position)` creates a reward layer with only the queued currencies
  - `showOnEnd(show)` hides a currency from the EndLevelLayer, keeping it queued for the next reward layer
  - Temporary currencies are cleared once a `CurrencyRewardLayer` is created, others stay queued
- **Breaking on The LevelInfoLayer:** replaced `addInfoCurrencyRow` and `updateInfoCurrencyRow` with `arcticwoof::currency::info::addCurrencyInfo(currency, current, total)`, `updateCurrencyInfo(currency, current)` and the new `removeCurrencyInfo(currency)`, which take a `CurrencyQueue*`
- Changed the `setHookPriority` calls to `setHookPriorityPre` since that's what the Geode's docs says in the Hook Priority lol
- Added "Disable Custom Currency" settings in case if other mods uses the manual hooks for the vanilla currency reward layer and level info layer (ehm ehm [Jam by Zilko](mod:zilko.jam)), which will disable the custom currency features of this API mod and fallback to vanilla behavior
- Replaced the field members to use the vanilla ones to avoid mod incompatibility issues (ehm ehm [Jam by Zilko](mod:zilko.jam) again)

## v1.0.4

- Made the CurrencyRewardLayer original functions to be in a Replace priority
- Added `addLevelInfoCurrencyRow` and `updateLevelInfoCurrencyRow` functions to add and update a currency row in the level info layer
- Added additional customization options in the mod settings, allowing for more customization of the currency explosion effect
- Replaced all `rand()` to `geode::utils::random` for better compatibility

## v1.0.3

- Fixed bug where the random unit breaks the currency explosion effect on Android.

## v1.0.2

- Added iOS support
- Added Format Label setting to toggle between formatted and unformatted currency labels
- Fixed the missing currency sprite Y velocity for the upward explosion effect

## v1.0.1

- Added `CCSprite* currency` parameter to `appendCurrency` function.

## v1.0.0
- Initial release