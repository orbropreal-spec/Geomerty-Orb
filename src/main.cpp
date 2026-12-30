#include <Geode/Geode.hpp>
#include <Geode/ui/MDTextArea.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <Geode/modify/OptionsLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/CCScheduler.hpp>
#include <chrono>
#include <deque>
#include "menu.hpp"

using namespace geode::prelude;

// GD fonts have no Cyrillic, so all in-game text is English.
class ConceptNewsPopup : public Popup {
protected:
    bool init() {
        if (!Popup::init(360.f, 240.f)) return false;
        this->setTitle("Update 2.3 (fan concept)");

        auto text = MDTextArea::create(
            "# What's new\n\n"
            "- **Mod menu**: press Tab\n"
            "- FPS, CPS, attempts and precise percentage\n"
            "- Practice noclip and visual tweaks\n"
            "- Editor object counter\n\n"
            "This is a fan mod, not an official RobTop update.",
            { 320.f, 170.f }
        );
        m_mainLayer->addChildAtPosition(text, Anchor::Center, { 0.f, -12.f });
        return true;
    }

public:
    static ConceptNewsPopup* create() {
        auto ret = new ConceptNewsPopup();
        if (ret->init()) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }
};

class $modify(ConceptMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;

        auto menu = this->getChildByID("bottom-menu");
        if (!menu) return true;

        auto button = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("2.3"), this, menu_selector(ConceptMenuLayer::onNews)
        );
        button->setID("news-button"_spr);
        menu->addChild(button);
        menu->updateLayout();
        return true;
    }

    void onNews(CCObject*) {
        ConceptNewsPopup::create()->show();
    }
};

static std::deque<std::chrono::steady_clock::time_point> s_clicks;

class $modify(ConceptPlayLayer, PlayLayer) {
    struct Fields {
        CCLabelBMFont* m_hud = nullptr;
        int m_attempts = 0;
        float m_frame = 0.f;
        float m_time = 0.f;
        bool m_savedLdm = false;
    };

    bool init(GJGameLevel* level, bool dontCreateObjects) {
        s_clicks.clear();
        bool savedLdm = level->m_lowDetailModeToggled;
        if (enabled("ldm")) level->m_lowDetailModeToggled = true;
        if (!PlayLayer::init(level, dontCreateObjects)) {
            level->m_lowDetailModeToggled = savedLdm;
            return false;
        }
        m_fields->m_savedLdm = savedLdm;

        auto size = CCDirector::get()->getWinSize();
        auto hud = CCLabelBMFont::create("", "bigFont.fnt");
        hud->setScale(.3f);
        hud->setOpacity(180);
        hud->setAnchorPoint({ 0.f, 1.f });
        hud->setPosition({ 6.f, size.height - 6.f });
        hud->setID("hud"_spr);
        this->addChild(hud, 1000);
        m_fields->m_hud = hud;
        return true;
    }

    void onQuit() {
        // do not keep our forced value on the level
        m_level->m_lowDetailModeToggled = m_fields->m_savedLdm;
        PlayLayer::onQuit();
    }

    void resetLevel() {
        PlayLayer::resetLevel();
        m_fields->m_attempts++;
    }

    void destroyPlayer(PlayerObject* player, GameObject* object) {
        // practice only, so normal progress is never affected
        if (m_isPracticeMode && object != m_anticheatSpike && enabled("noclip")) return;
        PlayLayer::destroyPlayer(player, object);
    }

    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);

        if (m_attemptLabel) m_attemptLabel->setVisible(!enabled("no-attempt"));

        auto hud = m_fields->m_hud;
        if (!hud) return;

        float real = CCDirector::get()->getDeltaTime();
        m_fields->m_time += real;
        m_fields->m_frame = m_fields->m_frame == 0.f ? real : m_fields->m_frame * .95f + real * .05f;

        auto now = std::chrono::steady_clock::now();
        while (!s_clicks.empty() && now - s_clicks.front() > std::chrono::seconds(1))
            s_clicks.pop_front();

        std::string text;
        if (enabled("percent") && !m_level->isPlatformer())
            text += fmt::format("{:.2f}%\n", this->getCurrentPercent());
        if (enabled("fps") && m_fields->m_frame > 0.f)
            text += fmt::format("FPS: {:.0f}\n", 1.f / m_fields->m_frame);
        if (enabled("cps"))
            text += fmt::format("CPS: {}\n", s_clicks.size());
        if (enabled("attempts"))
            text += fmt::format("Session: {}\n", std::max(1, m_fields->m_attempts));
        if (m_isPracticeMode && enabled("noclip"))
            text += "NOCLIP\n";
        if (m_isPracticeMode && practiceSpeed() != 1.0)
            text += fmt::format("Speed: {:.1f}x\n", practiceSpeed());
        hud->setString(text.c_str());

        if (enabled("rainbow")) {
            float t = m_fields->m_time * 2.f;
            auto wave = [t](float shift) {
                return static_cast<GLubyte>(127.5f + 127.5f * std::sin(t + shift));
            };
            hud->setColor({ wave(0.f), wave(2.094f), wave(4.188f) });
        }
        else {
            hud->setColor({ 255, 255, 255 });
        }
    }
};

