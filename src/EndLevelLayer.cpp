#include <Geode/Geode.hpp>
#include <Geode/modify/EndLevelLayer.hpp>
#include <Geode/ui/Label.hpp>
#include <Geode/ui/Layout.hpp>
#include <Geode/utils/cocos.hpp>

#include <algorithm>
#include <functional>

#include "CurrencyQueue.hpp"

using namespace geode::prelude;

namespace arcticwoof::currency::endlevel {
    // reward column
    constexpr float kRowWidth = 90.f;
    constexpr float kRowHeight = 34.f;
    constexpr float kIconX = 15.f;
    constexpr float kLabelX = -20.f;
    constexpr float kLabelFit = 40.f;
    constexpr float kIconFitSize = 30.f;

    constexpr float kColumnX = 120.f;

    char const* const kColumnID = "currency-reward-column";

    float gColumnGap = 0.f;
    int gCustomPending = 0;
    int gVanillaRows = 0;
    bool gCustomRowsShown = false;

    std::vector<arcticwoof::currency::PendingCurrency> gPendingSnapshot;

    CCNode* gStarsItem = nullptr;
    CCNode* gOrbsItem = nullptr;
    CCNode* gDiamondsItem = nullptr;

    float rowStep() {
        return kRowHeight + gColumnGap;
    }

    CCSize rowSize() {
        return CCSize{kRowWidth, kRowHeight};
    }

    Label* addRewardLabel(CCNode* node, CCNode* icon, int amount, float limitWidth = 0.f) {
        if (!node || !icon) return nullptr;
        auto label = Label::create("+" + GameToolbox::pointsToString(amount > 0 ? amount : 0), "bigFont.fnt");
        if (!label) return nullptr;
        label->setAnchorPoint(CCPoint{1.f, 0.5f});
        node->addChild(label);
        label->setPosition(icon->getPosition() + CCPoint{kLabelX, 0.f});
        if (limitWidth > 0.f) {
            label->setLimitLabelWidth(limitWidth, 0.7f, 0.f);
        } else {
            label->setScale(0.7f);
        }
        return label;
    }

    void runRewardIntro(CCNode* runner, CCNode* node, CCSprite* icon, Label* label, float delay, SEL_CallFunc finished, std::function<void()> onFinished = nullptr) {
        if (!node) return;
        node->runAction(CCSequence::create(
            CCDelayTime::create(delay),
            CCEaseBounceOut::create(CCScaleTo::create(0.3f, 1.f)),
            nullptr));
        if (onFinished) {
            node->runAction(CCSequence::create(
                CCDelayTime::create(delay + 0.2f),
                geode::cocos::CallFuncExt::create(onFinished),
                nullptr));
        } else if (runner && finished) {
            node->runAction(CCSequence::create(
                CCDelayTime::create(delay + 0.2f),
                CCCallFunc::create(runner, finished),
                nullptr));
        }
        if (icon) {
            icon->setOpacity(0);
            icon->runAction(CCSequence::create(
                CCDelayTime::create(delay), CCFadeIn::create(0.3f), nullptr));
        }
        if (label) {
            label->setOpacity(0);
            label->runAction(CCSequence::create(
                CCDelayTime::create(delay), CCFadeIn::create(0.3f), nullptr));
        }
    }

    void addRewardBurst(CCNode* parent, CCPoint position, ccColor3B color) {
        if (!parent) return;
        if (auto particles = CCParticleSystemQuad::create("starEffect.plist", false)) {
            particles->setAutoRemoveOnFinish(true);
            parent->addChild(particles, 9);
            particles->setPosition(position);
        }
        if (auto wave = CCCircleWave::create(10.f, 90.f, 0.4f, false, true)) {
            wave->m_color = color;
            wave->setPosition(position);
            parent->addChild(wave, 9);
        }
    }

    void fitScale(CCSprite* sprite, float target) {
        if (!sprite) return;
        CCSize size = sprite->getContentSize();
        float longest = std::max(size.width, size.height);
        if (longest <= 0.f) return;
        sprite->setScale(target / longest);
    }

    CCSprite* makeRowIcon(CCSprite* source) {
        if (!source) return nullptr;
        CCSprite* copy = nullptr;
        if (auto frame = source->displayFrame()) {
            copy = CCSprite::createWithSpriteFrame(frame);
        } else if (auto texture = source->getTexture()) {
            copy = CCSprite::createWithTexture(texture);
            if (copy)
                copy->setTextureRect(source->getTextureRect());
        }
        if (!copy) return nullptr;
        copy->setFlipX(source->isFlipX());
        copy->setFlipY(source->isFlipY());
        copy->setColor(source->getColor());
        copy->setOpacity(source->getOpacity());
        copy->setBlendFunc(source->getBlendFunc());
        fitScale(copy, kIconFitSize);
        return copy;
    }

