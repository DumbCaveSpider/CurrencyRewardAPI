// recreated the entire CurrencyRewardLayer. this is mainly for me to have a more flexible currency reward layer
// instead of having to hook the vanilla currency reward layer. plus its custom made :)
// most of the code here is from vanilla CurrencyRewardLayer class but did some modification to work with custom currency sprites
// its mostly terribly written code :(

#include <Geode/Geode.hpp>
#include <Geode/utils/random.hpp>
#include <Geode/modify/CurrencyRewardLayer.hpp>
#include "CurrencyRegistry.hpp"
#include "CurrencySpriteKit.hpp"
#include <algorithm>
#include <vector>

using namespace geode::prelude;

static constexpr int kMaxObjects = 60;
static constexpr int kMaxFireballs = 20;
static constexpr float kRowHeight = 30.f;
static constexpr float kCustomIconFitSize = 28.f;

static constexpr ccColor4F kNoColor{0.f, 0.f, 0.f, 0.f};

// replaces vanilla's rand() / 32767.f, which breaks on Android
static float randomUnit() {
    return geode::utils::random::generate<float>();
}

static float randomOffset(float magnitude) {
    return (randomUnit() * 2.f - 1.f) * magnitude;
}

// mod settings; the defaults are vanilla
static constexpr float kVanillaVerticalVelocity = 10.f;  // (0.2 * 0 + 2.5) * 4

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

static float gravityPerFrame() {
    return static_cast<float>(Mod::get()->getSettingValue<double>("gravity"));
}

static float homingAccelerationPerFrame() {
    return static_cast<float>(Mod::get()->getSettingValue<double>("homing-acceleration"));
}

static std::string counterText(int value) {
    if (Mod::get()->getSettingValue<bool>("formatted-label")) return GameToolbox::pointsToString(value);
    return numToString(value);
}

static ccColor4F rgba(int r, int g, int b) {
    return ccColor4F{static_cast<float>(r) / 255.f, static_cast<float>(g) / 255.f, static_cast<float>(b) / 255.f, 1.f};
}

static ccColor4F shadeColor(ccColor3B color, float factor) {
    return rgba(static_cast<int>(static_cast<float>(color.r) * factor),
        static_cast<int>(static_cast<float>(color.g) * factor),
        static_cast<int>(static_cast<float>(color.b) * factor));
}

static CCRepeatForever* makeTintPulse(ccColor3B from, ccColor3B to, float duration = 0.3f) {
    return CCRepeatForever::create(CCSequence::create(
        CCTintTo::create(duration, from.r, from.g, from.b),
        CCTintTo::create(duration, to.r, to.g, to.b),
        nullptr));
}

