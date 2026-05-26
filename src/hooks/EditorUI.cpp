#include "../SmartBPMTrigger.hpp"
#include "../classes/SBTSettingsPopup.hpp"
#include "../classes/SBTTriggerData.hpp"
#include <alphalaneous.good_grid/include/DrawLayers.hpp>
#include <Geode/binding/EditButtonBar.hpp>
#include <Geode/binding/GameManager.hpp>
#include <Geode/binding/LevelEditorLayer.hpp>
#include <Geode/binding/AudioLineGuideGameObject.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <jasmine/hook.hpp>
#include <jasmine/setting.hpp>

using namespace geode::prelude;

class $modify(SBTEditorUI, EditorUI) {
    static void onModify(ModifyBase<ModifyDerive<SBTEditorUI, EditorUI>>& self) {
        jasmine::hook::modify(self.m_hooks, "EditorUI::createMoveMenu", "enabled");
    }

    void createMoveMenu() {
        EditorUI::createMoveMenu();

        auto dict = SmartBPMTrigger::getGameManager()->m_valueKeeper;
        auto bpmPlusButton = getSpriteButton(CCSprite::create("SBT_bpmPlus_001.png"_spr),
            menu_selector(SBTEditorUI::onBPMPlus), nullptr, 0.9f, 1, { 0.0f, -2.0f });
        bpmPlusButton->setID("bpm-plus-button"_spr);
        m_editButtonBar->m_buttonArray->addObject(bpmPlusButton);
        m_editButtonBar->reloadItems(dict ? dict->valueForKey("gv_0049")->intValue() : 6, dict ? dict->valueForKey("gv_0050")->intValue() : 2);
    }

    void onBPMPlus(CCObject*) {
        SBTSettingsPopup::create(m_editorLayer)->show();
    }

    bool init(LevelEditorLayer* editorLayer) {
        if (!EditorUI::init(editorLayer)) return false;

        auto guidelines = editorLayer->m_drawGridLayer->getChildByType<good_grid::Guidelines>(0);

        auto orangeColor = jasmine::setting::get<ccColor4B>("orange-color");
        auto orangeWidth = jasmine::setting::get<float>("orange-width");
        auto orangeSnap = jasmine::setting::get<bool>("snap-orange");
        auto yellowColor = jasmine::setting::get<ccColor4B>("yellow-color");
        auto yellowWidth = jasmine::setting::get<float>("yellow-width");
        auto yellowSnap = jasmine::setting::get<bool>("snap-yellow");
        auto greenColor = jasmine::setting::get<ccColor4B>("green-color");
        auto greenWidth = jasmine::setting::get<float>("green-width");
        auto greenSnap = jasmine::setting::get<bool>("snap-green");
        
        guidelines->setPropertiesForValue([
            orangeColor, orangeWidth, orangeSnap,
            yellowColor, yellowWidth, yellowSnap,
            greenColor, greenWidth, greenSnap
        ](good_grid::GradientColor& color, float& value, float& width) {
            auto colorA = color.getColorA();
            auto yellow = colorA == ccColor4B { 255, 255, 0, 255 };
            auto green = colorA == ccColor4B { 127, 255, 0, 255 };
            if (auto colorSetting = yellow ? yellowColor : green ? greenColor : orangeColor) {
                color = colorSetting->getValue();
            }
            if (auto widthSetting = yellow ? yellowWidth : green ? greenWidth : orangeWidth) {
                width = widthSetting->getValue();
            }
            if (auto snapSetting = yellow ? yellowSnap : green ? greenSnap : orangeSnap) {
                if (snapSetting->getValue()) SmartBPMTrigger::guidelines.push_back(value);
            }
        });

        auto bpmTriggers = editorLayer->m_drawGridLayer->getChildByType<good_grid::BPMTriggers>(0);

        auto bpmColor = jasmine::setting::get<ccColor4B>("beats-per-minute-color");
        auto bpmWidth = jasmine::setting::get<float>("beats-per-minute-width");
        auto bpmSnap = jasmine::setting::get<bool>("snap-bpm");
        auto bpbColor = jasmine::setting::get<ccColor4B>("beats-per-bar-color");
        auto bpbWidth = jasmine::setting::get<float>("beats-per-bar-width");
        auto bpbSnap = jasmine::setting::get<bool>("snap-bpb");

        bpmTriggers->setPropertiesForBeats([
            bpmColor, bpmWidth, bpmSnap,
            bpbColor, bpbWidth, bpbSnap
        ](good_grid::GradientColor& lineColor, AudioLineGuideGameObject* object, float& x, int beat, int bpb, float& lineWidth) {
            auto triggerData = static_cast<SBTTriggerData*>(object->getUserObject("trigger-data"_spr));
            if (triggerData && triggerData->m_disabled) return;

            auto editorLayer = SmartBPMTrigger::getGameManager()->m_levelEditorLayer;
            if (!editorLayer) return;

            auto drawGridLayer = editorLayer->m_drawGridLayer;
            auto initialTime = drawGridLayer->timeForPos(object->getPosition(), 0, 0, false, false, false, 0);
            float timeStep = 60.f / (object->m_beatsPerMinute * bpb);

            x = drawGridLayer->posForTime(initialTime + timeStep * beat).x;

            auto index = beat % bpb;

            if (triggerData && triggerData->m_changed && index < triggerData->m_colors.size()) {
                lineColor = triggerData->m_colors[index];
            }
            else if (auto colorSetting = index == 0 ? bpmColor : bpbColor) {
                lineColor = colorSetting->getValue();
            }

            if (triggerData && triggerData->m_changed && index < triggerData->m_widths.size()) {
                lineWidth = triggerData->m_widths[index];
            }
            else if (auto widthSetting = index == 0 ? bpmWidth : bpbWidth) {
                lineWidth = widthSetting->getValue();
            }
        });

        return true;
    }
};