class $modify(ConceptBaseLayer, GJBaseGameLayer) {
    void handleButton(bool down, int button, bool isPlayer1) {
        GJBaseGameLayer::handleButton(down, button, isPlayer1);
        if (down && button == 1 && PlayLayer::get())
            s_clicks.push_back(std::chrono::steady_clock::now());
    }

    void shakeCamera(float duration, float strength, float interval) {
        if (enabled("no-shake")) return;
        GJBaseGameLayer::shakeCamera(duration, strength, interval);
    }
};

class $modify(ConceptShaders, GJBaseGameLayer) {
    void triggerShaderCommand(ShaderGameObject* object) {
        if (enabled("no-shader") && PlayLayer::get()) return;
        GJBaseGameLayer::triggerShaderCommand(object);
    }
};

class $modify(ConceptScheduler, CCScheduler) {
    void update(float dt) {
        auto play = PlayLayer::get();
        if (play && play->m_isPracticeMode && !play->m_isPaused)
            dt *= static_cast<float>(practiceSpeed());
        CCScheduler::update(dt);
    }
};

class $modify(ConceptPlayer, PlayerObject) {
    void playDeathEffect() {
        if (enabled("no-death")) return;
        PlayerObject::playDeathEffect();
    }
};

class $modify(ConceptOptionsLayer, OptionsLayer) {
    void customSetup() {
        OptionsLayer::customSetup();

        auto menu = CCMenu::create();
        menu->setPosition({ 0.f, 0.f });
        menu->setID("mod-menu"_spr);

        auto button = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("Mod Menu"), this, menu_selector(ConceptOptionsLayer::onModMenu)
        );
        button->setScale(.7f);
        button->m_baseScale = .7f;
        button->setPosition({ 60.f, 30.f });
        menu->addChild(button);
        m_mainLayer->addChild(menu, 10);
        handleTouchPriority(this);
    }

    void onModMenu(CCObject*) {
        toggleModMenu();
    }
};

class $modify(ConceptPauseLayer, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();

        auto menu = this->getChildByID("right-button-menu");
        if (!menu) return;

        auto button = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("2.3"), this, menu_selector(ConceptPauseLayer::onModMenu)
        );
        button->setID("mod-menu-button"_spr);
        menu->addChild(button);
        menu->updateLayout();
    }

    void onModMenu(CCObject*) {
        toggleModMenu();
    }
};

class $modify(ConceptEditorUI, EditorUI) {
    struct Fields {
        CCLabelBMFont* m_counter = nullptr;
    };

    bool init(LevelEditorLayer* editor) {
        if (!EditorUI::init(editor)) return false;

        auto size = CCDirector::get()->getWinSize();
        auto label = CCLabelBMFont::create("", "chatFont.fnt");
        label->setScale(.6f);
        label->setPosition({ size.width / 2.f, size.height - 45.f });
        label->setID("object-counter"_spr);
        this->addChild(label);
        m_fields->m_counter = label;
        this->schedule(schedule_selector(ConceptEditorUI::updateCounter), .2f);
        return true;
    }

    void updateCounter(float) {
        if (auto label = m_fields->m_counter) {
            label->setVisible(enabled("counter"));
            label->setString(fmt::format(
                "Objects: {}  Selected: {}",
                m_editorLayer->m_objects->count(),
                this->getSelectedObjects()->count()
            ).c_str());
        }
    }
};
