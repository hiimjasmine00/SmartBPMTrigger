#include <ccTypes.h>
#include <matjson.hpp>

class SBTTriggerData : public cocos2d::CCObject {
public:
    std::vector<cocos2d::ccColor4B> m_colors;
    std::vector<float> m_widths;
    bool m_disabled;
    bool m_changed;
    int m_beats;

    static SBTTriggerData* fromString(std::string_view str, int beats);
    static SBTTriggerData* fromJson(const matjson::Value& json, int beats);

    matjson::Value toJson();
};
