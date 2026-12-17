#include <Geode/Geode.hpp>
#include <Geode/utils/random.hpp>
#include <Geode/binding/CurrencySprite.hpp>
#include <Geode/modify/CurrencySprite.hpp>
#include "CurrencySpriteKit.hpp"

using namespace geode::prelude;

static constexpr char const* kShineFrame = "shineBurst_001.png";

// replaces vanilla's rand() / 32767.f, which breaks on Android
static float randomUnit() {
    return geode::utils::random::generate<float>();
}

static ccColor3B lighten(ccColor3B color, float amount) {
    auto mix = [amount](GLubyte value) {
        return static_cast<GLubyte>(value + (255.f - static_cast<float>(value)) * amount);
    };
    return ccColor3B{mix(color.r), mix(color.g), mix(color.b)};
}

// the two shine bursts vanilla puts on a glow, spinning in opposite directions
// zOrder below 0 draws them behind the glow (vanilla uses 0, on top)
static void addShineBursts(CCSprite* glow, ccColor3B shineColor1, ccColor3B shineColor2, int zOrder = 0) {
    auto shine1 = CCSprite::createWithSpriteFrameName(kShineFrame);
    if (!shine1) return;
    glow->addChild(shine1, zOrder);
    shine1->setPosition(glow->convertToNodeSpace(CCPointZero));
    float direction = randomUnit() > 0.5f ? 1.f : -1.f;
    shine1->runAction(CCRepeatForever::create(CCRotateBy::create(1.f, (randomUnit() * 0.5f + 0.5f) * 180.f * direction)));
    shine1->setScale(randomUnit() + 1.8f);
    shine1->setOpacity(static_cast<GLubyte>(static_cast<int>((randomUnit() * 0.4f + 0.6f) * 255.f)));
    shine1->setColor(shineColor1);

    auto shine2 = CCSprite::createWithSpriteFrameName(kShineFrame);
    if (!shine2) return;
    shine1->addChild(shine2);
    shine2->setPosition(shine1->convertToNodeSpace(CCPointZero));
    shine2->setScale(0.8f);
    shine2->setColor(shineColor2);
    shine2->runAction(CCRepeatForever::create(CCRotateBy::create(1.f, (randomUnit() * 0.5f + 0.5f) * 180.f * -direction)));
}

// the fading copy of the glow vanilla puts on top of a new currency sprite
static void addInitFlash(CCSprite* sprite, CCSprite* flash) {
    if (!sprite || !flash) return;
    sprite->addChild(flash, 10);
    flash->setPosition(sprite->convertToNodeSpace(CCPointZero));
    flash->runAction(CCEaseIn::create(CCFadeOut::create(0.5f), 1.3f));
}

class $modify(CurrencySprite) {
    static void onModify(auto& self) {
        (void)self.setHookPriorityPre("CurrencySprite::init", Priority::Replace);
    }