    CCMenu* findRewardColumn(CCNode* root) {
        if (!root) return nullptr;
        return geode::cocos::findFirstChildRecursive<CCMenu>(root, [](CCMenu* menu) {
            return menu->getID() == kColumnID;
        });
    }

    CCPoint rewardRowPosition(CCMenu* menu, CCNode* item) {
        if (!menu || !item) return CCPointZero;
        CCPoint world = menu->convertToWorldSpace(item->getPosition());
        auto parent = menu->getParent();
        if (!parent) return world;
        return parent->convertToNodeSpace(world);
    }

    CCPoint columnAnchor(EndLevelLayer* layer) {
        if (!layer) return CCPointZero;
        auto menu = findRewardColumn(layer->m_mainLayer);
        if (!menu) return CCPointZero;
        auto parent = menu->getParent();
        CCPoint world = parent ? parent->convertToWorldSpace(menu->getPosition())
                               : menu->convertToWorldSpace(CCPointZero);
        return layer->convertToNodeSpace(world);
    }

    CCNode* pushRewardRow(CCMenu* menu, CCNode* anim) {
        if (!menu || !anim) return nullptr;
        auto item = CCNode::create();
        if (!item) return nullptr;

        item->setContentSize(rowSize());
        item->setAnchorPoint(CCPoint{0.5f, 0.5f});
        item->addChild(anim);
        anim->setPosition(CCPoint{kRowWidth * 0.5f, kRowHeight * 0.5f});

        menu->addChild(item);

        float rows = static_cast<float>(menu->getChildrenCount());
        menu->setContentSize(CCSize{kRowWidth, rows * kRowHeight + std::max(rows - 1.f, 0.f) * gColumnGap});
        menu->updateLayout();
        return item;
    }

    bool hasPendingCurrency() {
        return CurrencyQueue::get()->hasPending();
    }

    void retainPendingCurrency(arcticwoof::currency::PendingCurrency const& currency) {
        if (currency.icon) currency.icon->retain();
        if (currency.currency && currency.currency != currency.icon) currency.currency->retain();
    }

    void releasePendingCurrency(arcticwoof::currency::PendingCurrency const& currency) {
        if (currency.icon) currency.icon->release();
        if (currency.currency && currency.currency != currency.icon) currency.currency->release();
    }

    void clearPendingSnapshot() {
        for (auto const& currency : gPendingSnapshot) {
            releasePendingCurrency(currency);
        }
        gPendingSnapshot.clear();
    }

    // called before the vanilla showLayer drains the queue, holds its own sprite references
    void capturePendingSnapshot() {
        clearPendingSnapshot();
        for (auto const& currency : CurrencyQueue::get()->pending()) {
            if (!currency.icon) continue;
            retainPendingCurrency(currency);
            gPendingSnapshot.push_back(currency);
        }
    }

    bool hasSnapshotCurrency() {
        return !gPendingSnapshot.empty();
    }

    bool sameCurrency(arcticwoof::currency::PendingCurrency const& left,
        arcticwoof::currency::PendingCurrency const& right) {
        return left.icon == right.icon && left.currency == right.currency &&
               left.value == right.value && left.count == right.count;
    }

    // picks up currencies appended by hooks that ran after our snapshot was taken
    void mergeQueuedIntoSnapshot() {
        auto const& pending = CurrencyQueue::get()->pending();
        for (size_t i = 0; i < pending.size(); i++) {
            auto const& queued = pending[i];
            if (!queued.icon) continue;
            size_t queuedBefore = 0;
            for (size_t j = 0; j < i; j++) {
                if (sameCurrency(pending[j], queued)) queuedBefore++;
            }
            size_t captured = 0;
            for (auto const& snapshot : gPendingSnapshot) {
                if (sameCurrency(snapshot, queued)) captured++;
            }
            if (captured > queuedBefore) continue;
            retainPendingCurrency(queued);
            gPendingSnapshot.push_back(queued);
        }
    }

