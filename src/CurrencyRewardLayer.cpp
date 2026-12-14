// recreated the entire CurrencyRewardLayer. this is mainly for me to have a more flexible currency reward layer
// instead of having to hook the vanilla currency reward layer. plus its custom made :)
// most of the code here is from vanilla CurrencyRewardLayer class but did some modification to work with custom currency sprites
// its mostly terribly written code :(

#include <Geode/Geode.hpp>
#include <Geode/utils/random.hpp>
#include <Geode/modify/CurrencyRewardLayer.hpp>
#include "CurrencyQueue.hpp"
#include "CurrencySpriteKit.hpp"
#include <vector>

using namespace geode::prelude;

static constexpr int kMaxObjects = 60;
static constexpr int kMaxFireballs = 20;
static constexpr float kCounterRowHeight = 30.f;
static constexpr float kCounterIconOffsetX = 15.f;
static constexpr float kCounterIconScale = 0.65f;
static constexpr float kCounterLabelScale = 0.6f;
static constexpr float kCounterFitSize = 28.f;

static constexpr char const* kGameSheet = "GJ_GameSheet03.png";
static constexpr char const* kFont = "bigFont.fnt";
static constexpr char const* kKeyEffect = "keyEffect.plist";
static constexpr char const* kFireballEffect = "fireballEffect.plist";
static constexpr char const* kExplodeEffect = "explodeEffect.plist";

// GameStatsManager stat keys
static constexpr char const* kOrbStat = "14";
static constexpr char const* kStarStat = "6";
static constexpr char const* kMoonStat = "28";
static constexpr char const* kDiamondStat = "13";

static constexpr ccColor4F kNoColor{0.f, 0.f, 0.f, 0.f};

static float randomUnit() {
    return geode::utils::random::generate<float>();
}

// spawn velocities, adjustable in the mod settings; defaults are vanilla
static constexpr float kVanillaHorizontalVelocity = 5.f;
static constexpr float kVanillaVerticalVelocity = 10.f; // (0.2 * 0 + 2.5) * 4

static float horizontalVelocity() {
    return static_cast<float>(Mod::get()->getSettingValue<double>("horizontal-velocity"));
}

// ratio to vanilla, used to scale the vanilla random launch speeds
static float verticalVelocityScale() {
    return static_cast<float>(Mod::get()->getSettingValue<double>("vertical-velocity")) / kVanillaVerticalVelocity;
}

static float homingSpeedMultiplier() {
    return static_cast<float>(Mod::get()->getSettingValue<double>("homing-speed-multiplier"));
}

// per frame at 60 FPS; vanilla is 0.4 and 0.1
static float gravityPerFrame() {
    return static_cast<float>(Mod::get()->getSettingValue<double>("gravity"));
}

static float homingAccelerationPerFrame() {
    return static_cast<float>(Mod::get()->getSettingValue<double>("homing-acceleration"));
}

static float randomOffset(float magnitude) {
    return (randomUnit() * 2.f - 1.f) * magnitude;
}

static ccColor4F rgbaFromInts(int r, int g, int b) {
    return ccColor4F{static_cast<float>(r) / 255.f, static_cast<float>(g) / 255.f, static_cast<float>(b) / 255.f, 1.f};
}

static ccColor4F shadeColor(ccColor3B color, float factor) {
    return rgbaFromInts(static_cast<int>(static_cast<float>(color.r) * factor),
        static_cast<int>(static_cast<float>(color.g) * factor),
        static_cast<int>(static_cast<float>(color.b) * factor));
}

struct TrailLook {
    ccColor3B start;
    ccColor3B end;
    float scale;
};

static TrailLook trailLookFor(CurrencySpriteType type) {
    switch (type) {
        case CurrencySpriteType::FireShard:
            return {{255, 255, 0}, {255, 150, 0}, 0.8f};
        case CurrencySpriteType::IceShard:
            return {{100, 255, 255}, {0, 200, 255}, 0.8f};
        case CurrencySpriteType::PoisonShard:
            return {{200, 255, 0}, {0, 255, 0}, 0.8f};
        case CurrencySpriteType::ShadowShard:
            return {{255, 0, 255}, {150, 0, 255}, 0.8f};
        case CurrencySpriteType::LavaShard:
            return {{255, 150, 0}, {255, 0, 0}, 0.8f};
        case CurrencySpriteType::DemonKey:
            return {{255, 255, 255}, {0, 0, 0}, 1.f};
        case CurrencySpriteType::GoldKey:
            return {{255, 200, 0}, {0, 0, 0}, 1.f};
        default:
            return {{255, 255, 255}, {255, 255, 255}, 0.8f};
    }
}

struct PayoutTuning {
    int above;
    float spread;  // negative keeps the default
    float scale;
};

