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
#include <Geode/modify/GJGameLevel.hpp>
#include <Geode/modify/GameStatsManager.hpp>
#include <chrono>
#include <ctime>
#include <Geode/modify/RingObject.hpp>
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
            "- Cheats with Safe Mode and visual tweaks\n"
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

// Set once an attempt used a cheat (or Safe Mode). While set, nothing is saved.
static bool s_blocked = false;

static void updateBlocked() {
    auto play = PlayLayer::get();
    if (!play) return;
    if (enabled("safe-mode") || (!play->m_isPracticeMode &&
        (enabled("noclip") || enabled("inf-jump") || enabled("hitboxes") || gameSpeed() != 1.0))) {
        s_blocked = true;
    }
}

// The game saves no progress in test mode, so borrow it around saving code.
template <class Fn>
static void runWithoutSaving(PlayLayer* play, Fn&& fn) {
    updateBlocked();
    bool old = play->m_isTestMode;
    if (s_blocked) play->m_isTestMode = true;
    fn();
    play->m_isTestMode = old;
}

class $modify(ConceptPlayLayer, PlayLayer) {
    struct Fields {
        CCLabelBMFont* m_hud = nullptr;
        int m_attempts = 0;
        float m_frame = 0.f;
        float m_time = 0.f;
        bool m_savedLdm = false;
        bool m_hitboxes = false;
        bool m_trailHidden = false;
        float m_attemptTime = 0.f;
        bool m_pauseHidden = false;
        bool m_barHidden = false;
        bool m_percentHidden = false;
    };

    bool init(GJGameLevel* level, bool dontCreateObjects) {
        s_clicks.clear();
        s_blocked = false;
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
        s_blocked = false;
    }

    void resetLevel() {
        // a platformer checkpoint keeps the progress, so it keeps the block too
        bool fromStart = !m_checkpointArray || m_checkpointArray->count() == 0;
        if (fromStart) s_blocked = false;
        PlayLayer::resetLevel();
        m_fields->m_attemptTime = 0.f;
        m_fields->m_attempts++;
    }

    void destroyPlayer(PlayerObject* player, GameObject* object) {
        updateBlocked();
        if (object != m_anticheatSpike && enabled("noclip")) return;
        runWithoutSaving(this, [&] { PlayLayer::destroyPlayer(player, object); });
    }

    void levelComplete() {
        runWithoutSaving(this, [&] { PlayLayer::levelComplete(); });
    }

    void applyHitboxes() {
        bool on = enabled("hitboxes");
        if (on) {
            m_isDebugDrawEnabled = true;
            this->updateDebugDraw();
            if (m_debugDrawNode) m_debugDrawNode->setVisible(true);
        }
        else if (m_fields->m_hitboxes) {
            m_isDebugDrawEnabled = false;
            if (m_debugDrawNode) {
                m_debugDrawNode->clear();
                m_debugDrawNode->setVisible(false);
            }
        }
        m_fields->m_hitboxes = on;
    }

    void hideNode(CCNode* node, bool hide, bool& hidden) {
        if (!node) return;
        if (hide && node->isVisible()) {
            node->setVisible(false);
            hidden = true;
        }
        else if (!hide && hidden) {
            node->setVisible(true);
            hidden = false;
        }
    }

    void applyInterface() {
        if (m_uiLayer)
            this->hideNode(m_uiLayer->m_pauseBtn, enabled("no-pause-btn"), m_fields->m_pauseHidden);
        this->hideNode(m_progressBar, enabled("no-progress-bar"), m_fields->m_barHidden);
        this->hideNode(m_percentageLabel, enabled("no-game-percent"), m_fields->m_percentHidden);
    }

    void applyTrail() {
        bool hide = enabled("no-trail");
        if (!hide && !m_fields->m_trailHidden) return;
        for (auto player : { m_player1, m_player2 }) {
            if (!player) continue;
            if (player->m_regularTrail) player->m_regularTrail->setVisible(!hide);
            if (player->m_waveTrail) player->m_waveTrail->setVisible(!hide);
        }
        m_fields->m_trailHidden = hide;
    }