    // the sprite for a currency type; unless `burst`, a glow with two spinning shine bursts follows it
    bool init(CurrencySpriteType type, bool burst) {
        if (Mod::get()->getSettingValue<bool>("disable-custom-currency")) {
            return CurrencySprite::init(type, burst);
        }
        int kind = static_cast<int>(type);
        ccColor3B glowColor{255, 255, 255};
        ccColor3B shineColor1{255, 255, 255};
        ccColor3B shineColor2{255, 255, 255};
        char const* frame = "currencyOrb_001.png";
        char const* glowFrame = nullptr;
        float glowScaleFactor = 1.f;
        auto randomByte = [](float range, float base) {
            return static_cast<GLubyte>(static_cast<int>(randomUnit() * range + base));
        };
        switch (kind) {
            case 2:
                frame = "GJ_bigStar_noShadow_001.png";
                glowFrame = "GJ_bigStar_glow_001.png";
                glowScaleFactor = 1.5f;
                glowColor = ccColor3B{255, 150, 0};
                shineColor1 = ccColor3B{255, 150, 0};
                shineColor2 = ccColor3B{255, 200, 0};
                break;
            case 3:
                frame = "GJ_bigDiamond_noShadow_001.png";
                glowFrame = "GJ_bigDiamond_glow_001.png";
                glowScaleFactor = 1.5f;
                glowColor = ccColor3B{randomByte(125.f, 130.f), 255, 255};
                shineColor1 = ccColor3B{randomByte(125.f, 130.f), 255, 255};
                shineColor2 = ccColor3B{randomByte(175.f, 80.f), 255, 255};
                break;
            case 4:
                frame = "fireShardBig_001.png";
                glowFrame = "shard_glow_001.png";
                glowColor = ccColor3B{255, 150, 0};
                shineColor1 = ccColor3B{255, 255, 0};
                shineColor2 = ccColor3B{255, 100, 0};
                break;
            case 5:
                frame = "iceShardBig_001.png";
                glowFrame = "shard_glow_001.png";
                glowColor = ccColor3B{200, 255, 255};
                shineColor1 = ccColor3B{0, 255, 255};
                shineColor2 = ccColor3B{0, 150, 255};
                break;
            case 6:
                frame = "poisonShardBig_001.png";
                glowFrame = "shard_glow_001.png";
                glowColor = ccColor3B{150, 255, 0};
                shineColor1 = ccColor3B{150, 255, 0};
                shineColor2 = ccColor3B{100, 255, 0};
                break;
            case 7:
                frame = "shadowShardBig_001.png";
                glowFrame = "shard_glow_001.png";
                glowColor = ccColor3B{255, 0, 255};
                shineColor1 = ccColor3B{100, 0, 255};
                shineColor2 = ccColor3B{255, 0, 255};
                break;
            case 8:
                frame = "lavaShardBig_001.png";
                glowFrame = "shard_glow_001.png";
                glowColor = ccColor3B{255, 150, 0};
                shineColor1 = ccColor3B{255, 50, 0};
                shineColor2 = ccColor3B{255, 100, 0};
                break;
            case 9:
                frame = "GJ_bigKey_001.png";
                glowFrame = "GJ_bigKey_glow_001.png";
                break;
            case 10:
                frame = "shard0201ShardBig_001.png";
                glowFrame = "shard2_glow_001.png";
                glowColor = ccColor3B{255, 150, 0};
                shineColor1 = ccColor3B{255, 200, 0};
                shineColor2 = ccColor3B{255, 150, 0};
                break;
            case 11:
                frame = "shard0202ShardBig_001.png";
                glowFrame = "shard2_glow_001.png";
                glowColor = ccColor3B{255, 0, 0};
                shineColor1 = ccColor3B{255, 50, 0};
                shineColor2 = ccColor3B{255, 0, 0};
                break;
            case 12:
                frame = "shard0203ShardBig_001.png";
                glowFrame = "shard2_glow_001.png";
                break;
            case 13:
                frame = "shard0204ShardBig_001.png";
                glowFrame = "shard2_glow_001.png";
                glowColor = ccColor3B{255, 255, 0};
                shineColor1 = ccColor3B{255, 255, 50};
                shineColor2 = ccColor3B{255, 255, 0};
                break;
            case 14:
                frame = "shard0205ShardBig_001.png";
                glowFrame = "shard2_glow_001.png";
                glowColor = ccColor3B{255, 150, 50};
                shineColor1 = ccColor3B{255, 0, 175};
                shineColor2 = ccColor3B{175, 0, 255};
                break;
            case 15:
                frame = "GJ_bigMoon_noShadow_001.png";
                glowFrame = "GJ_bigMoon_glow_001.png";
                glowColor = ccColor3B{0, 150, 255};
                shineColor1 = ccColor3B{0, 150, 255};
                shineColor2 = ccColor3B{0, 200, 255};
                break;
            case 16:
                frame = "GJ_bigGoldKey_001.png";
                glowFrame = "GJ_bigGoldKey_glow_001.png";
                glowColor = ccColor3B{255, 150, 50};
                shineColor1 = ccColor3B{255, 150, 50};
                shineColor2 = ccColor3B{255, 200, 50};
                break;
            default:
                break;
        }
        if (!CCSprite::initWithSpriteFrameName(frame)) return false;
        if (glowFrame && !burst) {
            m_burstSprite = CCSprite::createWithSpriteFrameName(glowFrame);
            if (m_burstSprite) {
                m_burstSprite->setScale(kind == 3 ? 0.63f : 0.6f);
                m_burstSprite->setScale(m_burstSprite->getScale() * glowScaleFactor);
                m_burstSprite->retain();
                m_burstSprite->setColor(glowColor);
                addShineBursts(m_burstSprite, shineColor1, shineColor2);
            }
            addInitFlash(this, CCSprite::createWithSpriteFrameName(glowFrame));
        }
        m_spriteType = type;
        return true;
    }
};

