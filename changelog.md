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