#include <Geode/Geode.hpp>

using namespace geode::prelude;

class $modify(ToolkitMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;

        auto winSize = CCDirector::sharedDirector()->getWinSize();
        auto label = CCLabelBMFont::create("ULTIMATE", "goldFont.fnt");
        if (!label) return true;
        label->setScale(0.38f);

        auto button = CCMenuItemLabel::create(
            label,
            this,
            menu_selector(ToolkitMenuLayer::onOpenToolkit)
        );
        if (!button) return true;
        button->setID("ultimate-gd-toolkit-button");
        button->setPosition({winSize.width - 64.0f, 42.0f});

        auto menu = CCMenu::create();
        if (!menu) return true;
        menu->setID("ultimate-gd-toolkit-menu");
        menu->setPosition({0, 0});
        menu->addChild(button);
        this->addChild(menu, 1000);
        return true;
    }

    void onOpenToolkit(CCObject*) {
        FLAlertLayer::create(
            "ULTIMATE GD TOOLKIT",
            "<co>PLAYER TOOLKIT</c>\n\n"
            "FPS Counter  |  Click Counter\n"
            "Practice Plus  |  Editor Utilities\n"
            "Auto Decor  |  Save Manager\n\n"
            "Starter build: advanced modules are not active yet.",
            "Close"
        )->show();
    }
};

$on_mod(Loaded) {
    log::info("ULTIMATE GD TOOLKIT loaded");
}
