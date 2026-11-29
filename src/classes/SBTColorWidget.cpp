#include "SBTColorWidget.hpp"
#include "../SmartBPMTrigger.hpp"
#include <Geode/cocos/draw_nodes/CCDrawNode.h>
#include <Geode/cocos/extensions/GUI/CCControlExtension/CCControlColourPicker.h>
#include <Geode/loader/Mod.hpp>
#include <jasmine/hook.hpp>

using namespace geode::prelude;

SBTColorWidget* SBTColorWidget::create(const ccColor4B& color, float width, Function<void(const ccColor4B&, float)> callback) {
    auto ret = new SBTColorWidget();
    if (ret->init(color, width, std::move(callback))) {
        ret->autorelease();
        return ret;
    }
    delete ret;
    return nullptr;
}

bool SBTColorWidget::init(const ccColor4B& color, float width, Function<void(const ccColor4B&, float)> callback) {
    if (!CCLayer::init()) return false;

    setID("SBTColorWidget");
    setContentSize({ 230.0f, 290.0f });
    ignoreAnchorPointForPosition(false);

    m_color = color;
    m_width = width;
    m_callback = std::move(callback);
    m_initialized = false;

    m_colorPicker = CCControlColourPicker::colourPicker();
    m_colorPicker->setPosition({ 100.0f, 205.0f - Loader::get()->isModLoaded("flow.betterpicker") * 10.0f });
    m_colorPicker->setScale(0.8f);
    m_colorPicker->setColorValue({ m_color.r, m_color.g, m_color.b });
    m_colorPicker->setDelegate(this);
    m_colorPicker->setID("color-picker");
    addChild(m_colorPicker);

    for (auto child : CCArrayExt<CCNode*>(m_colorPicker->getChildren())) {
        if (!child->isVisible()) continue;
        if (exact_cast<CCSpriteBatchNode*>(child)) {
            m_opacityNodes.reserve(m_opacityNodes.size() + child->getChildrenCount());
            for (auto grandchild : CCArrayExt<CCNodeRGBA*>(child->getChildren())) {
                m_opacityNodes.push_back(grandchild);
            }
        }
        else if (auto opacityChild = typeinfo_cast<CCNodeRGBA*>(child)) {
            m_opacityNodes.push_back(opacityChild);
            for (auto grandchild : CCArrayExt<CCNode*>(child->getChildren())) {
                if (auto opacityGrandchild = typeinfo_cast<CCNodeRGBA*>(grandchild)) {
                    m_opacityNodes.push_back(opacityGrandchild);
                }
            }
        }
        else if (exact_cast<CCLabelBMFont*>(child) || exact_cast<CCMenu*>(child) || exact_cast<TextInput*>(child)) {
            child->setVisible(false);
        }
    }

    m_redLabel = CCLabelBMFont::create("R", "goldFont.fnt");
    m_redLabel->setPosition({ 35.0f, 145.0f });
    m_redLabel->setScale(0.6f);
    m_redLabel->setID("red-label");
    addChild(m_redLabel);

    m_greenLabel = CCLabelBMFont::create("G", "goldFont.fnt");
    m_greenLabel->setPosition({ 150.0f, 145.0f });
    m_greenLabel->setScale(0.6f);
    m_greenLabel->setID("green-label");
    addChild(m_greenLabel);

    m_blueLabel = CCLabelBMFont::create("B", "goldFont.fnt");
    m_blueLabel->setPosition({ 35.0f, 95.0f });
    m_blueLabel->setScale(0.6f);
    m_blueLabel->setID("blue-label");
    addChild(m_blueLabel);

    m_alphaLabel = CCLabelBMFont::create("A", "goldFont.fnt");
    m_alphaLabel->setPosition({ 150.0f, 95.0f });
    m_alphaLabel->setScale(0.6f);
    m_alphaLabel->setID("alpha-label");
    addChild(m_alphaLabel);

    m_widthLabel = CCLabelBMFont::create("Width", "goldFont.fnt");
    m_widthLabel->setPosition({ 90.0f, 45.0f });
    m_widthLabel->setScale(0.6f);
    m_widthLabel->setID("width-label");
    addChild(m_widthLabel);

    m_redInput = TextInput::create(60.0f, "Num");
    m_redInput->setPosition({ 65.0f, 145.0f });
    m_redInput->setScale(0.7f);
    m_redInput->setFilter("0123456789");
    m_redInput->setMaxCharCount(3);
    m_redInput->setString(fmt::to_string(m_color.r));
    m_redInput->setCallback([this](const std::string& str) {
        if (auto num = numFromString<uint8_t>(str)) {
            m_color.r = num.unwrap();
        }
        updateRed(false, true, false);
    });
    m_redInput->setID("red-input");
    addChild(m_redInput);

    m_greenInput = TextInput::create(60.0f, "Num");
    m_greenInput->setPosition({ 180.0f, 145.0f });
    m_greenInput->setScale(0.7f);
    m_greenInput->setFilter("0123456789");
    m_greenInput->setMaxCharCount(3);
    m_greenInput->setString(fmt::to_string(m_color.g));
    m_greenInput->setCallback([this](const std::string& str) {
        if (auto num = numFromString<uint8_t>(str)) {
            m_color.g = num.unwrap();
        }
        updateGreen(false, true, false);
    });
    m_greenInput->setID("green-input");
    addChild(m_greenInput);

    m_blueInput = TextInput::create(60.0f, "Num");
    m_blueInput->setPosition({ 65.0f, 95.0f });
    m_blueInput->setScale(0.7f);
    m_blueInput->setFilter("0123456789");
    m_blueInput->setMaxCharCount(3);
    m_blueInput->setString(fmt::to_string(m_color.b));
    m_blueInput->setCallback([this](const std::string& str) {
        if (auto num = numFromString<uint8_t>(str)) {
            m_color.b = num.unwrap();
        }
        updateBlue(false, true, false);
    });
    m_blueInput->setID("blue-input");
    addChild(m_blueInput);

    m_alphaInput = TextInput::create(60.0f, "Num");
    m_alphaInput->setPosition({ 180.0f, 95.0f });
    m_alphaInput->setScale(0.7f);
    m_alphaInput->setFilter("0123456789");
    m_alphaInput->setMaxCharCount(3);
    m_alphaInput->setString(fmt::to_string(m_color.a));
    m_alphaInput->setCallback([this](const std::string& str) {
        if (auto num = numFromString<uint8_t>(str)) {
            m_color.a = num.unwrap();
        }
        updateAlpha(false, true, false);
    });
    m_alphaInput->setID("alpha-input");
    addChild(m_alphaInput);

    m_widthInput = TextInput::create(60.0f, "Num");
    m_widthInput->setPosition({ 140.0f, 45.0f });
    m_widthInput->setScale(0.8f);
    m_widthInput->setFilter(".0123456789");
    m_widthInput->setMaxCharCount(4);
    m_widthInput->setString(fmt::format("{:.02f}", m_width));
    m_widthInput->setCallback([this](const std::string& str) {
        if (auto num = numFromString<float>(str)) {
            m_width = num.unwrap();
        }
        m_width = std::clamp(m_width, 0.0f, 5.0f);
        updateWidth(false, true, false);
    });
    m_widthInput->setID("width-input");
    addChild(m_widthInput);

    m_redSlider = SliderNode::create([this](SliderNode* slider, float value) {
        m_color.r = roundf(value);
        updateRed(false, false, true);
    });
    m_redSlider->setPosition({ 57.5f, 125.0f });
    m_redSlider->setScale(0.5f);
    m_redSlider->getBar()->setVisible(false);
    m_redSlider->setMin(0.0f);
    m_redSlider->setMax(255.0f);
    m_redSlider->setValue(m_color.r);
    m_redSlider->setID("red-slider");
    addChild(m_redSlider);

    m_greenSlider = SliderNode::create([this](SliderNode* slider, float value) {
        m_color.g = roundf(value);
        updateGreen(false, false, true);
    });
    m_greenSlider->setPosition({ 172.5f, 125.0f });
    m_greenSlider->setScale(0.5f);
    m_greenSlider->getBar()->setVisible(false);
    m_greenSlider->setMin(0.0f);
    m_greenSlider->setMax(255.0f);
    m_greenSlider->setValue(m_color.g);
    m_greenSlider->setID("green-slider");
    addChild(m_greenSlider);

    m_blueSlider = SliderNode::create([this](SliderNode* slider, float value) {
        m_color.b = roundf(value);
        updateBlue(false, false, true);
    });
    m_blueSlider->setPosition({ 57.5f, 75.0f });
    m_blueSlider->setScale(0.5f);
    m_blueSlider->getBar()->setVisible(false);
    m_blueSlider->setMin(0.0f);
    m_blueSlider->setMax(255.0f);
    m_blueSlider->setValue(m_color.b);
    m_blueSlider->setID("blue-slider");
    addChild(m_blueSlider);

    m_alphaSlider = SliderNode::create([this](SliderNode* slider, float value) {
        m_color.a = roundf(value);
        updateAlpha(false, false, true);
    });
    m_alphaSlider->setPosition({ 172.5f, 75.0f });
    m_alphaSlider->setScale(0.5f);
    m_alphaSlider->getBar()->setVisible(false);
    m_alphaSlider->setMin(0.0f);
    m_alphaSlider->setMax(255.0f);
    m_alphaSlider->setValue(m_color.a);
    m_alphaSlider->setID("alpha-slider");
    addChild(m_alphaSlider);

    m_widthSlider = SliderNode::create([this](SliderNode* slider, float value) {
        m_width = value;
        updateWidth(false, false, true);
    });
    m_widthSlider->setPosition({ 115.0f, 20.0f });
    m_widthSlider->getBar()->setVisible(false);
    m_widthSlider->setMin(0.0f);
    m_widthSlider->setMax(5.0f);
    m_widthSlider->setValue(m_width);
    m_widthSlider->setID("width-slider");
    addChild(m_widthSlider);

    runAction(CCSequence::createWithTwoActions(CCDelayTime::create(0.0f),
        CCCallFunc::create(this, callfunc_selector(SBTColorWidget::hideSliderBackgrounds))));

    m_redNode = CCDrawNode::create();
    m_redNode->setPosition({ 2.5f, 1.0f });
    m_redNode->setID("red-node"_spr);
    m_redSlider->addChild(m_redNode, -1);

    m_greenNode = CCDrawNode::create();
    m_greenNode->setPosition({ 2.5f, 1.0f });
    m_greenNode->setID("green-node"_spr);
    m_greenSlider->addChild(m_greenNode, -1);

    m_blueNode = CCDrawNode::create();
    m_blueNode->setPosition({ 2.5f, 1.0f });
    m_blueNode->setID("blue-node"_spr);
    m_blueSlider->addChild(m_blueNode, -1);

    m_alphaNode = CCDrawNode::create();
    m_alphaNode->setPosition({ 2.5f, 1.0f });
    m_alphaNode->setID("alpha-node"_spr);
    m_alphaSlider->addChild(m_alphaNode, -1);

    m_widthSprite = CCSprite::create("sliderBar2.png");
    m_widthSprite->setPosition({ 2.0f, 1.0f });
    m_widthSprite->setAnchorPoint({ 0.0f, 0.0f });
    ccTexParams texParams = { GL_LINEAR, GL_LINEAR, GL_REPEAT, GL_REPEAT };
    m_widthSprite->getTexture()->setTexParameters(&texParams);
    auto widthGroove = m_widthSlider->getGroove();
    m_widthSprite->setTextureRect({ 0.0f, 0.0f, 196.0f, 8.0f });
    m_widthSprite->setID("width-sprite"_spr);
    m_widthSlider->addChild(m_widthSprite, -1);

    m_initialized = true;

    updateNodes(false, false, false, false);

    return true;
}

