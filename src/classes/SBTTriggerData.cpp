#include "SBTTriggerData.hpp"
#include <Geode/utils/string.hpp>
#include <Geode/utils/StringBuffer.hpp>
#include <jasmine/setting.hpp>
#include <matjson/std.hpp>

using namespace geode::prelude;

SBTTriggerData* SBTTriggerData::fromString(std::string_view str, int beats) {
    auto ret = new SBTTriggerData();
    ret->m_beats = beats;

    auto bpmColor = jasmine::setting::getValue<ccColor4B>("beats-per-minute-color");
    auto bpmWidth = jasmine::setting::getValue<float>("beats-per-minute-width");
    auto bpbColor = jasmine::setting::getValue<ccColor4B>("beats-per-bar-color");
    auto bpbWidth = jasmine::setting::getValue<float>("beats-per-bar-width");

    if (!str.empty()) {
        auto split = string::splitView(str, ",");

        auto hasChanged = false;
        for (auto it = split.begin(); it < split.end() - 1; it += 2) {
            auto& type = it[0];
            auto& value = it[1];

            if (type.size() != 1 || value.empty()) continue;

            switch (type[0]) {
                case '1': {
                    auto colors = string::splitView(value, "~");
                    for (int i = 0; i < beats && i < colors.size(); i++) {
                        auto& color = colors[i];
                        auto hexColor = numFromString<uint32_t>(color).unwrapOrDefault();
                        ret->m_colors.emplace_back((hexColor >> 24) & 255, (hexColor >> 16) & 255, (hexColor >> 8) & 255, hexColor & 255);
                    }
                    break;
                }
                case '2': {
                    auto widths = string::splitView(value, "~");
                    for (int i = 0; i < beats && i < widths.size(); i++) {
                        auto& width = widths[i];
                        auto widthValue = numFromString<float>(width).unwrapOrDefault();
                        ret->m_widths.push_back(widthValue);
                    }
                    break;
                }
                case '3': {
                    auto disabledValue = numFromString<uint32_t>(value).unwrapOrDefault();
                    ret->m_disabled = disabledValue > 0;
                    break;
                }
                case '4': {
                    hasChanged = true;
                    auto changedValue = numFromString<uint32_t>(value).unwrapOrDefault();
                    ret->m_changed = changedValue > 0;
                    break;
                }
            }
        }

        if (!hasChanged) {
            for (int i = 0; i < ret->m_colors.size(); i++) {
                if (i == 0 && ret->m_colors[i] != bpmColor) {
                    ret->m_changed = true;
                    break;
                }
                else if (i != 0 && ret->m_colors[i] != bpbColor) {
                    ret->m_changed = true;
                    break;
                }
            }

            if (!ret->m_changed) {
                for (int i = 0; i < ret->m_widths.size(); i++) {
                    if (i == 0 && ret->m_widths[i] != bpmWidth) {
                        ret->m_changed = true;
                        break;
                    }
                    else if (i != 0 && ret->m_widths[i] != bpbWidth) {
                        ret->m_changed = true;
                        break;
                    }
                }
            }
        }
    }

    if (ret->m_colors.size() < beats) {
        for (int i = ret->m_colors.size(); i < beats; i++) {
            ret->m_colors.push_back(i == 0 ? bpmColor : bpbColor);
        }
    }

    if (ret->m_widths.size() < beats) {
        for (int i = ret->m_widths.size(); i < beats; i++) {
            ret->m_widths.push_back(i == 0 ? bpmWidth : bpbWidth);
        }
    }

    ret->autorelease();
    return ret;
}

SBTTriggerData* SBTTriggerData::fromJson(const matjson::Value& json, int beats) {
    auto ret = new SBTTriggerData();
    ret->m_beats = beats;

    auto bpmColor = jasmine::setting::getValue<ccColor4B>("beats-per-minute-color");
    auto bpmWidth = jasmine::setting::getValue<float>("beats-per-minute-width");
    auto bpbColor = jasmine::setting::getValue<ccColor4B>("beats-per-bar-color");
    auto bpbWidth = jasmine::setting::getValue<float>("beats-per-bar-width");

    auto hasChanged = false;

    if (auto colorsRes = json.get<std::vector<ccColor4B>>("colors")) {
        auto& colors = colorsRes.unwrap();
        for (int i = 0; i < beats && i < colors.size(); i++) {
            ret->m_colors.emplace_back(colors[i]);
        }
    }

    if (auto widthsRes = json.get<std::vector<float>>("widths")) {
        auto& widths = widthsRes.unwrap();
        for (int i = 0; i < beats && i < widths.size(); i++) {
            ret->m_widths.push_back(widths[i]);
        }
    }

    if (auto disabledRes = json.get<bool>("disabled")) {
        ret->m_disabled = disabledRes.unwrap();
    }

    if (auto changedRes = json.get<bool>("changed")) {
        hasChanged = true;
        ret->m_changed = changedRes.unwrap();
    }

    if (!hasChanged) {
        for (int i = 0; i < ret->m_colors.size(); i++) {
            if (i == 0 && ret->m_colors[i] != bpmColor) {
                ret->m_changed = true;
                break;
            }
            else if (i != 0 && ret->m_colors[i] != bpbColor) {
                ret->m_changed = true;
                break;
            }
        }

        if (!ret->m_changed) {
            for (int i = 0; i < ret->m_widths.size(); i++) {
                if (i == 0 && ret->m_widths[i] != bpmWidth) {
                    ret->m_changed = true;
                    break;
                }
                else if (i != 0 && ret->m_widths[i] != bpbWidth) {
                    ret->m_changed = true;
                    break;
                }
            }
        }
    }

    if (ret->m_colors.size() < beats) {
        for (int i = ret->m_colors.size(); i < beats; i++) {
            ret->m_colors.push_back(i == 0 ? bpmColor : bpbColor);
        }
    }

    if (ret->m_widths.size() < beats) {
        for (int i = ret->m_widths.size(); i < beats; i++) {
            ret->m_widths.push_back(i == 0 ? bpmWidth : bpbWidth);
        }
    }

    ret->autorelease();
    return ret;
}

matjson::Value SBTTriggerData::toJson() {
    matjson::Value ret;

    if (!m_colors.empty()) ret.set("colors", m_colors);
    if (!m_widths.empty()) ret.set("widths", m_widths);
    if (m_disabled) ret.set("disabled", true);
    if (m_changed) ret.set("changed", true);

    return ret;
}
