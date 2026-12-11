#include <Geode/Geode.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <Geode/binding/ButtonSprite.hpp>
#include <Geode/binding/GameManager.hpp>

using namespace geode::prelude;

static std::string buildOptionString(float x, float y, int mode, int groupID = 0) {
    std::string s = "1,2899,"
                    "2," + std::to_string((int)x) + ","
                    "3," + std::to_string((int)y) + ","
                    "36,1,"
                    "165," + std::to_string(mode) + ",";
    if (groupID > 0) {
        s += "57," + std::to_string(groupID) + ",";
    }
    s += ";";
    return s;
}

static std::string buildPickupString(float x, float y, int itemID, int count) {
    return "1,1817,"
           "2," + std::to_string((int)x) + ","
           "3," + std::to_string((int)y) + ","
           "36,1,"
           "80," + std::to_string(itemID) + ","
           "77," + std::to_string(count) + ","
           "139,1,"
           "449,1;";
}

class $modify(MyPlayerObject, PlayerObject) {
    struct Fields {
        bool isHolding = false;
    };

    bool pushButton(PlayerButton button) {
        bool result = PlayerObject::pushButton(button);

        if (button != PlayerButton::Jump) return result;
        if (!Mod::get()->getSettingValue<bool>("enabled")) return result;

        auto* editor = typeinfo_cast<LevelEditorLayer*>(m_gameLayer);
        if (!editor) return result;
        if (editor->m_player1 != this) return result;

        if (m_fields->isHolding) return result;
        m_fields->isHolding = true;

        float px = this->getPositionX();
        float py = this->getPositionY() + 60.f;
        int itemID = (int)Mod::get()->getSettingValue<int64_t>("pickup-item-id");

        editor->createObjectsFromString(buildOptionString(px, py, -1), true, true);
        editor->createObjectsFromString(buildPickupString(px, py, itemID, 1), true, true);

        return result;
    }

    bool releaseButton(PlayerButton button) {
        bool result = PlayerObject::releaseButton(button);

        if (button != PlayerButton::Jump) return result;
        if (!Mod::get()->getSettingValue<bool>("enabled")) return result;

        auto* editor = typeinfo_cast<LevelEditorLayer*>(m_gameLayer);
        if (!editor) return result;
        if (editor->m_player1 != this) return result;

        if (!m_fields->isHolding) return result;
        m_fields->isHolding = false;

        float px = this->getPositionX();
        float py = this->getPositionY() + 60.f;
        int itemID = (int)Mod::get()->getSettingValue<int64_t>("pickup-item-id");
        int onGroup = (int)Mod::get()->getSettingValue<int64_t>("options-on-group-id");

        editor->createObjectsFromString(buildOptionString(px, py, 1, onGroup), true, true);
        editor->createObjectsFromString(buildPickupString(px, py, itemID, 0), true, true);

        return result;
    }
};

class $modify(MyEditorUI, EditorUI) {

    CCMenu* findEditButtonsMenu() {
        if (auto* scrollLayer = this->getChildByIDRecursive("alphalaneous.editortab_api/edit-button-scroll-layer")) {
            if (auto* editButtons = typeinfo_cast<CCMenu*>(scrollLayer->getChildByIDRecursive("edit-buttons"))) {
                return editButtons;
            }
        }
        if (auto* editButtons = typeinfo_cast<CCMenu*>(this->getChildByIDRecursive("edit-buttons"))) {
            return editButtons;
        }
        return nullptr;
    }

    void updateToggleButton(CCMenuItemSpriteExtra* btn) {
        bool enabled = Mod::get()->getSettingValue<bool>("enabled");

        auto* spr = ButtonSprite::create(
            enabled ? "ON" : "OFF",
            "bigFont.fnt",
            enabled ? "GJ_button_01.png" : "GJ_button_06.png",
            0.6f
        );
        spr->setScale(0.7f);

        btn->setNormalImage(spr);
        btn->setSelectedImage(spr);
    }

    void onToggleMod(CCObject* sender) {
        bool current = Mod::get()->getSettingValue<bool>("enabled");
        Mod::get()->setSettingValue("enabled", !current);

        if (auto* btn = typeinfo_cast<CCMenuItemSpriteExtra*>(sender)) {
            this->updateToggleButton(btn);
        }
    }

    void addToggleButton() {
        auto* existing = this->getChildByIDRecursive("hold-options-toggle"_spr);
        if (existing) return;

        bool enabled = Mod::get()->getSettingValue<bool>("enabled");

        auto* spr = ButtonSprite::create(
            enabled ? "ON" : "OFF",
            "bigFont.fnt",
            enabled ? "GJ_button_01.png" : "GJ_button_06.png",
            0.6f
        );
        spr->setScale(0.7f);

        auto* btn = CCMenuItemSpriteExtra::create(
            spr,
            this,
            menu_selector(MyEditorUI::onToggleMod)
        );
        btn->setID("hold-options-toggle"_spr);

        if (auto* editButtons = this->findEditButtonsMenu()) {
            editButtons->addChild(btn);
            editButtons->updateLayout();
            return;
        }

        if (m_editButtonBar && m_editButtonBar->m_buttonArray) {
            m_editButtonBar->m_buttonArray->addObject(btn);

            auto* gm = GameManager::sharedState();
            int rows = gm ? gm->getIntGameVariable("0049") : 2;
            int columns = gm ? gm->getIntGameVariable("0050") : 6;
            if (rows <= 0) rows = 2;
            if (columns <= 0) columns = 6;

            m_editButtonBar->reloadItems(rows, columns);
        }
    }

    bool init(LevelEditorLayer* editorLayer) {
        if (!EditorUI::init(editorLayer)) return false;
        this->addToggleButton();
        return true;
    }

    void createMoveMenu() {
        EditorUI::createMoveMenu();
        this->addToggleButton();
    }
};
