#pragma once
#include <Geode/Geode.hpp>

using namespace geode::prelude;

struct Feature {
    char const* key;
    char const* name;
    bool def;
};

inline constexpr Feature FEATURES[] = {
    { "percent", "Precise %", true },
    { "fps", "FPS counter", false },
    { "cps", "CPS counter", false },
    { "attempts", "Session attempts", false },
    { "rainbow", "Rainbow HUD", false },
    { "counter", "Editor counter", true },
    { "noclip", "Noclip (practice)", false },
    { "no-death", "No death effect", false },
    { "no-shake", "No camera shake", false },
    { "no-attempt", "Hide Attempt text", false },
};

inline bool enabled(char const* key) {
    for (auto const& f : FEATURES) {
        if (std::string_view(f.key) == key)
            return Mod::get()->getSavedValue<bool>(f.key, f.def);
    }
    return false;
}

class ModMenuPopup : public Popup {
protected:
    bool init() {
        if (!Popup::init(400.f, 250.f)) return false;
        this->setTitle("2.3 Mod Menu");

        for (int i = 0; i < static_cast<int>(std::size(FEATURES)); i++) {
            auto const& f = FEATURES[i];
            float x = i < 5 ? 40.f : 225.f;
            float y = 190.f - (i % 5) * 34.f;

            auto toggle = CCMenuItemToggler::createWithStandardSprites(
                this, menu_selector(ModMenuPopup::onToggle), .7f
            );
            toggle->setTag(i);
            toggle->toggle(enabled(f.key));
            toggle->setPosition({ x, y });
            m_buttonMenu->addChild(toggle);

            auto label = CCLabelBMFont::create(f.name, "bigFont.fnt");
            label->setAnchorPoint({ 0.f, .5f });
            label->limitLabelWidth(135.f, .4f, .1f);
            label->setPosition({ x + 18.f, y });
            m_mainLayer->addChild(label);
        }

        auto note = CCLabelBMFont::create(
            "Noclip works only in practice mode", "chatFont.fnt"
        );
        note->setScale(.6f);
        note->setPosition({ 200.f, 20.f });
        m_mainLayer->addChild(note);
        return true;
    }

    // isToggled() still holds the old state inside this callback
    void onToggle(CCObject* sender) {
        auto toggle = static_cast<CCMenuItemToggler*>(sender);
        Mod::get()->setSavedValue<bool>(FEATURES[toggle->getTag()].key, !toggle->isToggled());
    }

public:
    static ModMenuPopup* create() {
        auto ret = new ModMenuPopup();
        if (ret->init()) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }
};