// the sparkle on a counter icon
static void addCounterSparkle(CCNode* parent, CCNode* icon, ccColor4F start, ccColor4F end) {
    auto particles = CCParticleSystemQuad::create("keyEffect.plist", false);
    if (!particles) return;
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

// the fireball trailing a flying object until it arrives
static CCParticleSystemQuad* createFireball(float fireballSize, ccColor4F const& startColor, ccColor4F const& endColor) {
    auto fireball = CCParticleSystemQuad::create("fireballEffect.plist", false);
    if (!fireball) return nullptr;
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
    return fireball;
}

// a new particle system with the settings of a CurrencyQueue's template particle, so every flying sprite gets its own trail
static CCParticleSystemQuad* copyParticle(CCParticleSystemQuad* source) {
    if (!source) return nullptr;
    auto copy = CCParticleSystemQuad::createWithTotalParticles(source->getTotalParticles(), false);
    if (!copy) return nullptr;
    copy->setTexture(source->getTexture());
    copy->setBlendFunc(source->getBlendFunc());
    copy->setOpacityModifyRGB(source->getOpacityModifyRGB());
    copy->setDuration(source->getDuration());
    copy->setPosVar(source->getPosVar());
    copy->setLife(source->getLife());
    copy->setLifeVar(source->getLifeVar());
    copy->setAngle(source->getAngle());
    copy->setAngleVar(source->getAngleVar());
    copy->setStartSize(source->getStartSize());
    copy->setStartSizeVar(source->getStartSizeVar());
    copy->setEndSize(source->getEndSize());
    copy->setEndSizeVar(source->getEndSizeVar());
    copy->setStartColor(source->getStartColor());
    copy->setStartColorVar(source->getStartColorVar());
    copy->setEndColor(source->getEndColor());
    copy->setEndColorVar(source->getEndColorVar());
    copy->setStartSpin(source->getStartSpin());
    copy->setStartSpinVar(source->getStartSpinVar());
    copy->setEndSpin(source->getEndSpin());
    copy->setEndSpinVar(source->getEndSpinVar());
    copy->setEmissionRate(source->getEmissionRate());
    copy->setEmitterMode(source->getEmitterMode());
    if (source->getEmitterMode() == kCCParticleModeGravity) {
        copy->setGravity(source->getGravity());
        copy->setSpeed(source->getSpeed());
        copy->setSpeedVar(source->getSpeedVar());
        copy->setTangentialAccel(source->getTangentialAccel());
        copy->setTangentialAccelVar(source->getTangentialAccelVar());
        copy->setRadialAccel(source->getRadialAccel());
        copy->setRadialAccelVar(source->getRadialAccelVar());
        copy->setRotationIsDir(source->getRotationIsDir());
    } else {
        copy->setStartRadius(source->getStartRadius());
        copy->setStartRadiusVar(source->getStartRadiusVar());
        copy->setEndRadius(source->getEndRadius());
        copy->setEndRadiusVar(source->getEndRadiusVar());
        copy->setRotatePerSecond(source->getRotatePerSecond());
        copy->setRotatePerSecondVar(source->getRotatePerSecondVar());
    }
    copy->setScale(source->getScale());
    copy->setPositionType(kCCPositionTypeFree);
    copy->setAutoRemoveOnFinish(false);
    return copy;
}

// the burst particles and circle wave where the objects come out
static void addExplodeWave(CCNode* parent, CCPoint position, ccColor4F const& startColor, ccColor4F const& endColor, ccColor3B waveColor) {
    if (auto burst = CCParticleSystemQuad::create("explodeEffect.plist", false)) {
        burst->setPositionType(kCCPositionTypeGrouped);
        parent->addChild(burst, 99);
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
    }
    auto wave = CCCircleWave::create(10.f, 110.f, 0.3f, false, true);
    wave->m_color = waveColor;
    wave->setPosition(position);
    parent->addChild(wave, 9);
}

class $modify(CRCurrencyRewardLayer, CurrencyRewardLayer) {
    // a counter row for a currency queued through arcticwoof::CurrencyQueue
    struct CustomRow {
        Ref<arcticwoof::CurrencyQueue> currency;
        CCLabelBMFont* label = nullptr;
        CCSprite* icon = nullptr;
        CCPoint position;  // where its objects fly to
        int shown = 0;
    };

    struct Fields {
        std::vector<CustomRow> customRows;
        std::vector<std::pair<CurrencySprite*, size_t>> customObjects;  // flying object -> index in customRows
    };

    static void onModify(auto& self) {
        (void)self.setHookPriorityPre("CurrencyRewardLayer::init", Priority::Replace);
        (void)self.setHookPriorityPre("CurrencyRewardLayer::update", Priority::Replace);
        (void)self.setHookPriorityPre("CurrencyRewardLayer::createObjectsFull", Priority::Replace);
        (void)self.setHookPriorityPre("CurrencyRewardLayer::pulseSprite", Priority::Replace);
    }

    // a counter label in the next row; returns its scaled size
    CCSize addCounterLabel(CCLabelBMFont*& label, int value, ccColor3B color, int tag) {
        label = CCLabelBMFont::create(counterText(value).c_str(), "bigFont.fnt");
        m_mainNode->addChild(label, 10);
        label->setAnchorPoint(CCPoint(1.f, 1.f));
        label->setScale(0.6f);
        label->setColor(color);
        label->setPosition(CCPoint(0.f, static_cast<float>(m_rewardCount * -30)));
        if (tag >= 0) label->setTag(tag);
        CCSize size = label->getContentSize();
        size.width *= label->getScale();
        size.height *= label->getScale();
        return size;
    }

    // puts the icon next to its label; returns where the objects fly to
    CCPoint placeCounterIcon(CCNode* icon, CCLabelBMFont* label, CCSize size) {
        icon->setPosition(label->getPosition() + CCPoint(15.f, -0.5f - size.height * 0.5f));
        return m_mainNode->convertToWorldSpace(icon->getPosition());
    }

    void addCustomRows() {
        auto const& pending = CurrencyRegistry::get()->pending();
        for (auto const& queued : pending) {
            arcticwoof::CurrencyQueue* currency = queued;
            if (!currency || !currency->getSprite() || currency->getCount() < 1) continue;
            // hidden on the end screen: stays queued for the next reward layer
            if (!CurrencyRegistry::get()->showsNow(currency)) continue;
            auto icon = currency->getSprite();
            // the same sprite can only be on one layer at a time
            if (icon->getParent()) icon->removeFromParent();

            CustomRow row;
            row.currency = currency;
            row.shown = currency->getValue();
            CCSize size = addCounterLabel(row.label, row.shown, currency->getColor(), -1);
            m_rewardCount++;
            CCSize iconSize = icon->getContentSize();
            float longestSide = std::max(iconSize.width, iconSize.height);
            icon->setScale(longestSide > 0.f ? kCustomIconFitSize / longestSide : 1.f);
            m_mainNode->addChild(icon, 3);
            row.icon = icon;
            row.position = placeCounterIcon(icon, row.label, size);
            if (currency->hasPulse())
                row.label->runAction(makeTintPulse(currency->getPulseStart(), currency->getPulseEnd(), currency->getPulseDuration()));
            m_fields->customRows.push_back(row);
        }
        // the rows hold their own references, the temporary currencies shown here are done with
        for (auto const& row : m_fields->customRows) {
            if (row.currency->isTemporary()) CurrencyRegistry::get()->remove(row.currency);
        }
    }

    // one counter row per currency gained, stacked down from the top right, then the objects themselves
    bool init(int orbs, int stars, int moons, int diamonds, CurrencySpriteType demonKey, int keyCount, CurrencySpriteType shardType, int shardsCount, CCPoint position, CurrencyRewardType rewardType, float yOffset, float time) {
        if (!CCLayer::init()) return false;
        if (Mod::get()->getSettingValue<bool>("disable-custom-currency")) {
            return CurrencyRewardLayer::init(orbs, stars, moons, diamonds, demonKey, keyCount, shardType, shardsCount, position, rewardType, yOffset, time);
        }
        m_rewardType = rewardType;
        m_time = time;
        int keyType = static_cast<int>(demonKey);
        int secondType = static_cast<int>(shardType);
        if (keyType != 0 && keyType == secondType) {
            keyCount += shardsCount;
            secondType = 0;
        }
        CCSize winSize = CCDirector::sharedDirector()->getWinSize();
        auto texture = CCTextureCache::sharedTextureCache()->addImage("GJ_GameSheet03.png", false);
        m_orbBatchNode = CCSpriteBatchNode::createWithTexture(texture);
        m_orbBatchNode->setBlendFunc(ccBlendFunc{GL_SRC_ALPHA, GL_ONE});
        addChild(m_orbBatchNode, 1);
        m_currencyBatchNode = CCSpriteBatchNode::createWithTexture(texture);
        addChild(m_currencyBatchNode, 2);
        m_mainNode = CCNode::create();
        m_mainNode->setContentSize(CCSizeZero);
        addChild(m_mainNode, 4);
        CCPoint corner(winSize.width - 40.f, winSize.height - 5.f + yOffset);
        m_mainNode->setPosition(corner);

        auto gsm = GameStatsManager::sharedState();
        m_orbs = gsm->getStat("14") - orbs;
        m_stars = gsm->getStat("6") - stars;
        m_moons = gsm->getStat("28") - moons;
        m_diamonds = gsm->getStat("13") - diamonds;
        std::string keyStat = arcticwoof::currency::spriteTypeToStat(static_cast<CurrencySpriteType>(keyType));
        int keyKind = 0;
        if (!keyStat.empty()) {
            m_keys = gsm->getStat(keyStat.c_str()) - keyCount;
            keyKind = keyType;
        }
        std::string shardStat = arcticwoof::currency::spriteTypeToStat(static_cast<CurrencySpriteType>(secondType));
        int shardKind = 0;
        if (!shardStat.empty()) {
            m_shards = gsm->getStat(shardStat.c_str()) - shardsCount;
            shardKind = secondType;
        }
        m_rewardCount = 0;

        if (orbs > 0) {
            CCSize size = addCounterLabel(m_orbsLabel, m_orbs, ccColor3B{150, 255, 255}, -1);
            m_rewardCount++;
            auto icon = CCSprite::createWithSpriteFrameName("currencyOrbIcon_001.png");
            m_mainNode->addChild(icon, 3);
            m_orbsPosition = placeCounterIcon(icon, m_orbsLabel, size);
            m_orbsSprite = icon;
            icon->runAction(makeTintPulse(ccColor3B{0, 255, 255}, ccColor3B{150, 255, 255}));
            addCounterSparkle(m_mainNode, icon, rgba(0, 200, 255), rgba(0, 0, 150));
        }
        if (stars > 0) {
            CCSize size = addCounterLabel(m_starsLabel, m_stars, ccColor3B{255, 200, 0}, -1);
            m_rewardCount++;
            auto icon = CCSprite::createWithSpriteFrameName("GJ_bigStar_001.png");
            icon->setScale(0.5f);
            m_mainNode->addChild(icon, 3);
            m_starsPosition = placeCounterIcon(icon, m_starsLabel, size);
            m_starsSprite = icon;
            icon->runAction(makeTintPulse(ccColor3B{255, 255, 0}, ccColor3B{255, 200, 0}));
            addCounterSparkle(m_mainNode, icon, rgba(255, 255, 0), rgba(200, 0, 0));
        }
        if (moons > 0) {
            CCSize size = addCounterLabel(m_moonsLabel, m_moons, ccColor3B{0, 255, 255}, -1);
            m_rewardCount++;
            auto icon = CCSprite::createWithSpriteFrameName("GJ_bigMoon_001.png");
            icon->setScale(0.5f);
            m_mainNode->addChild(icon, 3);
            m_moonsPosition = placeCounterIcon(icon, m_moonsLabel, size);
            m_moonsSprite = icon;
            icon->runAction(makeTintPulse(ccColor3B{0, 255, 255}, ccColor3B{0, 200, 255}));
            addCounterSparkle(m_mainNode, icon, rgba(0, 255, 255), rgba(0, 0, 200));
        }
        if (diamonds > 0) {
            CCSize size = addCounterLabel(m_diamondsLabel, m_diamonds, ccColor3B{255, 255, 255}, -1);
            m_rewardCount++;
            auto icon = CCSprite::createWithSpriteFrameName("GJ_bigDiamond_001.png");
            icon->setScale(0.5f);
            m_mainNode->addChild(icon, 3);
            m_diamondsPosition = placeCounterIcon(icon, m_diamondsLabel, size);
            m_diamondsSprite = icon;
            addCounterSparkle(m_mainNode, icon, rgba(255, 255, 255), rgba(150, 255, 255));
        }
        if (keyKind > 0) {
            CCSize size = addCounterLabel(m_keysLabel, m_keys, ccColor3B{255, 255, 255}, keyKind);
            m_rewardCount++;
            auto icon = arcticwoof::currency::createSprite(static_cast<CurrencySpriteType>(keyKind), true);
            m_mainNode->addChild(icon, 3);
            m_keysPosition = placeCounterIcon(icon, m_keysLabel, size);
            icon->setScale(0.65f);
            m_keysSprite = icon;
        }
        if (shardKind > 0) {
            CCSize size = addCounterLabel(m_shardsLabel, m_shards, ccColor3B{255, 255, 255}, shardKind);
            m_rewardCount++;
            auto icon = arcticwoof::currency::createSprite(static_cast<CurrencySpriteType>(shardKind), true);
            m_mainNode->addChild(icon, 3);
            m_shardsPosition = placeCounterIcon(icon, m_shardsLabel, size);
            icon->setScale(0.65f);
            m_shardsSprite = icon;
        }
        addCustomRows();

        // the counters slide down into view
        CCPoint restingPosition = m_mainNode->getPosition();
        m_mainNode->setPosition(m_mainNode->getPosition() + CCPoint(0.f, static_cast<float>(m_rewardCount * 30 + 10)));
        m_mainNode->runAction(CCEaseInOut::create(CCMoveTo::create(time * 0.5f, restingPosition), 2.f));

        m_objects = CCArray::create();
        m_objects->retain();
        float step = time * 0.2f;
        createObjectsFull(CurrencySpriteType::Orb, orbs, nullptr, position, 0.f);
        createObjectsFull(CurrencySpriteType::Star, stars, nullptr, position, orbs < 1 ? 0.f : step);
        createObjectsFull(CurrencySpriteType::Moon, moons, nullptr, position, orbs > 0 ? step : 0.f);
        createObjectsFull(CurrencySpriteType::Diamond, diamonds, nullptr, position, static_cast<float>((moons > 0) + (orbs > 0) + (stars > 0)) * step);
        float later = (static_cast<float>((diamonds > 0) + (moons > 0) + (orbs > 0) + (stars > 0)) * step + 0.1f) * time;
        float keyDelay = later + ((keyKind == 9 || keyKind == 16) ? 0.2f : 0.f);
        float shardDelay = later + ((shardKind == 9 || shardKind == 16) ? 0.2f : 0.f);
        if (keyKind != 0)
            createObjectsFull(static_cast<CurrencySpriteType>(keyKind), keyCount, nullptr, position, keyDelay);
        if (shardKind != 0)
            createObjectsFull(static_cast<CurrencySpriteType>(shardKind), shardsCount, nullptr, position, shardDelay);
        for (size_t i = 0; i < m_fields->customRows.size(); i++)
            createCustomObjects(i, position);
        m_objectsAdded = true;
        scheduleUpdate();
        return true;
    }

    // sets up a launched object the way vanilla does, with the velocities from the mod settings
    void launchObject(CurrencySprite* object, CCPoint start, CCPoint target, float scale, float spread, float delayBase, bool rotate, bool single) {
        object->setScale(scale);
        object->setPosition(start);
        object->m_unkFloat2 = randomUnit() * 3.f * 4.f * verticalVelocityScale();
        float direction = randomUnit() > 0.5f ? 1.f : -1.f;
        object->m_unkFloat1 = randomUnit() * horizontalVelocity() * direction;
        object->m_unkFloat3 = homingSpeedMultiplier();
        object->m_remaining = randomUnit() * spread + delayBase;
        if (rotate) object->setRotation(randomOffset(30.f));
        object->m_position = target + CCPoint(randomOffset(10.f), 0.f);
        if (single) object->m_unkFloat2 = (randomUnit() * 0.2f + 2.5f) * 4.f * verticalVelocityScale();
    }

    // up to 60 objects (extra counts are merged into random ones) burst out of `position`, each trailed by a fireball
    // until it starts flying; the first call also adds the burst particles and a circle wave
    void createObjectsFull(CurrencySpriteType type, int count, CCSprite* sprite, CCPoint position, float time) {
        if (Mod::get()->getSettingValue<bool>("disable-custom-currency")) {
            return CurrencyRewardLayer::createObjectsFull(type, count, sprite, position, time);
        }
        if (count < 1) return;
        int kind = static_cast<int>(type);
        bool single = count == 1 || (static_cast<unsigned int>(kind - 1) > 2 && kind != 15);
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
            endColor = rgba(100, 100, 100);
        } else if (kind == 1) {
            batch = m_orbBatchNode;
            fireballSize = 0.7f;
            if (count < 10) {
                spread = 0.2f;
                base = 0.8f;
            } else if (count > 400) {
                spread = 0.9f;
                scale = 0.8f;
            } else if (count > 300) {
                spread = 0.8f;
                scale = 0.8f;
            } else if (count > 200) {
                spread = 0.7f;
                scale = 0.8f;
            } else if (count > 100) {
                spread = 0.6f;
                scale = 0.9f;
            } else if (count > 50) {
                spread = 0.5f;
                scale = 0.9f;
            } else if (count > 30) {
                spread = 0.4f;
                scale = 0.95f;
            } else if (count > 20) {
                scale = 0.95f;
            }
            startColor = rgba(0, 200, 255);
            endColor = rgba(0, 50, 255);
            target = m_orbsPosition;
        } else {
            batch = m_currencyBatchNode;
            if (kind == 2) {
                scale = 0.7f;
                target = m_starsPosition;
                startColor = rgba(255, 255, 0);
                endColor = rgba(255, 150, 0);
            } else if (kind == 15) {
                scale = 0.7f;
                target = m_moonsPosition;
                startColor = rgba(100, 255, 255);
                endColor = rgba(0, 255, 255);
            } else if (kind == 3) {
                scale = 0.6f;
                target = m_diamondsPosition;
                endColor = rgba(150, 255, 255);
                fireballSize = 1.4f;
            } else {
                target = (m_shardsLabel && m_shardsLabel->getTag() == kind) ? m_shardsPosition : m_keysPosition;
                scale = 0.8f;
                int sr = 255, sg = 255, sb = 255, er = 255, eg = 255, eb = 255;
                switch (kind) {
                    case 4:
                        sb = 0;
                        eg = 150;
                        eb = 0;
                        break;
                    case 5:
                        sr = 100;
                        er = 0;
                        eg = 200;
                        break;
                    case 6:
                        sr = 200;
                        sb = 0;
                        er = 0;
                        eb = 0;
                        break;
                    case 7:
                        sg = 0;
                        eg = 0;
                        er = 150;
                        break;
                    case 8:
                        sg = 150;
                        sb = 0;
                        eg = 0;
                        eb = 0;
                        break;
                    case 9:
                        scale = 1.f;
                        er = 0;
                        eg = 0;
                        eb = 0;
                        break;
                    case 16:
                        scale = 1.f;
                        sg = 200;
                        sb = 0;
                        er = 0;
                        eg = 0;
                        eb = 0;
                        break;
                    default: break;
                }
                startColor = rgba(sr, sg, sb);
                endColor = rgba(er, eg, eb);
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
                if (object) batch->addChild(object);
            } else {
                object = arcticwoof::currency::createSpriteFromIcon(sprite);
                if (object) addChild(object, 10);
            }
            if (!object) continue;
            if (object->m_burstSprite) {
                m_orbBatchNode->addChild(object->m_burstSprite, -10);
                object->m_burstSprite->setPosition(start);
                object->addFollower(object->m_burstSprite);
                object->m_propagateScaleChanges = false;
            }
            launchObject(object, start, target, scale, spread, delayBase, kind != 1, sprite || single);
            m_objects->addObject(object);
            created->addObject(object);
            if (fireballs < kMaxFireballs) {
                if (auto fireball = createFireball(fireballSize, startColor, endColor)) {
                    fireballs++;
                    addChild(fireball, -1);
                    object->m_particleSystem = fireball;
                    fireball->setPosition(object->getPosition());
                }
            }
        }
        mergeExtraCounts(created, count - made);

        if (m_particlesAdded && !m_objectsAdded) return;
        m_particlesAdded = true;
        ccColor3B waveColor{255, 255, 255};
        ccColor4F waveStart = rgba(255, 255, 255);
        ccColor4F waveEnd = rgba(150, 255, 255);
        if (kind == 1 || kind == 15) {
            waveColor = ccColor3B{0, 255, 255};
            waveStart = rgba(0, 255, 255);
            waveEnd = rgba(0, 150, 255);
        } else if (kind == 2) {
            waveColor = ccColor3B{255, 255, 0};
            waveStart = rgba(255, 255, 0);
            waveEnd = rgba(255, 150, 0);
        }
        addExplodeWave(this, position, waveStart, waveEnd, waveColor);
    }

    // the counts that did not fit in the 60 objects go to random ones, which grow a little for each
    static void mergeExtraCounts(CCArray* created, int extra) {
        if (created->count() == 0) return;
        for (; extra > 0; extra--) {
            auto object = static_cast<CurrencySprite*>(created->objectAtIndex(
                geode::utils::random::generate<unsigned int>(0u, created->count())));
            object->m_count++;
            if (object->getScale() < 3.f) object->setScale(object->getScale() + 0.1f);
        }
    }

    // createObjectsFull for a queued currency: its flying sprite (unbatched, so any texture works), tint, shine,
    // blending and trail particle; looks like an orb burst of the same count
    void createCustomObjects(size_t rowIndex, CCPoint position) {
        auto const& row = m_fields->customRows[rowIndex];
        auto currency = row.currency.data();
        int count = currency->getCount();
        CCSprite* source = currency->getFlyingCurrencySprite();
        ccColor3B color = currency->getColor();

        float base = m_time;
        float spread = m_time * 0.3f;
        float scale = 1.f;
        if (count < 10) {
            spread = 0.2f;
            base = 0.8f;
        } else if (count > 400) {
            spread = 0.9f;
            scale = 0.8f;
        } else if (count > 300) {
            spread = 0.8f;
            scale = 0.8f;
        } else if (count > 200) {
            spread = 0.7f;
            scale = 0.8f;
        } else if (count > 100) {
            spread = 0.6f;
            scale = 0.9f;
        } else if (count > 50) {
            spread = 0.5f;
            scale = 0.9f;
        } else if (count > 30) {
            spread = 0.4f;
            scale = 0.95f;
        } else if (count > 20) {
            scale = 0.95f;
        }

        auto created = CCArray::create();
        float delayBase = m_time * 0.1f + base;
        int made = 0;
        int fireballs = 0;
        for (; made < count && made < kMaxObjects; made++) {
            CCPoint start = position + CCPoint(randomOffset(10.f), randomOffset(10.f));
            auto object = arcticwoof::currency::createSprite(source, color, currency->hasShine());
            if (!object) continue;
            addChild(object, 10);
            if (auto glow = object->m_burstSprite) {
                if (currency->isBlending()) glow->setBlendFunc(ccBlendFunc{GL_SRC_ALPHA, GL_ONE});
                addChild(glow, -10);
                glow->setPosition(start);
                object->addFollower(glow);
                object->m_propagateScaleChanges = false;
            }
            launchObject(object, start, row.position, scale, spread, delayBase, true, count == 1);
            m_objects->addObject(object);
            created->addObject(object);
            m_fields->customObjects.emplace_back(object, rowIndex);
            if (fireballs < kMaxFireballs) {
                auto trail = currency->getParticle()
                                 ? copyParticle(currency->getParticle())
                                 : createFireball(0.7f, rgba(color.r, color.g, color.b), shadeColor(color, 0.4f));
                if (trail) {
                    fireballs++;
                    addChild(trail, -1);
                    object->m_particleSystem = trail;
                    trail->setPosition(object->getPosition());
                }
            }
        }
        mergeExtraCounts(created, count - made);

        if (m_particlesAdded && !m_objectsAdded) return;
        m_particlesAdded = true;
        addExplodeWave(this, position, rgba(color.r, color.g, color.b), shadeColor(color, 0.4f), color);
    }

    void pulseSprite(CCSprite* sprite) {
        if (Mod::get()->getSettingValue<bool>("disable-custom-currency")) {
            return CurrencyRewardLayer::pulseSprite(sprite);
        }
        if (!sprite || sprite->getActionByTag(99)) return;
        auto grow = CCEaseOut::create(CCScaleTo::create(0.08f, sprite->getScale() * 1.5f), 1.8f);
        auto shrink = CCEaseIn::create(CCScaleTo::create(0.08f, sprite->getScale()), 1.8f);
        auto pulse = CCSequence::create(grow, shrink, nullptr);
        pulse->setTag(99);
        sprite->runAction(pulse);
    }

    // adds an arrived object's count to its counter
    void countArrival(CCLabelBMFont* label, int& total, CCSprite* icon, int count) {
        if (!label) return;
        total += count;
        pulseSprite(icon);
        label->setString(counterText(total).c_str());
    }

    // returns false if the object is not one of the queued currencies' objects
    bool countCustomArrival(CurrencySprite* object) {
        auto& objects = m_fields->customObjects;
        auto it = std::find_if(objects.begin(), objects.end(), [object](auto const& entry) { return entry.first == object; });
        if (it == objects.end()) return false;
        auto& row = m_fields->customRows[it->second];
        objects.erase(it);
        countArrival(row.label, row.shown, row.icon, object->m_count);
        return true;
    }

    // objects bounce inside the screen until their delay runs out, then home in on their counter
    void update(float dt) {
        if (Mod::get()->getSettingValue<bool>("disable-custom-currency")) {
            return CurrencyRewardLayer::update(dt);
        }
        m_elapsed += dt;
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
                    if ((0.f < dx && dx < mx) || (dx < 0.f && mx < dx)) mx = dx;
                    if ((0.f < dy && dy < my) || (dy < 0.f && my < dy)) my = dy;
                    object->setPosition(CCPoint(mx + position.x, my + position.y));
                    object->m_unkFloat3 = acceleration / m_time + object->m_unkFloat3;
                } else {
                    if (object->m_particleSystem) {
                        object->m_particleSystem->stopSystem();
                        object->m_particleSystem->removeFromParent();
                        object->m_particleSystem = nullptr;
                    }
                    if (!countCustomArrival(object)) {
                        int kind = static_cast<int>(object->m_spriteType);
                        if (kind == 1)
                            countArrival(m_orbsLabel, m_orbs, m_orbsSprite, object->m_count);
                        else if (kind == 2)
                            countArrival(m_starsLabel, m_stars, m_starsSprite, object->m_count);
                        else if (kind == 15)
                            countArrival(m_moonsLabel, m_moons, m_moonsSprite, object->m_count);
                        else if (kind == 3)
                            countArrival(m_diamondsLabel, m_diamonds, m_diamondsSprite, object->m_count);
                        else if (!m_shardsLabel || m_shardsLabel->getTag() != kind)
                            countArrival(m_keysLabel, m_keys, m_keysSprite, object->m_count);
                        else
                            countArrival(m_shardsLabel, m_shards, m_shardsSprite, object->m_count);
                    }
                    object->runAction(CCSequence::create(CCScaleTo::create(0.1f, 0.1f),
                        CCCallFunc::create(object, callfunc_selector(CCNode::removeMeAndCleanup)),
                        nullptr));
                    if (object->m_burstSprite) {
                        object->m_burstSprite->runAction(CCSequence::create(CCScaleTo::create(0.1f, 0.1f),
                            CCCallFunc::create(object->m_burstSprite, callfunc_selector(CCNode::removeMeAndCleanup)),
                            nullptr));
                    }
                    m_objects->removeObjectAtIndex(index, true);
                    removed = true;
                }
            } else {
                float speedY = object->m_unkFloat2;
                object->m_unkFloat2 = speedY - gravity;
                CCPoint next = position + CCPoint(frames * object->m_unkFloat1, (speedY - gravity) * frames);
                bool heavy = static_cast<int>(object->m_spriteType) == 2 || static_cast<int>(object->m_spriteType) == 15;
                if (next.y > ceiling) {
                    next.y = ceiling;
                    object->m_unkFloat2 = heavy ? object->m_unkFloat2 * -0.9f
                                                : (-0.6f - randomUnit() * 0.3f) * object->m_unkFloat2;
                } else if (next.y < 6.f) {
                    next.y = 6.f;
                    float bounced = heavy ? object->m_unkFloat2 * -0.9f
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
            if (!removed && object->m_particleSystem) object->m_particleSystem->setPosition(object->getPosition());
            if (!removed) index++;
        }
        if (m_objects->count() != 0) return;
        // a queued currency always ends on its full total, even if an object went missing
        for (auto& row : m_fields->customRows) {
            row.shown = row.currency->getValue() + row.currency->getCount();
            if (row.label) row.label->setString(counterText(row.shown).c_str());
        }
        m_fields->customObjects.clear();
        unscheduleUpdate();
        auto grow = CCEaseInOut::create(CCScaleTo::create(0.2f, 1.2f), 2.f);
        auto shrink = CCEaseInOut::create(CCScaleTo::create(0.2f, 1.f), 2.f);
        auto leave = CCEaseInOut::create(
            CCMoveBy::create((static_cast<float>(m_rewardCount - 1) * 0.1f + 0.5f) * m_time,
                CCPoint(0.f, static_cast<float>(m_rewardCount * 30 + 20))),
            2.f);
        m_mainNode->runAction(CCSequence::create(grow, shrink, leave, CCCallFunc::create(this, callfunc_selector(CCNode::removeMeAndCleanup)), nullptr));
        if (m_delegate) m_delegate->currencyWillExit(this);
    }
};
