#include <Geode/Geode.hpp>
#include <Geode/modify/EditorPauseLayer.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/TextInput.hpp>
#include <cmath>

using namespace geode::prelude;

class SpikeBuffPopup : public geode::Popup {
protected:
    int m_selectedSpikeID = 8; // 8 = Large, 39 = Medium, 103 = Small
    TextInput* m_offsetInput = nullptr;
    CCMenuItemSpriteExtra* m_btnLarge = nullptr;
    CCMenuItemSpriteExtra* m_btnMed = nullptr;
    CCMenuItemSpriteExtra* m_btnSmall = nullptr;

    void updateButtonColors() {
        auto setBtnColor = [](CCMenuItemSpriteExtra* btn, bool active) {
            if (!btn) return;
            if (auto spr = typeinfo_cast<ButtonSprite*>(btn->getNormalImage())) {
                spr->updateBGImage(active ? "GJ_button_01.png" : "GJ_button_04.png");
            }
        };
        setBtnColor(m_btnLarge, m_selectedSpikeID == 8);
        setBtnColor(m_btnMed, m_selectedSpikeID == 39);
        setBtnColor(m_btnSmall, m_selectedSpikeID == 103);
    }

    bool init() override {
        if (!Popup::init(340.f, 275.f)) return false;

        this->setTitle("Spike Buff Helper");

        auto winSize = m_mainLayer->getContentSize();

        // Step 1: Select spike size
        auto selectLabel = CCLabelBMFont::create("1. Select Spike Size:", "goldFont.fnt");
        selectLabel->setScale(0.55f);
        selectLabel->setPosition({winSize.width / 2, winSize.height - 55.f});
        m_mainLayer->addChild(selectLabel);

        auto typeMenu = CCMenu::create();
        typeMenu->setPosition({winSize.width / 2, winSize.height - 90.f});
        typeMenu->setLayout(RowLayout::create()->setGap(10.f));

        auto sprSmall = ButtonSprite::create("Small", "goldFont.fnt", "GJ_button_04.png", 0.7f);
        m_btnSmall = CCMenuItemSpriteExtra::create(sprSmall, this, menu_selector(SpikeBuffPopup::onSelectSmall));
        typeMenu->addChild(m_btnSmall);

        auto sprMed = ButtonSprite::create("Medium", "goldFont.fnt", "GJ_button_04.png", 0.7f);
        m_btnMed = CCMenuItemSpriteExtra::create(sprMed, this, menu_selector(SpikeBuffPopup::onSelectMed));
        typeMenu->addChild(m_btnMed);

        auto sprLarge = ButtonSprite::create("Large", "goldFont.fnt", "GJ_button_01.png", 0.7f);
        m_btnLarge = CCMenuItemSpriteExtra::create(sprLarge, this, menu_selector(SpikeBuffPopup::onSelectLarge));
        typeMenu->addChild(m_btnLarge);

        typeMenu->updateLayout();
        m_mainLayer->addChild(typeMenu);

        // Step 2: Offset input
        auto offsetLabel = CCLabelBMFont::create("2. Offset in Units (30 = 1 block):", "goldFont.fnt");
        offsetLabel->setScale(0.55f);
        offsetLabel->setPosition({winSize.width / 2, winSize.height - 130.f});
        m_mainLayer->addChild(offsetLabel);

        m_offsetInput = TextInput::create(120.f, "Units", "bigFont.fnt");
        m_offsetInput->setFilter("0123456789.-");
        m_offsetInput->setString("21");
        m_offsetInput->setPosition({winSize.width / 2, winSize.height - 162.f});
        m_mainLayer->addChild(m_offsetInput);

        // Quick presets row
        auto presetMenu = CCMenu::create();
        presetMenu->setPosition({winSize.width / 2, winSize.height - 202.f});
        presetMenu->setLayout(RowLayout::create()->setGap(10.f));

        auto sprTight = ButtonSprite::create("Tight", "goldFont.fnt", "GJ_button_05.png", 0.65f);
        auto btnTight = CCMenuItemSpriteExtra::create(sprTight, this, menu_selector(SpikeBuffPopup::onPresetTight));
        presetMenu->addChild(btnTight);

        auto sprSpaced = ButtonSprite::create("Spaced (30)", "goldFont.fnt", "GJ_button_05.png", 0.65f);
        auto btnSpaced = CCMenuItemSpriteExtra::create(sprSpaced, this, menu_selector(SpikeBuffPopup::onPresetSpaced));
        presetMenu->addChild(btnSpaced);

        presetMenu->updateLayout();
        m_mainLayer->addChild(presetMenu);

        // Apply button
        auto applySpr = ButtonSprite::create("Add Spike", "goldFont.fnt", "GJ_button_01.png", 0.85f);
        auto applyBtn = CCMenuItemSpriteExtra::create(applySpr, this, menu_selector(SpikeBuffPopup::onApply));
        auto applyMenu = CCMenu::createWithItem(applyBtn);
        applyMenu->setPosition({winSize.width / 2, 35.f});
        m_mainLayer->addChild(applyMenu);

        return true;
    }