void SBTColorWidget::hideSliderBackgrounds() {
    m_redSlider->getBar()->setVisible(false);
    m_greenSlider->getBar()->setVisible(false);
    m_blueSlider->getBar()->setVisible(false);
    m_alphaSlider->getBar()->setVisible(false);
    m_widthSlider->getBar()->setVisible(false);
}

void SBTColorWidget::colorValueChanged(ccColor3B color) {
    if (m_disableDelegate) return;
    m_color.r = color.r;
    updateRed(true, false, false);
    m_color.g = color.g;
    updateGreen(true, false, false);
    m_color.b = color.b;
    updateBlue(true, false, false);
    if (m_callback) m_callback(m_color, m_width);
}

void SBTColorWidget::updatePicker() {
    m_disableDelegate = true;
    m_colorPicker->setColorValue({ m_color.r, m_color.g, m_color.b });
    m_disableDelegate = false;
}

void SBTColorWidget::updateRed(bool color, bool input, bool slider) {
    if (!color) updatePicker();
    if (!input) m_redInput->setString(fmt::to_string(m_color.r));
    if (!slider) m_redSlider->setValue(m_color.r);

    updateNodes(true, false, false, false);

    if (m_initialized && !color && m_callback) m_callback(m_color, m_width);
}

void SBTColorWidget::updateGreen(bool color, bool input, bool slider) {
    if (!color) updatePicker();
    if (!input) m_greenInput->setString(fmt::to_string(m_color.g));
    if (!slider) m_greenSlider->setValue(m_color.g);

    updateNodes(false, true, false, false);

    if (m_initialized && !color && m_callback) m_callback(m_color, m_width);
}