static constexpr PayoutTuning kOrbTuning[] = {
    {400, 0.9f, 0.8f},
    {300, 0.8f, 0.8f},
    {200, 0.7f, 0.8f},
    {100, 0.6f, 0.9f},
    {50, 0.5f, 0.9f},
    {30, 0.4f, 0.95f},
    {20, -1.f, 0.95f},
};

struct BurstLook {
    float scale = 1.f;
    float fireballSize = 0.7f;
    ccColor4F startColor;
    ccColor4F endColor;
    float base = 0.f;
    float spread = 0.f;
};

static BurstLook orbBurstLook(int count, float time) {
    BurstLook look;
    look.base = time;
    look.spread = time * 0.3f;
    if (count < 10) {
        look.spread = 0.2f;
        look.base = 0.8f;
    } else {
        for (auto const& tuning : kOrbTuning) {
            if (count > tuning.above) {
                if (tuning.spread >= 0.f)
                    look.spread = tuning.spread;
                look.scale = tuning.scale;
                break;
            }
        }
    }
    look.startColor = rgbaFromInts(0, 200, 255);
    look.endColor = rgbaFromInts(0, 50, 255);
    return look;
}

class $modify(CurrencyRewardLayer) {
    static void onModify(auto& self) {
        (void)self.setHookPriority("CurrencyRewardLayer::init", Priority::Replace);
        (void)self.setHookPriority("CurrencyRewardLayer::update", Priority::Replace);
        (void)self.setHookPriority("CurrencyRewardLayer::createObjectsFull", Priority::Replace);
        (void)self.setHookPriority("CurrencyRewardLayer::createObjects", Priority::Replace);
    }
    struct Fields {
        geode::Label* orbsLabel = nullptr;
        geode::Label* starsLabel = nullptr;
        geode::Label* moonsLabel = nullptr;
        geode::Label* diamondsLabel = nullptr;
        geode::Label* keysLabel = nullptr;
        geode::Label* shardsLabel = nullptr;

        struct PendingRow {
            geode::Label* label = nullptr;
            CCSprite* icon = nullptr;
            std::vector<CurrencySprite*> objects;
            int total = 0;
            int shown = 0;
            int remaining = 0;
        };
        std::vector<PendingRow> pendingRows;

        ccColor3B customColor{255, 255, 255};
    };

    static CurrencyRewardLayer* create(int orbs, int stars, int moons, int diamonds, CurrencySpriteType demonKey, int keyCount, CurrencySpriteType shardType, int shardsCount, CCPoint position, CurrencyRewardType rewardType, float yOffset, float time) {
        return CurrencyRewardLayer::create(orbs, stars, moons, diamonds, demonKey, keyCount, shardType, shardsCount, position, rewardType, yOffset, time);
    }

    static void addCounterSparkle(CCNode* icon, ccColor4F start, ccColor4F end) {
        if (!icon) return;
        CCNode* parent = icon->getParent();
        if (!parent) return;
        auto particles = CCParticleSystemQuad::create(kKeyEffect, false);
        particles->setTotalParticles(8);
        particles->setStartColor(start);
        particles->setEndColor(end);
        particles->setStartColorVar(kNoColor);
        particles->setEndColorVar(kNoColor);
        particles->setLife(1.f);
        particles->setLifeVar(0.2f);
        particles->setPosVar(CCPoint(12.f, 10.f));
        parent->addChild(particles, 100);
        particles->setPosition(icon->getPosition());
        particles->setPositionType(kCCPositionTypeGrouped);
        particles->resetSystem();
    }

    static void setCounterLabel(geode::Label* label, int value) {
        if (!label) return;
        bool isFomatted = Mod::get()->getSettingValue<bool>("formatted-label");
        label->setString(isFomatted ? GameToolbox::pointsToString(value).c_str() : numToString(value).c_str());
    }

    static CCRepeatForever* makeTintPulse(ccColor3B from, ccColor3B to) {
        return CCRepeatForever::create(CCSequence::create(
            CCTintTo::create(0.3f, from.r, from.g, from.b),
            CCTintTo::create(0.3f, to.r, to.g, to.b),
            nullptr));
    }

