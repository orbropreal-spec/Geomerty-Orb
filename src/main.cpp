#include <Geode/Geode.hpp>
#include <Geode/ui/MDTextArea.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/EditorUI.hpp>

using namespace geode::prelude;

// GD fonts have no Cyrillic, so all in-game text is English.
class ConceptNewsPopup : public Popup {
protected:
    bool init() {
        if (!Popup::init(360.f, 240.f)) return false;
        this->setTitle("Update 2.3 (fan concept)");

        auto text = MDTextArea::create(
            "# What's new\n\n"
            "- **Precise percentage** while playing\n"
            "- **Editor counter**: objects and selection\n"
            "- New **2.3** button in the main menu\n\n"
            "Toggle features in the mod settings.\n\n"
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

class $modify(ConceptPlayLayer, PlayLayer) {
    struct Fields {
        CCLabelBMFont* m_percent = nullptr;
    };

    bool init(GJGameLevel* level, bool dontCreateObjects) {
        if (!PlayLayer::init(level, dontCreateObjects)) return false;

        if (!Mod::get()->getSettingValue<bool>("precise-percent") || level->isPlatformer())
            return true;

        auto size = CCDirector::get()->getWinSize();
        auto label = CCLabelBMFont::create("0.00%", "bigFont.fnt");
        label->setScale(.35f);
        label->setOpacity(180);
        label->setAnchorPoint({ 0.f, 1.f });
        label->setPosition({ 6.f, size.height - 6.f });
        label->setID("precise-percent"_spr);
        this->addChild(label, 1000);
        m_fields->m_percent = label;
        return true;
    }

    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);
        if (auto label = m_fields->m_percent) {
            label->setString(fmt::format("{:.2f}%", this->getCurrentPercent()).c_str());
        }
    }
};

class $modify(ConceptEditorUI, EditorUI) {
    struct Fields {
        CCLabelBMFont* m_counter = nullptr;
    };

    bool init(LevelEditorLayer* editor) {
        if (!EditorUI::init(editor)) return false;

        if (!Mod::get()->getSettingValue<bool>("editor-counter")) return true;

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
            label->setString(fmt::format(
                "Objects: {}  Selected: {}",
                m_editorLayer->m_objects->count(),
                this->getSelectedObjects()->count()
            ).c_str());
        }
    }
};