void SBTColorWidget::updateBlue(bool color, bool input, bool slider) {
    if (!color) updatePicker();
    if (!input) m_blueInput->setString(fmt::to_string(m_color.b));
    if (!slider) m_blueSlider->setValue(m_color.b);

    updateNodes(false, false, true, false);

    if (m_initialized && !color && m_callback) m_callback(m_color, m_width);
}

void SBTColorWidget::updateAlpha(bool values, bool input, bool slider) {
    if (!input) m_alphaInput->setString(fmt::to_string(m_color.a));
    if (!slider) m_alphaSlider->setValue(m_color.a);

    for (auto node : m_opacityNodes) {
        node->setOpacity(m_color.a);
    }

    updateNodes(false, false, false, true);

    if (m_initialized && !values && m_callback) m_callback(m_color, m_width);
}

void SBTColorWidget::updateWidth(bool values, bool input, bool slider) {
    if (!input) m_widthInput->setString(fmt::format("{:.02f}", m_width));
    if (!slider) m_widthSlider->setValue(m_width);

    if (m_initialized && !values && m_callback) m_callback(m_color, m_width);
}

void SBTColorWidget::updateNodes(bool red, bool green, bool blue, bool alpha) {
    if (!m_initialized) return;

    auto r = m_color.r / 255.0f;
    auto g = m_color.g / 255.0f;
    auto b = m_color.b / 255.0f;
    auto a = m_color.a / 255.0f;

    if (!red) {
        m_redNode->clear();
        for (float i = 0.5f; i < 195.0f; i++) {
            m_redNode->drawSegment({ i, 0.5f }, { i, 7.0f }, 1.0f, { a * i / 195.0f, a * g, a * b, a });
        }
    }

    if (!green) {
        m_greenNode->clear();
        for (float i = 0.5f; i < 195.0f; i++) {
            m_greenNode->drawSegment({ i, 0.5f }, { i, 7.0f }, 1.0f, { a * r, a * i / 195.0f, a * b, a });
        }
    }

    if (!blue) {
        m_blueNode->clear();
        for (float i = 0.5f; i < 195.0f; i++) {
            m_blueNode->drawSegment({ i, 0.5f }, { i, 7.0f }, 1.0f, { a * r, a * g, a * i / 195.0f, a });
        }
    }

    if (!alpha) {
        m_alphaNode->clear();
        for (float i = 0.5f; i < 195.0f; i++) {
            auto alpha = i < 0.5f ? 0 : i / 195.0f;
            m_alphaNode->drawSegment({ i, 0.5f }, { i, 7.0f }, 1.0f, { alpha * r, alpha * g, alpha * b, alpha });
        }
    }

    m_widthSprite->setColor({ m_color.r, m_color.g, m_color.b });
    m_widthSprite->setOpacity(m_color.a);
}

