#include "../SmartBPMTrigger.hpp"
#include "../classes/SBTTriggerData.hpp"
#include <alphalaneous.good_grid/API.hpp>
#include <alphalaneous.good_grid/DrawLayers/BPMTriggers.hpp>
#include <alphalaneous.good_grid/DrawLayers/Guidelines.hpp>
#include <Geode/binding/AudioLineGuideGameObject.hpp>
#include <Geode/utils/cocos.hpp>
#include <Geode/binding/GameManager.hpp>
#include <Geode/binding/LevelEditorLayer.hpp>
#include <Geode/binding/LevelSettingsObject.hpp>
#include <Geode/modify/DrawGridLayer.hpp>
#include <jasmine/hook.hpp>
#include <jasmine/setting.hpp>

using namespace alpha;
using namespace geode::prelude;

std::unordered_map<int, bool> audioLineObjects;

class $modify(SBTDrawGridLayer, DrawGridLayer) {
    static void onModify(ModifyBase<ModifyDerive<SBTDrawGridLayer, DrawGridLayer>>& self) {
        (void)self.setHookPriorityAfterPost("DrawGridLayer::create", "alphalaneous.good_grid");
        jasmine::hook::modify(self.m_hooks, "enabled");
    }

    static DrawGridLayer* create(CCNode* parentLayer, LevelEditorLayer* editorLayer) {
        auto layer = DrawGridLayer::create(parentLayer, editorLayer);
        if (!layer) return nullptr;

        if (auto guidelines = static_cast<grid::Guidelines*>(layer->getChildByID("alphalaneous.good_grid/guidelines"))) {
            auto orangeColor = jasmine::setting::get<ccColor4B>("orange-color");
            auto orangeWidth = jasmine::setting::get<float>("orange-width");
            auto orangeSnap = jasmine::setting::get<bool>("snap-orange");
            auto yellowColor = jasmine::setting::get<ccColor4B>("yellow-color");
            auto yellowWidth = jasmine::setting::get<float>("yellow-width");
            auto yellowSnap = jasmine::setting::get<bool>("snap-yellow");
            auto greenColor = jasmine::setting::get<ccColor4B>("green-color");
            auto greenWidth = jasmine::setting::get<float>("green-width");
            auto greenSnap = jasmine::setting::get<bool>("snap-green");
            guidelines->setPropertiesForValue("guidelines"_spr, [
                orangeColor, orangeWidth, orangeSnap,
                yellowColor, yellowWidth, yellowSnap,
                greenColor, greenWidth, greenSnap
            ](grid::Color& color, float& value, float& width) {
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
        }

        if (auto triggers = static_cast<grid::BPMTriggers*>(layer->getChildByID("alphalaneous.good_grid/bpm-triggers"))) {
            auto bpmColor = jasmine::setting::get<ccColor4B>("beats-per-minute-color");
            auto bpmWidth = jasmine::setting::get<float>("beats-per-minute-width");
            auto bpmSnap = jasmine::setting::get<bool>("snap-bpm");
            auto bpbColor = jasmine::setting::get<ccColor4B>("beats-per-bar-color");
            auto bpbWidth = jasmine::setting::get<float>("beats-per-bar-width");
            auto bpbSnap = jasmine::setting::get<bool>("snap-bpb");
            triggers->setPropertiesForBeats("bpm-triggers"_spr, [
                bpmColor, bpmWidth, bpmSnap,
                bpbColor, bpbWidth, bpbSnap,
                triggers, editorLayer
            ](grid::Color& lineColor, AudioLineGuideGameObject* object, float&, int, int bpb, float& lineWidth) {
                if (auto found = audioLineObjects.find(object->m_uniqueID); found != audioLineObjects.end()) {
                    if (!found->second) {
                        lineColor = { 0, 0, 0, 0 };
                        lineWidth = 0.0f;
                    }
                    return;
                }

                auto triggerData = static_cast<SBTTriggerData*>(object->getUserObject("trigger-data"_spr));
                auto disabled = triggerData && triggerData->m_disabled;
                audioLineObjects.emplace(object->m_uniqueID, disabled);
                if (disabled) return;

                lineColor = { 0, 0, 0, 0 };
                lineWidth = 0.0f;

                auto objectLayer = editorLayer->m_objectLayer;
                auto objectScale = objectLayer->getScale();
                auto cameraPos = -objectLayer->getPosition() / objectScale;
                auto rad = CC_DEGREES_TO_RADIANS(editorLayer->m_gameState.m_cameraAngle);
                auto sine = std::sin(rad);
                auto cosine = std::cos(rad);
                auto scaledWin = SmartBPMTrigger::getDirector()->getWinSize() / objectScale;
                auto width = scaledWin.width * std::abs(cosine) + scaledWin.height * std::abs(sine);
                auto height = scaledWin.width * std::abs(sine) + scaledWin.height * std::abs(cosine);
                auto [minX, minY] = grid::getGridBoundsOrigin();
                auto [maxX, maxY] = grid::getGridBoundsSize();
                auto left = std::max(cameraPos.x, minX);
                auto right = std::min(cameraPos.x + width, maxX);
                auto top = std::max(cameraPos.y, minY);
                auto bottom = std::min(cameraPos.y + height, (editorLayer->m_levelSettings->m_dynamicLevelHeight ? maxY : grid::DrawGridBase::MaxHeight));

                auto drawGridLayer = editorLayer->m_drawGridLayer;
                auto initialTime = drawGridLayer->timeForPos(object->getPosition(), 0, 0, false, false, false, 0);
                auto finalTime = initialTime + object->m_duration;
                auto timeInterval = 60.0f / (object->m_beatsPerMinute * bpb);

                auto beats = 0;
                for (auto time = initialTime; time < finalTime; time += timeInterval, beats++) {
                    auto pos = drawGridLayer->posForTime(time).x;
                    auto index = beats % bpb;
                    if (auto snapSetting = index == 0 ? bpmSnap : bpbSnap) {
                        if (snapSetting->getValue()) SmartBPMTrigger::guidelines.push_back(pos);
                    }

                    if (pos < left || pos > right) continue;

                    ccColor4B color = { 0, 0, 0, 0 };
                    if (triggerData && triggerData->m_changed && index < triggerData->m_colors.size()) {
                        color = triggerData->m_colors[index];
                    }
                    else if (auto colorSetting = index == 0 ? bpmColor : bpbColor) {
                        color = colorSetting->getValue();
                    }

                    auto width = 0.0f;
                    if (triggerData && triggerData->m_changed && index < triggerData->m_widths.size()) {
                        width = triggerData->m_widths[index];
                    }
                    else if (auto widthSetting = index == 0 ? bpmWidth : bpbWidth) {
                        width = widthSetting->getValue();
                    }

                    triggers->drawLine({ pos, top }, { pos, bottom }, color, width);
                }
            });
        }

        return layer;
    }

    void draw() override {
        SmartBPMTrigger::guidelines.clear();
        DrawGridLayer::draw();
        audioLineObjects.clear();
    }
};
