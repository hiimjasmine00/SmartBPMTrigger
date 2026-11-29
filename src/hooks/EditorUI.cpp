#include "../classes/SBTSettingsPopup.hpp"
#include <Geode/modify/EditorUI.hpp>
#include <Geode/ui/BasedButtonSprite.hpp>
#include <jasmine/hook.hpp>

using namespace geode::prelude;

class $modify(SBTEditorUI, EditorUI) {
    static void onModify(ModifyBase<ModifyDerive<SBTEditorUI, EditorUI>>& self) {
        jasmine::hook::modify(self.m_hooks, "EditorUI::init", "enabled");
    }

    bool init(LevelEditorLayer* layer) {
        if (!EditorUI::init(layer)) return false;

        auto settingsMenu = getChildByID("settings-menu");
        if (!settingsMenu) return true;

        auto bpmPlusSprite = CircleButtonSprite::createWithSprite("SBT_bpmPlus_001.png"_spr, 1.0f, CircleBaseColor::Green, CircleBaseSize::Small);
        bpmPlusSprite->setScale(0.7f);
        auto bpmPlusButton = CCMenuItemSpriteExtra::create(bpmPlusSprite, this, menu_selector(SBTEditorUI::onBPMPlus));
        bpmPlusButton->setID("bpm-plus-button"_spr);
        settingsMenu->addChild(bpmPlusButton);
        settingsMenu->updateLayout();

        return true;
    }

    void onBPMPlus(CCObject*) {
        SBTSettingsPopup::create(m_editorLayer)->show();
    }
};
