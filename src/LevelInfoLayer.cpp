#include <Geode/Geode.hpp>
#include <Geode/modify/LevelInfoLayer.hpp>

#include <algorithm>
#include <vector>

#include "LevelInfoStats.hpp"

using namespace geode::prelude;

struct StatRow {
    CCNode* icon;
    CCLabelBMFont* label;
    float iconXOffset = 0.f;
    float yOffset = 0.f;
    std::string id;  // set for currency rows added through the API
    int total = 0;
    float iconScale = 1.f;  // fit-to-size scale, multiplied with the row scale
};

// custom icons bigger than this get scaled down to fit
static constexpr float kMaxIconSize = 95.f;
// space kept between a custom icon and its label
static constexpr float kIconLabelGap = 3.f;

struct PendingRow {
    std::string id;
    Ref<CCSprite> currency;
    int current;
    int total;
};

// rows requested before a LevelInfoLayer was set up
static std::vector<PendingRow> s_pendingRows;

// newest set up layer; empties itself once that layer is freed
static WeakRef<LevelInfoLayer> s_current;

class $modify(CRLevelInfoLayer, LevelInfoLayer) {
    struct Fields {
        std::vector<StatRow> m_rows;
        float m_iconX = 0.f;
        float m_labelX = 0.f;
        float m_topY = 0.f;
        float m_spacing = 0.f;  // vanilla spacing for 4 rows
        bool m_ready = false;
    };

    static void onModify(auto& self) {
        (void)self.setHookPriorityPre("LevelInfoLayer::setupLevelInfo", Priority::Replace);
    }

    static CCLabelBMFont* makeStatLabel() { // wouldve used geode::Label but likely might cause other mod incompatibility issues
        auto label = CCLabelBMFont::create(" ", "bigFont.fnt");
        label->setScale(0.5f);
        label->setAnchorPoint({0.f, 0.5f});
        return label;
    }

    static bool rowVisible(StatRow const& row) {
        return row.icon->isVisible() || row.label->isVisible();
    }

    size_t visibleRowCount() {
        size_t n = 0;
        for (auto& row : m_fields->m_rows) {
            if (rowVisible(row)) n++;
        }
        return n;
    }

    void layoutRows() {
        auto f = m_fields.self();
        if (!f->m_ready) return;
        bool orbsShown = rowVisible(f->m_rows[3]);
        size_t vanillaRows = orbsShown ? 4 : 3;
        float vanillaTop = f->m_topY - (orbsShown ? 0.f : m_iconOffset);
        float bottomY = vanillaTop - f->m_spacing * static_cast<float>(vanillaRows - 1);

        size_t visible = visibleRowCount();
        float topY = vanillaTop;
        float scale = 1.f;
        if (visible > vanillaRows) {
            topY = f->m_topY;
            scale = std::min(1.f, (topY - bottomY) / (f->m_spacing * static_cast<float>(visible - 1)));
        }
        float spacing = f->m_spacing * scale;

        size_t slot = 0;
        for (auto& row : f->m_rows) {
            if (!rowVisible(row)) continue;
            float y = topY - spacing * static_cast<float>(slot++) + row.yOffset * scale;
            row.icon->setScale(row.iconScale * scale);
            row.icon->setAnchorPoint({0.f, 0.5f});
            row.icon->setPosition({f->m_iconX + row.iconXOffset * scale, y});
            row.label->setAnchorPoint({0.f, 0.5f});
            row.label->setPosition({f->m_labelX, y});
            row.label->limitLabelWidth(60.f, 0.5f * scale, 0.f);
        }

        // platformer: length label moves up, exact length label sits 14 below it
        if (m_level->m_levelLength == 5) {
            m_lengthLabel->setPositionY(m_lengthLabel->getPositionY() + 6.f * scale);
        }
        m_exactLengthLabel->limitLabelWidth(42.f, 0.35f * scale, 0.f);
        m_exactLengthLabel->setAnchorPoint({0.f, 0.5f});
        m_exactLengthLabel->setPosition(m_lengthLabel->getPosition() + CCPoint(0.f, -14.f * scale));
    }

    // appends a row under the existing ones; nodes stay direct children of the layer
    void addStatRow(CCNode* icon, CCLabelBMFont* label, float iconXOffset = 0.f) {
        if (!icon->getParent()) addChild(icon);
        if (!label->getParent()) addChild(label);
        if (m_icons) {
            m_icons->addObject(icon);
            m_icons->addObject(label);
        }
        auto f = m_fields.self();
        auto size = icon->getContentSize();
        float maxW = std::min(kMaxIconSize, f->m_labelX - f->m_iconX - kIconLabelGap);
        float maxH = std::min(kMaxIconSize, f->m_spacing);
        float iconScale = 1.f;
        if (size.width > 0.f && size.height > 0.f) {
            iconScale = std::min({1.f, maxW / size.width, maxH / size.height});
        }

        StatRow row{icon, label, iconXOffset, 0.f};
        row.iconScale = iconScale;
        m_fields->m_rows.push_back(std::move(row));
        if (m_challenge) {
            icon->setVisible(false);
            label->setVisible(false);
        }
        layoutRows();
    }