    void showPendingRows(EndLevelLayer* layer) {
        if (!layer || gCustomRowsShown) return;

        bool owned = hasSnapshotCurrency();
        std::vector<arcticwoof::currency::PendingCurrency> queue;
        if (owned) {
            queue.swap(gPendingSnapshot);
        } else {
            queue = CurrencyQueue::get()->pending();
        }

        auto releaseOwned = [owned, &queue]() {
            if (!owned) return;
            for (auto const& currency : queue) {
                releasePendingCurrency(currency);
            }
        };

        if (queue.empty()) return;
        auto menu = findRewardColumn(layer->m_mainLayer);
        if (!menu) {
            releaseOwned();
            return;
        }

        gCustomPending = 0;
        for (auto const& currency : queue) {
            auto icon = makeRowIcon(currency.icon);
            if (!icon) continue;
            auto anim = CCNode::create();
            if (!anim) continue;
            anim->addChild(icon);
            icon->setPosition(CCPoint{kIconX, 0.f});
            auto label = addRewardLabel(anim, icon, currency.count, kLabelFit);
            auto item = pushRewardRow(menu, anim);
            if (!item) continue;

            gCustomPending++;
            anim->setScale(3.f);
            runRewardIntro(nullptr, anim, icon, label, 0.f, nullptr);
            anim->runAction(CCSequence::create(
                CCDelayTime::create(0.2f),
                geode::cocos::CallFuncExt::create([layer, menu, item]() {
                    if (layer && menu && item) {
                        CCPoint settled = rewardRowPosition(menu, item);
                        addRewardBurst(layer->m_mainLayer, settled + CCPoint{0.f, 8.f}, ccColor3B{255, 255, 255});
                    }
                    if (gCustomPending > 0) gCustomPending--;
                    if (gCustomPending == 0 && layer) layer->playEndEffect();
                }),
                nullptr));
        }
        releaseOwned();
        if (gCustomPending == 0) return;
        gCustomRowsShown = true;
    }
}

using namespace arcticwoof::currency::endlevel;

class $modify(EndLevelLayer) {
    void customSetup() {
        gCustomPending = 0;
        gVanillaRows = 0;
        gCustomRowsShown = false;
        gStarsItem = nullptr;
        gOrbsItem = nullptr;
        gDiamondsItem = nullptr;
        clearPendingSnapshot();
        EndLevelLayer::customSetup();
        this->buildRewardColumn();
    }

    void showLayer(bool instant) {
        gVanillaRows = 0;
        gStarsItem = nullptr;
        gOrbsItem = nullptr;
        gDiamondsItem = nullptr;
        capturePendingSnapshot(); // grab the queue before the currency reward layer created below drains it
        EndLevelLayer::showLayer(instant);
        mergeQueuedIntoSnapshot();
        if (auto menu = findRewardColumn(m_mainLayer)) menu->updateLayout();
        bool pending = hasSnapshotCurrency() || hasPendingCurrency();
        if (gVanillaRows == 0 && pending) this->playEndEffect();
    }

    void refreshRowPosition(CCNode* item, CCPoint& out) {
        if (!item) return;
        auto menu = findRewardColumn(m_mainLayer);
        if (!menu) return;
        out = rewardRowPosition(menu, item);
    }

    void playEndEffect() {
        if (gCustomPending > 0) return;
        if (hasSnapshotCurrency() || hasPendingCurrency()) {
            showPendingRows(this);
            if (gCustomPending > 0) return;
        }

        if (findRewardColumn(m_mainLayer)) {
            CCPoint column = columnAnchor(this);
            m_starsPosition = column;
            m_orbsPosition = column;
        }
        EndLevelLayer::playEndEffect();
    }

    void playCurrencyEffect(float duration) {
        if (!m_playLayer) return;
        m_orbs = m_playLayer->m_orbs;
        if (m_orbs <= 0) return;
        auto menu = findRewardColumn(m_mainLayer);
        auto icon = menu ? CCSprite::createWithSpriteFrameName("currencyOrbIcon_001.png") : nullptr;
        auto anim = menu ? CCNode::create() : nullptr;
        if (!icon || !anim) {
            EndLevelLayer::playCurrencyEffect(duration);
            return;
        }
        icon->setScale(1.25f);
        anim->addChild(icon);
        icon->setPosition(CCPoint{kIconX, 0.f});
        auto label = addRewardLabel(anim, icon, m_orbs, kLabelFit);
        auto item = pushRewardRow(menu, anim);
        if (!item) {
            EndLevelLayer::playCurrencyEffect(duration);
            return;
        }
        gVanillaRows++;
        m_orbsPosition = rewardRowPosition(menu, item);
        gOrbsItem = item;
        anim->setScale(3.f);
        runRewardIntro(this, anim, icon, label, duration, nullptr, [this]() {
            this->refreshRowPosition(gOrbsItem, m_orbsPosition);
            EndLevelLayer::currencyEnterFinished();
        });
    }