namespace arcticwoof::currency {
    CurrencySpriteType rewardToSpriteType(int rewardType) {
        return CurrencySprite::rewardToSpriteType(rewardType);
    }

    std::string spriteTypeToStat(CurrencySpriteType type) {
        return CurrencySprite::spriteTypeToStat(type);
    }

    CurrencySprite* createSprite(CurrencySpriteType type, bool burst) {
        return CurrencySprite::create(type, burst);
    }

    // a custom currency built like a vanilla one: the object itself stays invisible and its glow (m_burstSprite)
    // is a copy of the icon, so it can be added outside the batch nodes
    CurrencySprite* createSprite(CCSprite* icon, ccColor3B tint, bool shine) {
        if (!icon || !icon->getTexture()) return nullptr;
        auto object = CurrencySprite::create(CurrencySpriteType::Orb, false);
        if (!object) return nullptr;
        object->setVisible(false);

        auto glow = CCSprite::createWithTexture(icon->getTexture());
        if (!glow) return object;
        glow->setTextureRect(icon->getTextureRect(), icon->isTextureRectRotated(), icon->getContentSize());
        glow->setFlipX(icon->isFlipX());
        glow->setFlipY(icon->isFlipY());
        glow->setColor(icon->getColor());
        glow->setOpacity(icon->getOpacity());
        glow->setBlendFunc(icon->getBlendFunc());
        glow->setScale(icon->getScale());
        if (shine) addGlowShine(glow, tint, lighten(tint, 0.45f));

        if (auto outdated = object->m_burstSprite)
            outdated->release();
        object->m_burstSprite = glow;
        glow->retain();
        return object;
    }

    CurrencySprite* createSpriteFromIcon(CCSprite* icon) {
        if (!icon) return nullptr;
        return CurrencySprite::createWithSprite(icon);
    }

    void addGlowShine(CCSprite* glow, ccColor3B primary, ccColor3B accent) {
        if (!glow) return;
        // the glow is the custom currency sprite itself, so its shine goes behind it
        addShineBursts(glow, primary, accent, -1);
    }

    void addSpawnFlash(CCNode* parent, CCSprite* source, CCPoint position) {
        if (!parent || !source || !source->getTexture()) return;
        auto flash = CCSprite::createWithTexture(source->getTexture(), source->getTextureRect());
        if (!flash) return;
        flash->setFlipX(source->isFlipX());
        flash->setFlipY(source->isFlipY());
        flash->setColor(source->getColor());
        flash->setOpacity(source->getOpacity());
        flash->setScale(source->getScale());
        parent->addChild(flash, 10);
        flash->setPosition(position);
        flash->runAction(CCSequence::create(
            CCEaseIn::create(CCFadeOut::create(0.5f), 1.3f),
            CCRemoveSelf::create(),
            nullptr));
    }
}