    StatRow* findRow(std::string_view id) {
        if (id.empty()) return nullptr;
        for (auto& row : m_fields->m_rows) {
            if (row.id == id) return &row;
        }
        return nullptr;
    }

    // adds the row, or updates it when a row with this id is already there
    void addCurrencyRow(std::string_view id, CCSprite* currency, int current, int total) {
        if (auto row = findRow(id)) {
            row->total = total;
            updateCurrencyRow(id, current);
            return;
        }
        auto label = makeStatLabel();
        label->setString(fmt::format("{}/{}", current, total).c_str());
        addStatRow(currency, label);
        auto& row = m_fields->m_rows.back();
        row.id = std::string(id);
        row.total = total;
    }

    // returns false when no row has this id
    bool updateCurrencyRow(std::string_view id, int current) {
        auto row = findRow(id);
        if (!row) return false;
        row->label->setString(fmt::format("{}/{}", current, row->total).c_str());
        layoutRows();
        return true;
    }

    // returns false when no row has this id
    bool removeCurrencyRow(std::string_view id) {
        if (id.empty()) return false;
        auto& rows = m_fields->m_rows;
        auto it = std::find_if(rows.begin(), rows.end(), [id](StatRow const& row) { return row.id == id; });
        if (it == rows.end()) return false;
        if (m_icons) {
            m_icons->removeObject(it->icon, false);
            m_icons->removeObject(it->label, false);
        }
        it->icon->removeFromParent();
        it->label->removeFromParent();
        rows.erase(it);
        layoutRows();
        return true;
    }

