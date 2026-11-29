#include <Geode/GeneratedPredeclare.hpp>
#include <Geode/loader/Types.hpp>
#include <Geode/ui/Button.hpp>

namespace SmartBPMTrigger {
    extern std::vector<float> guidelines;
    extern geode::Hook* drawNodeHook;

    cocos2d::CCDirector* getDirector();
    cocos2d::CCSpriteFrameCache* getSpriteFrameCache();
    std::pair<cocos2d::CCTexture2D*, cocos2d::CCRect> getSquare();
    void switchToFrame(geode::Button* button, const char* frameName, float scale);
}