    void showNewBest(bool newReward, int orbs, int diamonds, bool demonKey, bool noRetry, bool noTitle) {
        if (s_blocked || enabled("no-newbest")) return;
        PlayLayer::showNewBest(newReward, orbs, diamonds, demonKey, noRetry, noTitle);
    }

    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);

        if (m_attemptLabel) m_attemptLabel->setVisible(!enabled("no-attempt"));

        updateBlocked();
        this->applyHitboxes();
        this->applyTrail();
        this->applyInterface();

        auto hud = m_fields->m_hud;
        if (!hud) return;

        float real = CCDirector::get()->getDeltaTime();
        m_fields->m_time += real;
        m_fields->m_frame = m_fields->m_frame == 0.f ? real : m_fields->m_frame * .95f + real * .05f;

        auto now = std::chrono::steady_clock::now();
        while (!s_clicks.empty() && now - s_clicks.front() > std::chrono::seconds(1))
            s_clicks.pop_front();

        if (!m_isPaused) m_fields->m_attemptTime += real;
        auto clockText = [](float seconds) {
            int total = static_cast<int>(seconds);
            return fmt::format("{}:{:02}", total / 60, total % 60);
        };

        std::string text;
        if (enabled("level-name"))
            text += fmt::format("{}\n", std::string(m_level->m_levelName));
        if (enabled("timer"))
            text += fmt::format("Attempt: {}\n", clockText(m_fields->m_attemptTime));
        if (enabled("session-time"))
            text += fmt::format("Level: {}\n", clockText(m_fields->m_time));
        if (enabled("clock")) {
            std::time_t stamp = std::time(nullptr);
            if (auto tm = std::localtime(&stamp))
                text += fmt::format("{:02}:{:02}\n", tm->tm_hour, tm->tm_min);
        }
        if (enabled("jumps"))
            text += fmt::format("Jumps: {}\n", m_jumps);
        if (enabled("best") && !m_level->isPlatformer())
            text += fmt::format("Best: {}%\n", m_level->m_normalPercent.value());
        if (enabled("percent") && !m_level->isPlatformer())
            text += fmt::format("{:.2f}%\n", this->getCurrentPercent());
        if (enabled("fps") && m_fields->m_frame > 0.f)
            text += fmt::format("FPS: {:.0f}\n", 1.f / m_fields->m_frame);
        if (enabled("cps"))
            text += fmt::format("CPS: {}\n", s_clicks.size());
        if (enabled("attempts"))
            text += fmt::format("Session: {}\n", std::max(1, m_fields->m_attempts));
        if (enabled("noclip"))
            text += "NOCLIP\n";
        if (gameSpeed() != 1.0)
            text += fmt::format("Speed: {:.1f}x\n", gameSpeed());
        if (s_blocked)
            text += "SAFE MODE\n";
        hud->setString(text.c_str());

        int corner = static_cast<int>(hudValue("hud-corner", 0));
        bool right = corner % 2 == 1;
        bool bottom = corner >= 2;
        auto win = CCDirector::get()->getWinSize();
        hud->setScale(static_cast<float>(hudValue("hud-size", .3)));
        hud->setOpacity(static_cast<GLubyte>(255.0 * hudValue("hud-alpha", .7)));
        hud->setAlignment(right ? kCCTextAlignmentRight : kCCTextAlignmentLeft);
        hud->setAnchorPoint({ right ? 1.f : 0.f, bottom ? 0.f : 1.f });
        hud->setPosition({ right ? win.width - 6.f : 6.f, bottom ? 6.f : win.height - 6.f });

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
        if (play && !play->m_isPaused)
            dt *= static_cast<float>(gameSpeed());
        CCScheduler::update(dt);
    }
};

class $modify(ConceptEffects, GJBaseGameLayer) {
    void toggleFlipped(bool flip, bool noEffects) {
        GJBaseGameLayer::toggleFlipped(flip, noEffects || enabled("no-mirror"));
    }

    void lightningFlash(
        CCPoint from, CCPoint to, ccColor3B color, float lineWidth,
        float duration, int displacement, bool flash, float opacity
    ) {
        if (enabled("no-lightning")) return;
        GJBaseGameLayer::lightningFlash(from, to, color, lineWidth, duration, displacement, flash, opacity);
    }
};

class $modify(ConceptRing, RingObject) {
    void spawnCircle() {
        if (enabled("no-orb-circle")) return;
        RingObject::spawnCircle();
    }
};

class $modify(ConceptPlayer, PlayerObject) {
    void spawnCircle() {
        if (enabled("no-player-circle")) return;
        PlayerObject::spawnCircle();
    }

    void spawnDualCircle() {
        if (enabled("no-player-circle")) return;
        PlayerObject::spawnDualCircle();
    }

    void spawnPortalCircle(ccColor3B color, float startRadius) {
        if (enabled("no-player-circle")) return;
        PlayerObject::spawnPortalCircle(color, startRadius);
    }

    void spawnScaleCircle() {
        if (enabled("no-player-circle")) return;
        PlayerObject::spawnScaleCircle();
    }

    void playBumpEffect(int objectType, GameObject* object) {
        if (enabled("no-bump")) return;
        PlayerObject::playBumpEffect(objectType, object);
    }

    bool pushButton(PlayerButton button) {
        auto play = PlayLayer::get();
        if (play && button == PlayerButton::Jump &&
            (this == play->m_player1 || this == play->m_player2) && enabled("inf-jump")) {
            updateBlocked();
            m_isOnGround = true;
        }
        return PlayerObject::pushButton(button);
    }

    void playSpawnEffect() {
        if (enabled("no-spawn")) return;
        PlayerObject::playSpawnEffect();
    }

    void playSpiderDashEffect(CCPoint from, CCPoint to) {
        if (enabled("no-spider")) return;
        PlayerObject::playSpiderDashEffect(from, to);
    }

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

class $modify(ConceptLevel, GJGameLevel) {
    void savePercentage(int percent, bool isPracticeMode, int clicks, int attempts, bool isChkValid) {
        if (s_blocked) return;
        GJGameLevel::savePercentage(percent, isPracticeMode, clicks, attempts, isChkValid);
    }
};

class $modify(ConceptStats, GameStatsManager) {
    void completedLevel(GJGameLevel* level) {
        if (s_blocked) return;
        GameStatsManager::completedLevel(level);
    }
};

class $modify(ConceptPauseLayer, PauseLayer) {
    void onQuit(CCObject* sender) {
        if (!enabled("confirm-exit")) return PauseLayer::onQuit(sender);

        Ref<ConceptPauseLayer> self = this;
        createQuickPopup("Exit", "Leave this level?", "Cancel", "Exit", [self](auto, bool yes) {
            if (yes) self->PauseLayer::onQuit(nullptr);
        });
    }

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
