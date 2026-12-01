#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/GJGameLevel.hpp>

using namespace geode::prelude;

static constexpr int TAG_SNOW = 7001, TAG_DIM = 7002, TAG_SHAKE = 7003;

static CCScene* scene() { return CCDirector::get()->getRunningScene(); }

// ---------- effects (applied to the current scene) ----------
static void setSnow(bool on) {
    auto s = scene(); if (!s) return;
    if (auto old = s->getChildByTag(TAG_SNOW)) old->removeFromParent();
    if (on) {
        auto p = CCParticleSnow::create();
        p->setTag(TAG_SNOW);
        s->addChild(p, 9000);
    }
}
static void setDim(bool on) {
    auto s = scene(); if (!s) return;
    if (auto old = s->getChildByTag(TAG_DIM)) old->removeFromParent();
    if (on) {
        auto l = CCLayerColor::create({10, 20, 70, 110});
        l->setTag(TAG_DIM);
        s->addChild(l, 8999);
    }
}
static void setShake(bool on) {
    auto s = scene(); if (!s) return;
    s->stopActionByTag(TAG_SHAKE);
    s->setPosition({0, 0});
    if (on) {
        auto a = CCRepeatForever::create(CCSequence::create(
            CCMoveTo::create(0.03f, {4, 3}), CCMoveTo::create(0.03f, {-4, -3}),
            CCMoveTo::create(0.03f, {3, -4}), CCMoveTo::create(0.03f, {-3, 4}), nullptr));
        a->setTag(TAG_SHAKE);
        s->runAction(a);
    }
}
static void setTilt(bool on) {
    if (auto s = scene()) s->setRotation(on ? 2.5f : 0.f);
}
static void confetti() {
    auto s = scene(); if (!s) return;
    auto p = CCParticleExplosion::create();
    p->setPosition(CCDirector::get()->getWinSize() / 2);
    p->setAutoRemoveOnFinish(true);
    s->addChild(p, 9001);
}

// ---------- the menu ----------
class FrostPopup : public geode::Popup<> {
protected:
    void addToggle(const char* text, float y, SEL_MenuHandler cb, bool value) {
        auto t = CCMenuItemToggler::createWithStandardSprites(this, cb, 0.58f);
        t->toggle(value);
        t->setPosition({-115.f, y});
        m_buttonMenu->addChild(t);

        auto l = CCLabelBMFont::create(text, "bigFont.fnt");
        l->setScale(0.42f);
        l->setAnchorPoint({0.f, 0.5f});
        l->setPosition({-95.f, y});
        m_buttonMenu->addChild(l);
    }

    void addButton(const char* text, float y, SEL_MenuHandler cb) {
        auto spr = ButtonSprite::create(text, 95, true, "bigFont.fnt", "GJ_button_01.png", 26.f, 0.5f);
        auto b = CCMenuItemSpriteExtra::create(spr, this, cb);
        b->setPosition({82.f, y});
        m_buttonMenu->addChild(b);
    }

    bool setup() override {
        this->setTitle("Frost Mod Menu");
        auto m = Mod::get();

        float y = 82.f;
        addToggle("Safe Mode", y, menu_selector(FrostPopup::onSafe), m->getSavedValue<bool>("safe", true)); y -= 34.f;
        addToggle("True Noclip", y, menu_selector(FrostPopup::onNoclip), m->getSavedValue<bool>("noclip")); y -= 34.f;
        addToggle("Falling Snow", y, menu_selector(FrostPopup::onSnow), m->getSavedValue<bool>("snow")); y -= 34.f;
        addToggle("Midnight Blue", y, menu_selector(FrostPopup::onDim), m->getSavedValue<bool>("dim")); y -= 34.f;
        addToggle("Earthquake", y, menu_selector(FrostPopup::onShake), m->getSavedValue<bool>("shake")); y -= 34.f;
        addToggle("Tilt", y, menu_selector(FrostPopup::onTilt), m->getSavedValue<bool>("tilt"));

        addButton("Confetti", 35.f, menu_selector(FrostPopup::onConfetti));
        addButton("BSOD", -15.f, menu_selector(FrostPopup::onBsod));
        addButton("Reset", -65.f, menu_selector(FrostPopup::onReset));
        return true;
    }

    static void save(const char* k, bool v) { Mod::get()->setSavedValue<bool>(k, v); }
    static bool nextState(CCObject* s) {
        return static_cast<CCMenuItemToggler*>(s)->isToggled();
    }

    void onSafe(CCObject* s)   { save("safe", nextState(s)); }
    void onNoclip(CCObject* s) { save("noclip", nextState(s)); }
    void onSnow(CCObject* s)   { bool v = nextState(s); save("snow", v);  setSnow(v); }
    void onDim(CCObject* s)    { bool v = nextState(s); save("dim", v);   setDim(v); }
    void onShake(CCObject* s)  { bool v = nextState(s); save("shake", v); setShake(v); }
    void onTilt(CCObject* s)   { bool v = nextState(s); save("tilt", v);  setTilt(v); }

    void onConfetti(CCObject*) { confetti(); }
    void onBsod(CCObject*) {
        FLAlertLayer::create(
            "A problem has been detected",
            "Your game has been shut down to prevent damage.\n(Just kidding. Frost Mod Menu.)",
            "OK"
        )->show();
    }
    void onReset(CCObject*) {
        for (auto k : {"noclip", "snow", "dim", "shake", "tilt"}) save(k, false);
        setSnow(false); setDim(false); setShake(false); setTilt(false);
        this->onClose(nullptr);
    }

public:
    static FrostPopup* create() {
        auto r = new FrostPopup();
        if (r->initAnchored(300.f, 280.f)) { r->autorelease(); return r; }
        delete r; return nullptr;
    }
};

// ---------- the button on the main menu ----------
class $modify(FrostMenu, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;
        auto spr = ButtonSprite::create("Frost");
        auto btn = CCMenuItemSpriteExtra::create(spr, this, menu_selector(FrostMenu::onFrost));
        btn->setID("frost-button"_spr);
        if (auto menu = this->getChildByID("bottom-menu")) {
            menu->addChild(btn);
            menu->updateLayout();
        }
        return true;
    }
    void onFrost(CCObject*) { FrostPopup::create()->show(); }
};

// ---------- true noclip: just ignore deaths ----------
class $modify(FrostPlay, PlayLayer) {
    void destroyPlayer(PlayerObject* player, GameObject* obj) {
        if (Mod::get()->getSavedValue<bool>("noclip") && obj != m_anticheatSpike) return;
        PlayLayer::destroyPlayer(player, obj);
    }
    void levelComplete() {
        if (Mod::get()->getSavedValue<bool>("safe", true)) {
            Notification::create("Safe Mode: progress not saved", NotificationIcon::Info)->show();
        }
        PlayLayer::levelComplete();
    }
};

// ---------- safe mode: don't save progress or percentages ----------
static bool safeOn() { return Mod::get()->getSavedValue<bool>("safe", true); }

class $modify(FrostLevel, GJGameLevel) {
    void savePercentage(int percent, bool practice, int clicks, int attempts, bool platformer) {
        if (safeOn()) return;
        GJGameLevel::savePercentage(percent, practice, clicks, attempts, platformer);
    }
};
