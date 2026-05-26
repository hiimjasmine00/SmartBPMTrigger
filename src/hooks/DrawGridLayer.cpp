#include "../SmartBPMTrigger.hpp"
#include <Geode/utils/cocos.hpp>
#include <Geode/modify/DrawGridLayer.hpp>
#include <jasmine/hook.hpp>

using namespace geode::prelude;

class $modify(SBTDrawGridLayer, DrawGridLayer) {
    static void onModify(ModifyBase<ModifyDerive<SBTDrawGridLayer, DrawGridLayer>>& self) {
        jasmine::hook::modify(self.m_hooks, "DrawGridLayer::draw", "enabled");
    }

    void draw() override {
        SmartBPMTrigger::guidelines.clear();
        DrawGridLayer::draw();
    }
};