    void onSelectSmall(CCObject*) { m_selectedSpikeID = 103; updateButtonColors(); }
    void onSelectMed(CCObject*)   { m_selectedSpikeID = 39;  updateButtonColors(); }
    void onSelectLarge(CCObject*) { m_selectedSpikeID = 8;   updateButtonColors(); }

    void onPresetTight(CCObject*) {
        if (m_selectedSpikeID == 103) m_offsetInput->setString("14");
        else if (m_selectedSpikeID == 39) m_offsetInput->setString("17");
        else m_offsetInput->setString("21");
    }

    void onPresetSpaced(CCObject*) {
        m_offsetInput->setString("30");
    }

    void onApply(CCObject*) {
        auto editor = LevelEditorLayer::get();
        if (!editor || !editor->m_editorUI) return;

        auto selected = editor->m_editorUI->getSelectedObjects();
        if (!selected || selected->count() == 0) {
            FLAlertLayer::create("Error", "Select at least one object in the editor first!", "OK")->show();
            return;
        }

        float offset = 0.f;
        try {
            offset = std::stof(m_offsetInput->getString());
        } catch (...) {
            FLAlertLayer::create("Error", "Enter a valid number of units!", "OK")->show();
            return;
        }

        auto newObjects = CCArray::create();

        for (auto obj : CCArrayExt<GameObject*>(selected)) {
            float rot = obj->getRotation();
            float rad = -rot * (M_PI / 180.f);
            float dx = std::cos(rad) * offset;
            float dy = std::sin(rad) * offset;

            CCPoint newPos = { obj->getPositionX() + dx, obj->getPositionY() + dy };

            if (auto created = editor->m_editorUI->createObject(m_selectedSpikeID, newPos)) {
                created->setRotation(rot);
                created->m_editorLayer = obj->m_editorLayer;
                created->m_editorLayer2 = obj->m_editorLayer2;
                newObjects->addObject(created);
            }
        }

        if (newObjects->count() > 0) {
            editor->m_editorUI->deselectAll();
            editor->m_editorUI->selectObjects(newObjects, true);
            editor->m_editorUI->updateButtons();
        }

        this->onClose(nullptr);
    }

public:
    static SpikeBuffPopup* create() {
        auto ret = new SpikeBuffPopup();
        if (ret && ret->init()) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }
};

class $modify(MyEditorPauseLayer, EditorPauseLayer) {
    bool init(LevelEditorLayer* editor) {
        if (!EditorPauseLayer::init(editor)) return false;

        auto spr = ButtonSprite::create("Spike Buff", "goldFont.fnt", "GJ_button_01.png", 0.65f);
        auto btn = CCMenuItemSpriteExtra::create(spr, this, menu_selector(MyEditorPauseLayer::onOpenSpikeBuff));

        if (auto menu = this->getChildByID("actions-menu")) {
            menu->addChild(btn);
            menu->updateLayout();
        } else if (auto menu = this->getChildByID("resume-menu")) {
            menu->addChild(btn);
            menu->updateLayout();
        } else {
            auto fallbackMenu = CCMenu::createWithItem(btn);
            fallbackMenu->setPosition({85.f, 65.f});
            this->addChild(fallbackMenu);
        }

        return true;
    }

    void onOpenSpikeBuff(CCObject*) {
        SpikeBuffPopup::create()->show();
    }
};