    template <typename IconType>
    IconType* addCounterRow(geode::Label*& label, int value, ccColor3B labelColor, int tag, IconType* icon, float iconScale = 0.f) {
        bool isFomatted = Mod::get()->getSettingValue<bool>("formatted-label");
        label = geode::Label::create(isFomatted ? GameToolbox::pointsToString(value).c_str() : numToString(value).c_str(), kFont);
        label->setAnchorPoint(CCPoint(1.f, 1.f));
        label->setScale(kCounterLabelScale);
        label->setColor(labelColor);
        label->setPosition(CCPoint(0.f, static_cast<float>(m_rewardCount) * -kCounterRowHeight));
        if (tag >= 0)
            label->setTag(tag);
        m_mainNode->addChild(label, 10);

        if (iconScale > 0.f)
            icon->setScale(iconScale);
        CCSize labelSize = label->getScaledContentSize();
        icon->setPosition(label->getPosition() + CCPoint(kCounterIconOffsetX, -0.5f - labelSize.height * 0.5f));
        m_mainNode->addChild(icon, 3);

        m_rewardCount++;
        return icon;
    }

    CCPoint counterIconPosition(CCNode* icon) {
        return this->convertToNodeSpace(icon->convertToWorldSpaceAR(CCPointZero));
    }

    void addToCounter(geode::Label* label, int& total, CCSprite* icon, int count) {
        if (!label) return;
        total += count;
        pulseSprite(icon);
        setCounterLabel(label, total);
    }

    CCParticleSystemQuad* addBurstFireball(float fireballSize, ccColor4F const& startColor, ccColor4F const& endColor) {
        auto fireball = CCParticleSystemQuad::create(kFireballEffect, false);
        if (!fireball)
            return nullptr;
        fireball->setTotalParticles(40);
        fireball->setStartSize(fireball->getStartSize() * fireballSize);
        fireball->setEndSize(fireball->getEndSize() * 0.1f);
        fireball->setStartSizeVar(0.f);
        fireball->setEndSizeVar(0.f);
        fireball->setStartColor(startColor);
        fireball->setEndColor(endColor);
        fireball->setStartColorVar(kNoColor);
        fireball->setEndColorVar(kNoColor);
        fireball->setLife(randomUnit() * 0.2f + 0.2f);
        fireball->setLifeVar(0.f);
        fireball->setPositionType(kCCPositionTypeFree);
        fireball->setAutoRemoveOnFinish(false);
        addChild(fireball, -1);
        return fireball;
    }

    void addExplodeWave(CCPoint position, ccColor4F const& startColor, ccColor4F const& endColor, ccColor3B waveColor) {
        auto burst = CCParticleSystemQuad::create(kExplodeEffect, false);
        if (!burst)
            return;
        burst->setPositionType(kCCPositionTypeGrouped);
        addChild(burst, 99);
        burst->setPosition(position);
        burst->setAutoRemoveOnFinish(true);
        burst->setStartColor(startColor);
        burst->setEndColor(endColor);
        burst->setStartColorVar(kNoColor);
        burst->setEndColorVar(kNoColor);
        burst->setSpeed(burst->getSpeed() * 0.8f);
        burst->setStartSize(burst->getStartSize() * 0.5f);
        burst->setEndSize(burst->getEndSize() * 0.1f);
        burst->resetSystem();
        auto wave = CCCircleWave::create(10.f, 110.f, 0.3f, false, true);
        wave->m_color = waveColor;
        wave->setPosition(position);
        addChild(wave, 9);
    }

    CurrencySprite* addPendingObject(CCSprite* source, CCPoint origin, CCPoint target, BurstLook const& look, float scale, int objectCount, ccColor3B color, bool trail, bool shine, bool blending) {
        if (!source || !source->getTexture())
            return nullptr;

        auto object = arcticwoof::currency::createSprite(source, color, shine);
        if (!object) return nullptr;

        float delayBase = m_time * 0.1f + look.base;

        CCPoint start = origin + CCPoint(randomOffset(10.f), randomOffset(10.f));
        if (auto burst = object->m_burstSprite) {
            if (blending)
                burst->setBlendFunc(ccBlendFunc{GL_SRC_ALPHA, GL_ONE});
            addChild(burst, -10);
            burst->setPosition(start);
            object->addFollower(burst);
            object->m_propagateScaleChanges = false;
            //arcticwoof::currency::addSpawnFlash(this, burst, start);
        }

        addChild(object, 10);
        object->m_spriteType = CurrencySpriteType::Orb;
        object->m_count = objectCount;
        object->m_unkFloat1 = randomUnit() * horizontalVelocity() * (randomUnit() > 0.5f ? 1.f : -1.f);
        object->m_unkFloat2 = (randomUnit() * 0.2f + 2.5f) * 4.f * verticalVelocityScale();
        object->m_unkFloat3 = homingSpeedMultiplier();
        object->m_remaining = randomUnit() * look.spread + delayBase;
        object->m_position = target + CCPoint(randomOffset(10.f), 0.f);
        object->setScale(scale);
        object->setPosition(start);
        object->setRotation(randomOffset(30.f));

        if (trail) {
            object->m_particleSystem = addBurstFireball(look.fireballSize, rgbaFromInts(color.r, color.g, color.b), shadeColor(color, 0.4f));
            if (object->m_particleSystem) {
                object->m_particleSystem->setPosition(start);
            }
        }

        m_objects->addObject(object);
        return object;
    }