void SBTColorWidget::setValues(const ccColor4B& color, float width) {
    m_color = color;
    m_width = width;

    updatePicker();
    updateRed(true, false, false);
    updateGreen(true, false, false);
    updateBlue(true, false, false);
    updateAlpha(true, false, false);
    updateWidth(true, false, false);

    if (m_callback) m_callback(m_color, m_width);
}

void prepareNode(CCNodeRGBA* node, uint8_t alpha, bool show) {
    if (show) node->setOpacity(0);
    node->stopAllActions();
    node->runAction(CCFadeTo::create(0.2f, alpha));
}

void prepareNode(CCLabelBMFont* node, uint8_t alpha, bool show) {
    if (show) node->setOpacity(0);
    node->stopAllActions();
    node->runAction(CCFadeTo::create(0.2f, alpha));
}

void prepareNode(Label* node, uint8_t alpha, bool show) {
    if (show) node->setOpacity(0);
    node->stopAllActions();
    node->runAction(CCFadeTo::create(0.2f, alpha));
}

void prepareTextInput(TextInput* input, uint8_t alpha, bool show) {
    prepareNode(input->getBGSprite(), alpha * 0.353f, show);
    prepareNode(input->getContentLabel(), alpha, show);
    if (show) {
        input->stopAllActions();
        input->runAction(CCSequence::createWithTwoActions(CCDelayTime::create(0.2f), CallFuncExt::create([input] {
            input->setEnabled(true);
        })));
    }
}

