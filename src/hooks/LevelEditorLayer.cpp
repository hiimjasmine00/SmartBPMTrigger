#include "../classes/SBTTriggerData.hpp"
#include <Geode/binding/AudioLineGuideGameObject.hpp>
#include <Geode/binding/DrawGridLayer.hpp>
#include <Geode/modify/LevelEditorLayer.hpp>
#include <alphalaneous.level-storage-api/LevelStorageAPI.hpp>
#include <Geode/utils/base64.hpp>
#include <jasmine/hook.hpp>

using namespace alpha;
using namespace geode::prelude;

class $modify(SBTLevelEditorLayer, LevelEditorLayer) {
    static void onModify(ModifyBase<ModifyDerive<SBTLevelEditorLayer, LevelEditorLayer>>& self) {
        jasmine::hook::modify(self.m_hooks, "enabled");
        (void)self.setHookPriorityBeforePre("LevelEditorLayer::saveLevel", "alphalaneous.level-storage-api");
    }

    void createObjectsFromSetup(std::string& gdSetup) {
        std::vector<matjson::Value> jsonArray;
        std::string decodedText;

        auto& saveContainer = level_storage::getSaveContainer(this);
        if (saveContainer.contains("trigger-data")) {
            if (auto arrayRes = saveContainer.get<std::vector<matjson::Value>>("trigger-data")) jsonArray = std::move(arrayRes).unwrap();
        }
        else {
            std::string_view setup = gdSetup;

            auto textObject = setup.find(";1,914,2,-9000,3,-1590,");
            if (textObject != std::string_view::npos) {
                auto nextSemicolon = setup.find(';', textObject + 1);
                if (nextSemicolon == std::string_view::npos) nextSemicolon = setup.size();
                auto beforeNextSemicolon = setup.substr(0, nextSemicolon);
                auto base64Text = beforeNextSemicolon.find("31,", textObject + 1);
                if (base64Text != std::string_view::npos) {
                    auto nextComma = beforeNextSemicolon.find(',', base64Text + 3);
                    if (nextComma == std::string_view::npos) nextComma = nextSemicolon;
                    if (auto str = base64::decodeString(setup.substr(base64Text + 3, nextComma - base64Text - 3))) {
                        decodedText = std::move(str).unwrap();
                    }
                }
            }
        }

        LevelEditorLayer::createObjectsFromSetup(gdSetup);

        auto& audioLineObjects = m_drawGridLayer->m_audioLineObjects;
        if (audioLineObjects.empty() || (decodedText.empty() && jsonArray.empty())) return;

        std::vector<AudioLineGuideGameObject*> objects;
        for (auto& [id, object] : audioLineObjects) {
            objects.insert(std::ranges::upper_bound(objects, object, [](AudioLineGuideGameObject* a, AudioLineGuideGameObject* b) {
                return a->m_uniqueID < b->m_uniqueID;
            }), object);
        }

        if (!jsonArray.empty()) {
            for (int i = 0; i < objects.size() && i < jsonArray.size(); i++) {
                auto object = objects[i];
                object->setUserObject("trigger-data"_spr, SBTTriggerData::fromJson(jsonArray[i], object->m_beatsPerBar));
            }
        }
        else if (!decodedText.empty()) {
            auto splitData = string::splitView(decodedText, ";");
            for (int i = 0; i < objects.size() && i < splitData.size(); i++) {
                auto object = objects[i];
                object->setUserObject("trigger-data"_spr, SBTTriggerData::fromString(splitData[i], object->m_beatsPerBar));
            }
        }
    }

    void addSpecial(GameObject* object) {
        LevelEditorLayer::addSpecial(object);

        if (object->m_objectID == 3642 && !object->getUserObject("trigger-data"_spr)) {
            object->setUserObject("trigger-data"_spr, SBTTriggerData::fromJson({}, static_cast<AudioLineGuideGameObject*>(object)->m_beatsPerBar));
        }
    }

    void removeSpecial(GameObject* object) {
        LevelEditorLayer::removeSpecial(object);

        // This hook fixes a bug where the object is not removed from the grid layer when deleted.
        // In the vanilla game, it is removed by the unique ID, which is not the same when the object is deleted by the "Undo" or "Redo" buttons.
        // This bug is very dangerous, because it can cause a crash when the game tries to access the object that has been deleted.

        if (object->m_objectID == 3642) {
            auto& audioLineObjects = m_drawGridLayer->m_audioLineObjects;
            for (auto it = audioLineObjects.begin(); it != audioLineObjects.end(); ++it) {
                if (it->second == object) {
                    audioLineObjects.erase(it);
                    break;
                }
            }
        }
    }

    bool saveLevel() {
        if (auto saveObject = objectAtPosition({ -9000.0f, -1500.0f })) {
            if (saveObject->m_objectID == 914) removeObject(saveObject, true);
        }

        auto& audioLineObjects = m_drawGridLayer->m_audioLineObjects;
        if (audioLineObjects.empty()) return LevelEditorLayer::saveLevel();

        std::vector<AudioLineGuideGameObject*> objects;
        for (auto& [id, object] : audioLineObjects) {
            objects.insert(std::ranges::upper_bound(objects, object, [](AudioLineGuideGameObject* a, AudioLineGuideGameObject* b) {
                return a->m_uniqueID < b->m_uniqueID;
            }), object);
        }

        auto jsonArray = matjson::Value::array();
        for (auto object : objects) {
            if (auto triggerData = static_cast<SBTTriggerData*>(object->getUserObject("trigger-data"_spr))) {
                jsonArray.push(triggerData->toJson());
            }
        }

        level_storage::setSavedValue(this, "trigger-data", jsonArray);

        return LevelEditorLayer::saveLevel();
    }
};