    void addPendingCurrencyRows(CCPoint origin) {
        auto const& pending = CurrencyQueue::get()->pending();
        if (pending.empty())
            return;
        for (auto const& currency : pending) {
            if (!currency.icon)
                continue;
            geode::Label* label = nullptr;
            CCSize sourceSize = currency.icon->getContentSize();
            float longestSide = sourceSize.width > sourceSize.height ? sourceSize.width : sourceSize.height;
            float fit = longestSide > 0.f ? kCounterFitSize / longestSide : 1.f;
            CCSprite* icon = addCounterRow(label, currency.value, currency.color, -1, currency.icon, fit);
            if (!icon || !label)
                continue;

            m_fields->customColor = currency.color;

            Fields::PendingRow row;
            row.label = label;
            row.icon = icon;
            row.total = currency.value + currency.count;
            row.shown = currency.value;

            // the flying sprites use their own sprite, blending is only ever applied to them
            CCSprite* source = currency.currency ? currency.currency : currency.icon;
            BurstLook look = orbBurstLook(currency.count, m_time);

            int sprites = currency.count < kMaxObjects ? currency.count : kMaxObjects;
            if (sprites < 1)
                sprites = 1;

            std::vector<int> counts(sprites, 1);
            std::vector<float> scales(sprites, look.scale);
            for (int extra = currency.count - sprites; extra > 0; extra--) {
                int pick = static_cast<int>(randomUnit() * sprites);
                if (pick >= sprites)
                    pick = sprites - 1;
                counts[pick]++;
                if (scales[pick] < 3.f)
                    scales[pick] += 0.1f;
            }

            CCPoint target = counterIconPosition(icon);
            int trails = 0;
            for (int i = 0; i < sprites; i++) {
                auto object = addPendingObject(source, origin, target, look, scales[i], counts[i], currency.color, trails < kMaxFireballs, currency.shine, currency.blending);
                if (!object)
                    continue;
                trails++;
                row.objects.push_back(object);
            }
            row.remaining = static_cast<int>(row.objects.size());
            m_fields->pendingRows.push_back(row);
        }
        CurrencyQueue::get()->clear();
    }

    bool settlePendingObject(CurrencySprite* object) {
        auto& rows = m_fields->pendingRows;
        for (size_t i = 0; i < rows.size(); i++) {
            if (!rows[i].objects.empty()) {
                auto& row = rows[i];
                int slot = -1;
                for (size_t j = 0; j < row.objects.size(); j++) {
                    if (row.objects[j] == object) {
                        slot = static_cast<int>(j);
                        break;
                    }
                }
                if (slot < 0)
                    continue;

                row.objects[slot] = nullptr;

                row.shown += object->m_count;
                if (row.shown > row.total)
                    row.shown = row.total;
                if (row.label) {
                    pulseSprite(row.icon);
                    setCounterLabel(row.label, row.shown);
                }
                if (row.remaining > 0)
                    row.remaining--;
                if (row.remaining <= 0) {
                    rows.erase(rows.begin() + i);
                }
                return true;
            }
        }
        return false;
    }

    void flushPendingRows() {
        for (auto const& row : m_fields->pendingRows) {
            if (row.label)
                setCounterLabel(row.label, row.total);
        }
        m_fields->pendingRows.clear();
    }