    void playDiamondEffect(float duration) {
        if (!m_playLayer) return;
        m_diamonds = m_playLayer->m_diamonds;
        if (m_diamonds <= 0) return;
        auto menu = findRewardColumn(m_mainLayer);
        auto icon = menu ? CCSprite::createWithSpriteFrameName("GJ_bigDiamond_001.png") : nullptr;
        auto anim = menu ? CCNode::create() : nullptr;
        if (!icon || !anim) {
            EndLevelLayer::playDiamondEffect(duration);
            return;
        }
        icon->setScale(0.7f);
        anim->addChild(icon);
        icon->setPosition(CCPoint{kIconX, 0.f});
        auto label = addRewardLabel(anim, icon, m_diamonds, kLabelFit);
        auto item = pushRewardRow(menu, anim);
        if (!item) {
            EndLevelLayer::playDiamondEffect(duration);
            return;
        }
        gVanillaRows++;
        m_diamondsPosition = rewardRowPosition(menu, item);
        gDiamondsItem = item;
        anim->setScale(3.f);
        runRewardIntro(this, anim, icon, label, duration, nullptr, [this]() {
            this->refreshRowPosition(gDiamondsItem, m_diamondsPosition);
            EndLevelLayer::diamondEnterFinished();
        });
    }

    void playStarEffect(float duration) {
        if (!m_playLayer || !m_playLayer->m_endLayerStars) return;
        auto level = m_playLayer->m_level;
        if (!level) return;
        bool moon = level->m_levelLength == 5;
        int count = level->m_stars.value();
        if (moon) {
            m_moons = count;
        } else {
            m_stars = count;
        }
        auto menu = findRewardColumn(m_mainLayer);
        auto icon = menu
                        ? CCSprite::createWithSpriteFrameName(moon ? "GJ_bigMoon_001.png" : "GJ_bigStar_001.png")
                        : nullptr;
        auto anim = menu ? CCNode::create() : nullptr;
        if (!icon || !anim) {
            EndLevelLayer::playStarEffect(duration);
            return;
        }
        icon->setScale(0.8f);
        anim->addChild(icon);
        icon->setPosition(CCPoint{kIconX, 0.f});
        auto label = addRewardLabel(anim, icon, count);
        auto item = pushRewardRow(menu, anim);
        if (!item) {
            EndLevelLayer::playStarEffect(duration);
            return;
        }
        gVanillaRows++;
        m_starsPosition = rewardRowPosition(menu, item);
        gStarsItem = item;
        anim->setScale(3.f);
        runRewardIntro(this, anim, icon, label, duration, nullptr, [this]() {
            this->refreshRowPosition(gStarsItem, m_starsPosition);
            EndLevelLayer::starEnterFinished();
        });
    }

    int rewardKinds() {
        int kinds = 0;
        bool hasStars = m_stars > 0 || m_moons > 0;
        if (!hasStars && m_playLayer && m_playLayer->m_endLayerStars && m_playLayer->m_level) {
            hasStars = m_playLayer->m_level->m_stars.value() > 0;
        }
        bool hasOrbs = m_orbs > 0 || (m_playLayer && m_playLayer->m_orbs > 0);
        bool hasDiamonds = m_diamonds > 0 || (m_playLayer && m_playLayer->m_diamonds > 0);
        kinds += hasStars ? 1 : 0;
        kinds += hasOrbs ? 1 : 0;
        kinds += hasDiamonds ? 1 : 0;
        return kinds;
    }

    void buildRewardColumn() {
        gColumnGap = 0.f;
        if (!m_mainLayer) return;
        int kinds = this->rewardKinds();

        gColumnGap = kinds >= 3 ? 0.f : -4.f;

        CCSize winSize = CCDirector::sharedDirector()->getWinSize();
        CCSize layerSize = m_mainLayer->getContentSize();
        if (layerSize.width <= 0.f || layerSize.height <= 0.f) layerSize = winSize;

        float columnX = winSize.width * 0.5f + kColumnX;
        float columnY = layerSize.height * 0.5f;

        auto menu = CCMenu::create();
        if (!menu) return;
        menu->setID(kColumnID);
        menu->setEnabled(false);
        menu->setAnchorPoint(CCPoint{0.5f, 0.5f});
        menu->ignoreAnchorPointForPosition(false);
        menu->setContentSize(CCSize{kRowWidth, rowStep()});
        menu->setLayout(
            ColumnLayout::create()
                ->setAxisAlignment(AxisAlignment::Center)
                ->setCrossAxisAlignment(AxisAlignment::Center)
                ->setAxisReverse(true)
                ->setGap(gColumnGap)
                ->setAutoScale(false),
            false);

        m_mainLayer->addChild(menu, 10);
        menu->setPosition(CCPoint{columnX, columnY});
        m_starsPosition = columnAnchor(this);
        m_orbsPosition = m_starsPosition;
        menu->updateLayout();
    }
};