    // vanilla LevelInfoLayer::setupLevelInfo, with the stats laid out as rows
    void setupLevelInfo() {
        if (Mod::get()->getSettingValue<bool>("disable-custom-currency")) {
            return LevelInfoLayer::setupLevelInfo();
        }
        m_icons = CCArray::create();
        m_icons->retain();
        auto winSize = CCDirector::sharedDirector()->getWinSize();
        auto timeIcon = CCSprite::createWithSpriteFrameName("GJ_timeIcon_001.png");
        auto downloadsIcon = CCSprite::createWithSpriteFrameName("GJ_downloadsIcon_001.png");
        m_orbsIcon = CCSprite::createWithSpriteFrameName("currencyOrbIcon_001.png");
        m_likesIcon = CCSprite::createWithSpriteFrameName("GJ_likesIcon_001.png");
        m_lengthLabel = makeStatLabel();
        m_exactLengthLabel = makeStatLabel();
        m_downloadsLabel = makeStatLabel();
        m_likesLabel = makeStatLabel();
        m_orbsLabel = makeStatLabel();

        // same order as vanilla: m_icons[0] is the time icon, [1] the downloads icon
        m_icons->addObject(timeIcon);
        m_icons->addObject(downloadsIcon);
        m_icons->addObject(m_orbsIcon);
        m_icons->addObject(m_likesIcon);
        m_icons->addObject(m_downloadsLabel);
        m_icons->addObject(m_lengthLabel);
        m_icons->addObject(m_exactLengthLabel);
        m_icons->addObject(m_likesLabel);
        m_icons->addObject(m_orbsLabel);
        addChild(timeIcon);
        addChild(downloadsIcon);
        addChild(m_orbsIcon);
        addChild(m_likesIcon);
        addChild(m_downloadsLabel);
        addChild(m_lengthLabel);
        addChild(m_exactLengthLabel);
        addChild(m_likesLabel);
        addChild(m_orbsLabel);

        int stars = m_level->m_stars.value();
        int length = m_level->m_levelLength;
        float iconX = winSize.width * 0.5f + 80.f;
        float baseY = winSize.height * 0.5f + 51.f;
        float spacing = stars > 0 ? 28.f : 30.f;
        m_iconOffset = 10.f;
        if (stars > 0) baseY += 10.f;

        // rows top to bottom; the first row sits at baseY + spacing like vanilla
        auto f = m_fields.self();
        f->m_iconX = iconX;
        f->m_labelX = iconX + 33.f;
        f->m_topY = baseY + spacing;
        f->m_spacing = spacing;
        f->m_rows = {
            {downloadsIcon, m_downloadsLabel, 0.f, 0.f},
            {m_likesIcon, m_likesLabel, 0.f, 1.f},
            {timeIcon, m_lengthLabel, 0.f, 0.f},
            {m_orbsIcon, m_orbsLabel, 1.f, 0.f},
        };

        // difficulty face, stars / moons
        m_basePosition = CCPoint(winSize.width * 0.5f - 100.f, baseY + 5.f);
        m_difficultySprite = GJDifficultySprite::create(1, static_cast<GJDifficultyName>(1));
        addChild(m_difficultySprite, 3);
        m_difficultySprite->setPosition(m_basePosition);
        m_starsIcon = CCSprite::createWithSpriteFrameName(length == 5 ? "moon_small01_001.png" : "star_small01_001.png");
        addChild(m_starsIcon);
        m_starsIcon->setPosition(m_basePosition + CCPoint(8.f, -30.f));
        m_starsLabel = CCLabelBMFont::create("0", "bigFont.fnt");
        addChild(m_starsLabel);
        m_starsLabel->setAnchorPoint({1.f, 0.5f});
        m_starsLabel->setPosition(m_starsIcon->getPosition() + CCPoint(-8.f, 0.f));
        m_starsLabel->setScale(0.4f);
        m_baseStarsY = m_starsLabel->getPosition().y;

        // gauntlet levels and non-recalled dailies also award diamonds
        auto gsm = GameStatsManager::sharedState();
        int dailyID = m_level->m_dailyID.value();
        bool givesDiamonds = m_level->m_gauntletLevel || (dailyID > 0 && !gsm->isDailyRecall(dailyID));
        if (stars > 0 && givesDiamonds) {
            auto diamond = CCSprite::createWithSpriteFrameName("diamond_small01_001.png");
            addChild(diamond);
            int total = static_cast<unsigned int>(stars - 2) <= 8 ? stars + 2 : 0;
            int awarded = gsm->getAwardedDiamondsForLevel(m_level);
            auto diamondLabel = CCLabelBMFont::create(
                fmt::format("{}/{}", awarded, total).c_str(), "bigFont.fnt");
            addChild(diamondLabel);
            diamondLabel->setAnchorPoint({1.f, 0.5f});
            diamondLabel->setScale(0.35f);
            float labelWidth = diamondLabel->getContentSize().width;
            float yOffset = stars == 10 ? -4.f : 0.f;
            diamond->setPosition(m_basePosition +
                                 CCPoint(diamondLabel->getScale() * labelWidth * 0.5f + 2.f, yOffset - 44.5f));
            diamondLabel->setPosition(diamond->getPosition() + CCPoint(-8.f, 0.f));
            if (awarded == total) diamondLabel->setColor({100, 255, 255});
        }

        if (m_challenge) {
            for (auto node : CCArrayExt<CCNode*>(m_icons)) node->setVisible(false);
            m_orbsIcon->setVisible(false);
            m_orbsLabel->setVisible(false);
        }

        f->m_ready = true;
        s_current = WeakRef<LevelInfoLayer>(this);

        // rows other mods asked for before this layer existed
        auto pending = std::move(s_pendingRows);
        s_pendingRows.clear();
        for (auto& row : pending) addCurrencyRow(row.id, row.currency, row.current, row.total);

        updateLabelValues();
    }

    // vanilla resets the label scales here, so lay the rows out again after it
    void updateLabelValues() {
        LevelInfoLayer::updateLabelValues();
        layoutRows();
    }
};

static PendingRow* findPending(std::string_view id) {
    if (id.empty()) return nullptr;
    for (auto& row : s_pendingRows) {
        if (row.id == id) return &row;
    }
    return nullptr;
}

void addLevelInfoCurrencyRow(std::string_view id, CCSprite* currency, int current, int total) {
    if (!currency) return;
    if (auto layer = s_current.lock()) {
        static_cast<CRLevelInfoLayer*>(layer.data())->addCurrencyRow(id, currency, current, total);
    } else if (auto pending = findPending(id)) {
        *pending = {std::string(id), currency, current, total};
    } else {
        s_pendingRows.push_back({std::string(id), currency, current, total});
    }
}

void updateLevelInfoCurrencyRow(std::string_view id, int current) {
    if (auto layer = s_current.lock()) {
        if (static_cast<CRLevelInfoLayer*>(layer.data())->updateCurrencyRow(id, current)) return;
    }
    // not on a layer yet: update the queued row instead
    if (auto pending = findPending(id)) pending->current = current;
}

void removeLevelInfoCurrencyRow(std::string_view id) {
    if (auto layer = s_current.lock()) {
        static_cast<CRLevelInfoLayer*>(layer.data())->removeCurrencyRow(id);
    }
    std::erase_if(s_pendingRows, [id](PendingRow const& row) { return row.id == id; });
}