    bool init(int orbs, int stars, int moons, int diamonds, CurrencySpriteType demonKey, int keyCount, CurrencySpriteType shardType, int shardsCount, CCPoint position, CurrencyRewardType rewardType, float yOffset, float time) {
        if (!CCLayer::init())
            return false;
        m_rewardType = rewardType;
        m_time = time;

        int keyKind = static_cast<int>(demonKey);
        int shardKind = static_cast<int>(shardType);
        if (keyKind != 0 && keyKind == shardKind) {
            keyCount += shardsCount;
            shardKind = 0;
        }

        CCSize winSize = CCDirector::sharedDirector()->getWinSize();
        auto texture = CCTextureCache::sharedTextureCache()->addImage(kGameSheet, false);
        m_orbBatchNode = CCSpriteBatchNode::createWithTexture(texture);
        m_orbBatchNode->setBlendFunc(ccBlendFunc{GL_SRC_ALPHA, GL_ONE});
        addChild(m_orbBatchNode, 1);
        m_currencyBatchNode = CCSpriteBatchNode::createWithTexture(texture);
        addChild(m_currencyBatchNode, 2);
        m_mainNode = CCNode::create();
        addChild(m_mainNode, 4);
        m_mainNode->setPosition(CCPoint(winSize.width - 40.f, winSize.height - 5.f + yOffset));

        auto gsm = GameStatsManager::sharedState();
        m_orbs = gsm->getStat(kOrbStat) - orbs;
        m_stars = gsm->getStat(kStarStat) - stars;
        m_moons = gsm->getStat(kMoonStat) - moons;
        m_diamonds = gsm->getStat(kDiamondStat) - diamonds;
        std::string keyStat = arcticwoof::currency::spriteTypeToStat(static_cast<CurrencySpriteType>(keyKind));
        if (keyStat.empty())
            keyKind = 0;
        else
            m_keys = gsm->getStat(keyStat.c_str()) - keyCount;
        std::string shardStat = arcticwoof::currency::spriteTypeToStat(static_cast<CurrencySpriteType>(shardKind));
        if (shardStat.empty())
            shardKind = 0;
        else
            m_shards = gsm->getStat(shardStat.c_str()) - shardsCount;
        m_rewardCount = 0;

        if (orbs > 0) {
            m_orbsSprite = addCounterRow(m_fields->orbsLabel, m_orbs, ccColor3B{150, 255, 255}, -1, CCSprite::createWithSpriteFrameName("currencyOrbIcon_001.png"));
            m_orbsPosition = counterIconPosition(m_orbsSprite);
            m_fields->orbsLabel->runAction(makeTintPulse(ccColor3B{0, 255, 255}, ccColor3B{150, 255, 255}));
            addCounterSparkle(m_orbsSprite, rgbaFromInts(0, 200, 255), rgbaFromInts(0, 0, 150));
        }
        if (stars > 0) {
            m_starsSprite = addCounterRow(m_fields->starsLabel, m_stars, ccColor3B{255, 200, 0}, -1, CCSprite::createWithSpriteFrameName("GJ_bigStar_001.png"), 0.5f);
            m_starsPosition = counterIconPosition(m_starsSprite);
            m_fields->starsLabel->runAction(makeTintPulse(ccColor3B{255, 255, 0}, ccColor3B{255, 200, 0}));
            addCounterSparkle(m_starsSprite, rgbaFromInts(255, 255, 0), rgbaFromInts(200, 0, 0));
        }
        if (moons > 0) {
            m_moonsSprite = addCounterRow(m_fields->moonsLabel, m_moons, ccColor3B{0, 255, 255}, -1, CCSprite::createWithSpriteFrameName("GJ_bigMoon_001.png"), 0.5f);
            m_moonsPosition = counterIconPosition(m_moonsSprite);
            m_fields->moonsLabel->runAction(makeTintPulse(ccColor3B{0, 255, 255}, ccColor3B{0, 200, 255}));
            addCounterSparkle(m_moonsSprite, rgbaFromInts(0, 255, 255), rgbaFromInts(0, 0, 200));
        }
        if (diamonds > 0) {
            m_diamondsSprite = addCounterRow(m_fields->diamondsLabel, m_diamonds, ccColor3B{255, 255, 255}, -1, CCSprite::createWithSpriteFrameName("GJ_bigDiamond_001.png"), 0.5f);
            m_diamondsPosition = counterIconPosition(m_diamondsSprite);
            addCounterSparkle(m_diamondsSprite, rgbaFromInts(255, 255, 255), rgbaFromInts(150, 255, 255));
        }
        if (keyKind > 0) {
            m_keysSprite = addCounterRow(m_fields->keysLabel, m_keys, ccColor3B{255, 255, 255}, keyKind, arcticwoof::currency::createSprite(static_cast<CurrencySpriteType>(keyKind), true), kCounterIconScale);
            m_keysPosition = counterIconPosition(m_keysSprite);
        }
        if (shardKind > 0) {
            m_shardsSprite = addCounterRow(m_fields->shardsLabel, m_shards, ccColor3B{255, 255, 255}, shardKind, arcticwoof::currency::createSprite(static_cast<CurrencySpriteType>(shardKind), true), kCounterIconScale);
            m_shardsPosition = counterIconPosition(m_shardsSprite);
        }
        m_objects = CCArray::create();
        m_objects->retain();
        addPendingCurrencyRows(position);

        CCPoint restingPosition = m_mainNode->getPosition();
        m_mainNode->setPosition(restingPosition + CCPoint(0.f, static_cast<float>(m_rewardCount) * kCounterRowHeight + 10.f));
        m_mainNode->runAction(CCEaseInOut::create(CCMoveTo::create(time * 0.5f, restingPosition), 2.f));

        float step = time * 0.2f;
        createObjectsFull(CurrencySpriteType::Orb, orbs, nullptr, position, 0.f);
        createObjectsFull(CurrencySpriteType::Star, stars, nullptr, position, orbs < 1 ? 0.f : step);
        createObjectsFull(CurrencySpriteType::Moon, moons, nullptr, position, orbs > 0 ? step : 0.f);
        createObjectsFull(CurrencySpriteType::Diamond, diamonds, nullptr, position, static_cast<float>((moons > 0) + (orbs > 0) + (stars > 0)) * step);

        auto isLateReward = [](int kind) {
            return kind == static_cast<int>(CurrencySpriteType::DemonKey) || kind == static_cast<int>(CurrencySpriteType::GoldKey);
        };
        float later = (static_cast<float>((diamonds > 0) + (moons > 0) + (orbs > 0) + (stars > 0)) * step + 0.1f) * time;
        if (keyKind != 0)
            createObjectsFull(static_cast<CurrencySpriteType>(keyKind), keyCount, nullptr, position, later + (isLateReward(keyKind) ? 0.2f : 0.f));
        if (shardKind != 0)
            createObjectsFull(static_cast<CurrencySpriteType>(shardKind), shardsCount, nullptr, position, later + (isLateReward(shardKind) ? 0.2f : 0.f));

        if (!m_particlesAdded && !m_fields->pendingRows.empty()) {
            m_particlesAdded = true;
            ccColor3B color = m_fields->customColor;
            addExplodeWave(position, rgbaFromInts(color.r, color.g, color.b), shadeColor(color, 0.4f), color);
        }

        m_objectsAdded = true;
        scheduleUpdate();
        return true;
    }

