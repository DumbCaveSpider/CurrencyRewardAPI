#include <Geode/Geode.hpp>
#include <Geode/utils/random.hpp>
#include <Geode/binding/CurrencySprite.hpp>
#include "CurrencySpriteKit.hpp"

using namespace geode::prelude;

static constexpr char const* kShineFrame = "shineBurst_001.png";

static float randomUnit() {
    return geode::utils::random::generate<float>();
}

// one shineBurst sparkle that spins forever at `turn` degrees per second
static CCSprite* addShine(CCNode* parent, ccColor3B color, float scale, float turn) {
    auto shine = CCSprite::createWithSpriteFrameName(kShineFrame);
    if (!shine) return nullptr;
    parent->addChild(shine, -1);
    shine->setPosition(parent->convertToNodeSpace(CCPointZero));
    shine->setScale(scale);
    shine->setColor(color);
    shine->setOpacity(100);
    shine->setBlendFunc(ccBlendFunc{GL_SRC_ALPHA, GL_ONE});
    shine->runAction(CCRepeatForever::create(CCRotateBy::create(1.f, turn)));
    return shine;
}

static ccColor3B lighten(ccColor3B color, float amount) {
    auto mix = [amount](GLubyte value) {
        return static_cast<GLubyte>(value + (255.f - static_cast<float>(value)) * amount);
    };
    return ccColor3B{mix(color.r), mix(color.g), mix(color.b)};
}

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
        auto object = CurrencySprite::create(CurrencySpriteType::Orb, false);
        if (!object) return nullptr;

        if (auto outdated = object->m_burstSprite) {
            outdated->release();
            object->m_burstSprite = nullptr;
        }
        object->setTextureRect(CCRectZero, false, CCSizeZero);

        object->addChild(icon);
        icon->setPosition(CCPointZero);

        auto burst = CCSprite::createWithSpriteFrameName(kShineFrame);
        if (!burst) return object;
        float direction = randomUnit() > 0.5f ? 1.f : -1.f;
        burst->runAction(CCRepeatForever::create(CCRotateBy::create(1.f, 90.f * direction)));
        burst->setScale(2.f);
        burst->setColor(ccColor3B{255, 255, 255});
        auto inner = CCSprite::createWithSpriteFrameName(kShineFrame);
        if (inner) {
            burst->addChild(inner);
            inner->setPosition(burst->convertToNodeSpace(CCPointZero));
            inner->setScale(0.8f);
            inner->setColor(ccColor3B{255, 255, 255});
            inner->runAction(CCRepeatForever::create(CCRotateBy::create(1.f, -180.f * direction)));
        }
        burst->retain();
        object->m_burstSprite = burst;
        return object;
    }

    void addGlowShine(CCSprite* glow, ccColor3B primary, ccColor3B accent) {
        if (!glow) return;
        float direction = randomUnit() > 0.5f ? 1.f : -1.f;
        auto outer = addShine(glow, primary, randomUnit() + 1.8f, (randomUnit() * 0.5f + 0.5f) * 180.f * direction);
        if (!outer) return;
        outer->setOpacity(static_cast<GLubyte>((randomUnit() * 0.4f + 0.6f) * 255.f));
        addShine(outer, accent, 0.8f, (randomUnit() * 0.5f + 0.5f) * 180.f * -direction);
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