void prepareSlider(SliderNode* slider, uint8_t alpha, bool show) {
    prepareNode(slider->getGroove(), alpha, show);
    prepareNode(slider->getThumb(), alpha, show);
    if (show) {
        slider->stopAllActions();
        slider->runAction(CCSequence::createWithTwoActions(CCDelayTime::create(0.2f), CallFuncExt::create([slider] {
            slider->setEnabled(true);
        })));
    }
}

void SBTColorWidget::prepareActions(bool show) {
    if (show) {
        m_colorPicker->stopAllActions();
        m_colorPicker->runAction(CCSequence::createWithTwoActions(CCDelayTime::create(0.2f), CallFuncExt::create([this, show] {
            m_colorPicker->setEnabled(true);
        })));
    }
    uint8_t alpha = show ? m_color.a : 0;
    for (auto node : m_opacityNodes) {
        prepareNode(node, alpha, show);
    }
    if (show) alpha = 255;
    prepareNode(m_redLabel, alpha, show);
    prepareNode(m_greenLabel, alpha, show);
    prepareNode(m_blueLabel, alpha, show);
    prepareNode(m_alphaLabel, alpha, show);
    prepareNode(m_widthLabel, alpha, show);
    prepareTextInput(m_redInput, alpha, show);
    prepareTextInput(m_greenInput, alpha, show);
    prepareTextInput(m_blueInput, alpha, show);
    prepareTextInput(m_alphaInput, alpha, show);
    prepareTextInput(m_widthInput, alpha, show);
    prepareNode(m_redNode, alpha, show);
    prepareNode(m_greenNode, alpha, show);
    prepareNode(m_blueNode, alpha, show);
    prepareNode(m_alphaNode, alpha, show);
    prepareNode(m_widthSprite, alpha, show);
    prepareSlider(m_redSlider, alpha, show);
    prepareSlider(m_greenSlider, alpha, show);
    prepareSlider(m_blueSlider, alpha, show);
    prepareSlider(m_alphaSlider, alpha, show);
    prepareSlider(m_widthSlider, alpha, show);
    if (!show) {
        m_colorPicker->setEnabled(false);
        m_redInput->unfocus();
        m_redInput->setEnabled(false);
        m_redSlider->setEnabled(false);
        m_greenInput->unfocus();
        m_greenInput->setEnabled(false);
        m_greenSlider->setEnabled(false);
        m_blueInput->unfocus();
        m_blueInput->setEnabled(false);
        m_blueSlider->setEnabled(false);
        m_alphaInput->unfocus();
        m_alphaInput->setEnabled(false);
        m_alphaSlider->setEnabled(false);
        m_widthInput->unfocus();
        m_widthInput->setEnabled(false);
        m_widthSlider->setEnabled(false);
        stopAllActions();
        runAction(CCSequence::createWithTwoActions(CCDelayTime::create(0.2f), CCRemoveSelf::create()));
    }
}

void SBTColorWidget::onEnter() {
    CCLayer::onEnter();
    jasmine::hook::toggle(SmartBPMTrigger::drawNodeHook, true);
}

void SBTColorWidget::onExit() {
    CCLayer::onExit();
    jasmine::hook::toggle(SmartBPMTrigger::drawNodeHook, false);
}