    void createObjectsFull(CurrencySpriteType type, int count, CCSprite* sprite, CCPoint position, float time) {
        if (count < 1)
            return;
        int kind = static_cast<int>(type);
        bool single = count == 1 || (kind != static_cast<int>(CurrencySpriteType::Orb) && kind != static_cast<int>(CurrencySpriteType::Star) && kind != static_cast<int>(CurrencySpriteType::Diamond) && kind != static_cast<int>(CurrencySpriteType::Moon));
        auto created = CCArray::create();
        float base = m_time;
        float spread = m_time * 0.3f;
        float scale = 1.f;
        float fireballSize = 1.f;
        CCPoint target;
        ccColor4F startColor{1.f, 1.f, 1.f, 1.f};
        ccColor4F endColor{1.f, 1.f, 1.f, 1.f};
        CCSpriteBatchNode* batch = nullptr;
        if (sprite) {
            scale = 1.2f;
            auto director = CCDirector::sharedDirector();
            target = CCPoint(director->getScreenRight() + 30.f, director->getScreenTop() + 30.f);
            endColor = rgbaFromInts(100, 100, 100);
        } else if (kind == static_cast<int>(CurrencySpriteType::Orb)) {
            batch = m_orbBatchNode;
            BurstLook look = orbBurstLook(count, m_time);
            scale = look.scale;
            fireballSize = look.fireballSize;
            startColor = look.startColor;
            endColor = look.endColor;
            base = look.base;
            spread = look.spread;
            target = m_orbsPosition;
        } else {
            batch = m_currencyBatchNode;
            if (kind == static_cast<int>(CurrencySpriteType::Star)) {
                scale = 0.7f;
                target = m_starsPosition;
                startColor = rgbaFromInts(255, 255, 0);
                endColor = rgbaFromInts(255, 150, 0);
            } else if (kind == static_cast<int>(CurrencySpriteType::Moon)) {
                scale = 0.7f;
                target = m_moonsPosition;
                startColor = rgbaFromInts(100, 255, 255);
                endColor = rgbaFromInts(0, 255, 255);
            } else if (kind == static_cast<int>(CurrencySpriteType::Diamond)) {
                scale = 0.6f;
                target = m_diamondsPosition;
                endColor = rgbaFromInts(150, 255, 255);
                fireballSize = 1.4f;
            } else {
                target = (m_fields->shardsLabel && m_fields->shardsLabel->getTag() == kind) ? m_shardsPosition : m_keysPosition;
                TrailLook look = trailLookFor(type);
                startColor = rgbaFromInts(look.start.r, look.start.g, look.start.b);
                endColor = rgbaFromInts(look.end.r, look.end.g, look.end.b);
                scale = look.scale;
            }
        }

        float delayBase = m_time * 0.1f + base + time;
        int made = 0;
        int fireballs = 0;
        for (; made < count && made < kMaxObjects; made++) {
            CCPoint start = position + CCPoint(randomOffset(10.f), randomOffset(10.f));
            CurrencySprite* object;
            if (!sprite) {
                object = arcticwoof::currency::createSprite(type, false);
                if (object && batch)
                    batch->addChild(object);
            } else {
                object = arcticwoof::currency::createSpriteFromIcon(sprite);
                if (object)
                    addChild(object, 10);
            }
            if (!object)
                continue;
            if (object->m_burstSprite) {
                m_orbBatchNode->addChild(object->m_burstSprite, -10);
                object->m_burstSprite->setPosition(start);
                object->addFollower(object->m_burstSprite);
                object->m_propagateScaleChanges = false;
            }
            object->setScale(scale);
            object->setPosition(start);
            object->m_unkFloat2 = randomUnit() * 3.f * 4.f * verticalVelocityScale();
            float direction = randomUnit() > 0.5f ? 1.f : -1.f;
            object->m_unkFloat1 = randomUnit() * horizontalVelocity() * direction;
            object->m_unkFloat3 = homingSpeedMultiplier();
            object->m_remaining = randomUnit() * spread + delayBase;
            if (kind != static_cast<int>(CurrencySpriteType::Orb))
                object->setRotation(randomOffset(30.f));
            object->m_position = target + CCPoint(randomOffset(10.f), 0.f);
            if (sprite || single)
                object->m_unkFloat2 = (randomUnit() * 0.2f + 2.5f) * 4.f * verticalVelocityScale();

            m_objects->addObject(object);
            created->addObject(object);

            if (fireballs < kMaxFireballs) {
                fireballs++;
                object->m_particleSystem = addBurstFireball(fireballSize, startColor, endColor);
                if (object->m_particleSystem)
                    object->m_particleSystem->setPosition(object->getPosition());
            }
        }
        for (int extra = count - made; extra > 0; extra--) {
            auto object = static_cast<CurrencySprite*>(created->objectAtIndex(
                geode::utils::random::generate<unsigned int>(0u, created->count())));
            object->m_count++;
            if (object->getScale() < 3.f)
                object->setScale(object->getScale() + 0.1f);
        }

        if (m_particlesAdded && !m_objectsAdded)
            return;
        m_particlesAdded = true;
        ccColor3B waveColor{255, 255, 255};
        ccColor4F waveStart = rgbaFromInts(255, 255, 255);
        ccColor4F waveEnd = rgbaFromInts(150, 255, 255);
        if (kind == static_cast<int>(CurrencySpriteType::Orb) || kind == static_cast<int>(CurrencySpriteType::Moon)) {
            waveColor = ccColor3B{0, 255, 255};
            waveStart = rgbaFromInts(0, 255, 255);
            waveEnd = rgbaFromInts(0, 150, 255);
        } else if (kind == static_cast<int>(CurrencySpriteType::Star)) {
            waveColor = ccColor3B{255, 255, 0};
            waveStart = rgbaFromInts(255, 255, 0);
            waveEnd = rgbaFromInts(255, 150, 0);
        }
        addExplodeWave(position, waveStart, waveEnd, waveColor);
    }

