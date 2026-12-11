#include <Geode/Geode.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <Geode/binding/LevelEditorLayer.hpp>
#include <Geode/binding/EditButtonBar.hpp>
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
    struct Fields {
        CCMenuItemSpriteExtra* toggleBtn = nullptr;
    };

    CCMenu* findTargetMenu() {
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

    CCMenuItemSpriteExtra* createToggleNode() {
        bool enabled = Mod::get()->getSettingValue<bool>("enabled");
        const char* frameName = enabled ? "GJ_button_01.png" : "GJ_button_06.png";

        auto* spr = CCSprite::createWithSpriteFrameName(frameName);
        if (!spr) {
            spr = CCSprite::createWithSpriteFrameName("GJ_button_01.png");
        }
        if (!spr) return nullptr;

        spr->setScale(0.75f);

        auto* btn = CCMenuItemSpriteExtra::create(
            spr,
            this,
            menu_selector(MyEditorUI::onToggleMod)
        );
        if (!btn) return nullptr;

        btn->setID("hold-options-toggle"_spr);
        return btn;
    }

    void refreshToggleVisual() {
        if (!m_fields->toggleBtn || !m_fields->toggleBtn->getParent()) return;

        auto* parent = m_fields->toggleBtn->getParent();
        m_fields->toggleBtn->removeFromParent();
        m_fields->toggleBtn = nullptr;

        auto* newBtn = this->createToggleNode();
        if (!newBtn) return;

        m_fields->toggleBtn = newBtn;
        parent->addChild(newBtn);
        if (auto* menu = typeinfo_cast<CCMenu*>(parent)) {
            menu->updateLayout();
        }
    }

    void onToggleMod(CCObject*) {
        bool current = Mod::get()->getSettingValue<bool>("enabled");
        Mod::get()->setSettingValue("enabled", !current);
        this->refreshToggleVisual();
    }

    void ensureToggleButton() {
        if (this->getChildByIDRecursive("hold-options-toggle"_spr)) {
            this->refreshToggleVisual();
            return;
        }

        auto* targetMenu = this->findTargetMenu();
        if (!targetMenu) return;

        auto* btn = this->createToggleNode();
        if (!btn) return;

        m_fields->toggleBtn = btn;
        targetMenu->addChild(btn);
        targetMenu->updateLayout();
    }

    bool init(LevelEditorLayer* editorLayer) {
        if (!EditorUI::init(editorLayer)) return false;
        this->ensureToggleButton();
        return true;
    }

    void createMoveMenu() {
        EditorUI::createMoveMenu();
        this->ensureToggleButton();
    }
};