    void pulseSprite(CCSprite* sprite) {
        if (sprite->getActionByTag(99))
            return;
        auto grow = CCEaseOut::create(CCScaleTo::create(0.08f, sprite->getScale() * 1.5f), 1.8f);
        auto shrink = CCEaseIn::create(CCScaleTo::create(0.08f, sprite->getScale()), 1.8f);
        auto pulse = CCSequence::create(grow, shrink, nullptr);
        pulse->setTag(99);
        sprite->runAction(pulse);
    }

    void update(float dt) {
        m_elapsed += dt;
        for (auto const& row : m_fields->pendingRows) {
            if (!row.icon) continue;
            CCPoint target = counterIconPosition(row.icon);
            for (auto object : row.objects) {
                if (object)
                    object->m_position = target;
            }
        }
        float frames = dt * 60.f;
        CCSize winSize = CCDirector::sharedDirector()->getWinSize();
        float ceiling = winSize.height - 6.f;
        float width = winSize.width;
        float gravity = frames * gravityPerFrame();
        float acceleration = frames * homingAccelerationPerFrame();
        unsigned int index = 0;
        while (index < m_objects->count()) {
            auto object = static_cast<CurrencySprite*>(m_objects->objectAtIndex(index));
            bool removed = false;
            CCPoint position = object->getPosition();
            object->m_remaining -= dt;
            if (object->m_remaining <= 0.f) {
                CCPoint target = object->m_position;
                float distance = ccpDistance(position, target);
                if (distance > 5.f) {
                    float dx = target.x - position.x;
                    float dy = target.y - position.y;
                    float divisor = (distance / 10.f + 10.f) / object->m_unkFloat3;
                    float mx = (dx / divisor) * frames;
                    float my = (dy / divisor) * frames;
                    if ((0.f < dx && dx < mx) || (dx < 0.f && mx < dx))
                        mx = dx;
                    if ((0.f < dy && dy < my) || (dy < 0.f && my < dy))
                        my = dy;
                    object->setPosition(CCPoint(mx + position.x, my + position.y));
                    object->m_unkFloat3 = acceleration / m_time + object->m_unkFloat3;
                } else {
                    if (object->m_particleSystem) {
                        object->m_particleSystem->stopSystem();
                        object->m_particleSystem->removeFromParent();
                        object->m_particleSystem = nullptr;
                    }
                    if (!settlePendingObject(object)) {
                        int kind = static_cast<int>(object->m_spriteType);
                        if (kind == static_cast<int>(CurrencySpriteType::Orb))
                            addToCounter(m_fields->orbsLabel, m_orbs, m_orbsSprite, object->m_count);
                        else if (kind == static_cast<int>(CurrencySpriteType::Star))
                            addToCounter(m_fields->starsLabel, m_stars, m_starsSprite, object->m_count);
                        else if (kind == static_cast<int>(CurrencySpriteType::Moon))
                            addToCounter(m_fields->moonsLabel, m_moons, m_moonsSprite, object->m_count);
                        else if (kind == static_cast<int>(CurrencySpriteType::Diamond))
                            addToCounter(m_fields->diamondsLabel, m_diamonds, m_diamondsSprite, object->m_count);
                        else if (!m_fields->shardsLabel || m_fields->shardsLabel->getTag() != kind)
                            addToCounter(m_fields->keysLabel, m_keys, m_keysSprite, object->m_count);
                        else
                            addToCounter(m_fields->shardsLabel, m_shards, m_shardsSprite, object->m_count);
                    }
                    object->runAction(CCSequence::create(
                        CCScaleTo::create(0.1f, 0.1f),
                        CCCallFunc::create(object,
                            callfunc_selector(CCNode::removeMeAndCleanup)),
                        nullptr));
                    if (object->m_burstSprite) {
                        object->m_burstSprite->runAction(CCSequence::create(
                            CCScaleTo::create(0.1f, 0.1f),
                            CCCallFunc::create(
                                object->m_burstSprite,
                                callfunc_selector(CCNode::removeMeAndCleanup)),
                            nullptr));
                    }
                    m_objects->removeObjectAtIndex(index, true);
                    removed = true;
                }
            } else {
                float speedY = object->m_unkFloat2;
                object->m_unkFloat2 = speedY - gravity;
                CCPoint next = position + CCPoint(frames * object->m_unkFloat1,
                                              (speedY - gravity) * frames);
                bool heavy = object->m_spriteType == CurrencySpriteType::Star ||
                             object->m_spriteType == CurrencySpriteType::Moon;
                if (next.y > ceiling) {
                    next.y = ceiling;
                    object->m_unkFloat2 =
                        heavy ? object->m_unkFloat2 * -0.9f
                              : (-0.6f - randomUnit() * 0.3f) * object->m_unkFloat2;
                } else if (next.y < 6.f) {
                    next.y = 6.f;
                    float bounced =
                        heavy ? object->m_unkFloat2 * -0.9f
                              : (-0.6f - randomUnit() * 0.3f) * object->m_unkFloat2;
                    object->m_unkFloat2 = bounced;
                    if (bounced < 4.f) {
                        float r = randomUnit();
                        object->m_unkFloat2 = r + r + 4.f;
                    }
                }
                if (next.x < 6.f) {
                    next.x = 6.f;
                    object->m_unkFloat1 *= -0.9f;
                } else if (width - 6.f < next.x) {
                    next.x = width - 6.f;
                    object->m_unkFloat1 *= -0.9f;
                }
                object->setPosition(next);
            }
            if (!removed && object->m_particleSystem)
                object->m_particleSystem->setPosition(object->getPosition());
            if (!removed)
                index++;
        }
        if (m_objects->count() != 0)
            return;
        if (!m_fields->pendingRows.empty())
            flushPendingRows();
        unscheduleUpdate();
        auto grow = CCEaseInOut::create(CCScaleTo::create(0.2f, 1.2f), 2.f);
        auto shrink = CCEaseInOut::create(CCScaleTo::create(0.2f, 1.f), 2.f);
        auto leave = CCEaseInOut::create(
            CCMoveBy::create(
                (static_cast<float>(m_rewardCount - 1) * 0.1f + 0.5f) * m_time,
                CCPoint(0.f, static_cast<float>(m_rewardCount) * kCounterRowHeight + 20.f)),
            2.f);
        m_mainNode->runAction(CCSequence::create(
            grow, shrink, leave, CCCallFunc::create(this, callfunc_selector(CCNode::removeMeAndCleanup)), nullptr));
        if (m_delegate)
            m_delegate->currencyWillExit(this);
    }
};
