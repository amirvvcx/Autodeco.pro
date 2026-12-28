#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/ScrollLayer.hpp>
#include <matjson.hpp>

using namespace geode::prelude;

namespace {
    struct Preset {
        std::string id;
        std::string name;
        std::string category;
        std::string description;
    };

    std::vector<Preset> loadPresets() {
        std::vector<Preset> out;
        auto path = Mod::get()->getResourcesDir() / "presets.json";
        auto parsed = matjson::parse(path);
        if (!parsed) {
            log::error("AutoDecor Pro: failed to parse presets.json: {}", parsed.unwrapErr());
            return out;
        }
        auto root = parsed.unwrap();
        auto list = root.get("presets");
        if (!list || !list->isArray()) {
            log::error("AutoDecor Pro: presets.json has no presets array");
            return out;
        }
        for (auto const& item : list->asArray()) {
            auto id = item.get("id");
            auto name = item.get("name");
            auto category = item.get("category");
            auto description = item.get("description");
            if (!id || !name || !category) continue;
            out.push_back({
                id->asString().unwrapOr(""),
                name->asString().unwrapOr("Unnamed"),
                category->asString().unwrapOr(""),
                description ? description->asString().unwrapOr("") : ""
            });
        }
        return out;
    }

    class AutoDecorPopup final : public geode::Popup<> {
        std::vector<Preset> m_presets;
        std::string m_category = "blocks-structures";
        CCLabelBMFont* m_status = nullptr;
        CCMenu* m_list = nullptr;

        void rebuildList() {
            if (!m_list) return;
            m_list->removeAllChildren();
            float y = 0;
            int shown = 0;
            for (auto const& preset : m_presets) {
                if (preset.category != m_category) continue;
                auto label = CCLabelBMFont::create(preset.name.c_str(), "bigFont.fnt");
                if (!label) continue;
                label->setScale(0.42f);
                auto item = CCMenuItemLabel::create(label, this, menu_selector(AutoDecorPopup::onChoose));
                item->setUserObject(CCString::create(preset.id));
                item->setPosition({0, -y});
                m_list->addChild(item);
                y += 25.f;
                ++shown;
            }
            m_list->setContentSize({210.f, std::max(150.f, y)});
            if (m_status) {
                auto msg = fmt::format("{} presets in category", shown);
                m_status->setString(msg.c_str());
            }
        }

        void onChoose(CCObject* sender) {
            auto item = typeinfo_cast<CCMenuItem*>(sender);
            auto id = item ? typeinfo_cast<CCString*>(item->getUserObject()) : nullptr;
            if (!id) return;
            m_selectedPreset = id->getCString();
            if (m_status) {
                auto msg = fmt::format("Selected: {}", m_selectedPreset);
                m_status->setString(msg.c_str());
            }
        }

        void onCategory(CCObject* sender) {
            auto value = typeinfo_cast<CCString*>(sender->getUserObject());
            if (!value) return;
            m_category = value->getCString();
            rebuildList();
        }

        void onApply(CCObject*) {
            // Safe-by-default: recipes need explicit, verified role-to-object-ID mapping.
            // This popup never inserts guessed IDs into a user's level.
            FLAlertLayer::create(
                "AutoDecor Pro",
                "Preset selected: <cy>" + m_selectedPreset +
                "</c>\\n\\nBefore placing objects, assign verified Geometry Dash object IDs "
                "to the recipe roles in presets.json. This prevents accidental insertion of "
                "incorrect objects into your level.",
                "OK"
            )->show();
        }

        std::string m_selectedPreset = "blocks-structures.01";

    protected:
        bool setup() override {
            this->setTitle("AutoDecor Pro");
            m_presets = loadPresets();

            auto tabs = CCMenu::create();
            tabs->setPosition({0, 0});
            this->addChild(tabs);

            struct Tab { char const* title; char const* id; float x; };
            for (auto const& tab : std::vector<Tab>{
                {"Blocks", "blocks-structures", -145.f},
                {"Glow", "glow", -73.f},
                {"Air", "air-deco", 0.f},
                {"Details", "detail-hazards", 73.f},
                {"Effects", "effects-pulses", 145.f}
            }) {
                auto text = CCLabelBMFont::create(tab.title, "goldFont.fnt");
                text->setScale(0.38f);
                auto button = CCMenuItemLabel::create(text, this, menu_selector(AutoDecorPopup::onCategory));
                button->setUserObject(CCString::create(tab.id));
                button->setPosition({tab.x, 88.f});
                tabs->addChild(button);
            }

            m_list = CCMenu::create();
            m_list->setAnchorPoint({0, 1});
            m_list->setPosition({-100.f, 65.f});
            this->addChild(m_list);

            m_status = CCLabelBMFont::create("Choose a preset", "bigFont.fnt");
            m_status->setScale(0.35f);
            m_status->setPosition({0, -93.f});
            this->addChild(m_status);

            auto applyLabel = CCLabelBMFont::create("Apply to selected", "goldFont.fnt");
            applyLabel->setScale(0.48f);
            auto apply = CCMenuItemLabel::create(applyLabel, this, menu_selector(AutoDecorPopup::onApply));
            auto actions = CCMenu::create();
            actions->addChild(apply);
            actions->setPosition({0, -122.f});
            this->addChild(actions);

            rebuildList();
            return true;
        }

    public:
        static AutoDecorPopup* create() {
            auto ret = new AutoDecorPopup();
            if (ret->init(370.f, 285.f)) {
                ret->autorelease();
                return ret;
            }
            delete ret;
            return nullptr;
        }
    };

    void openAutoDecor() {
        if (auto popup = AutoDecorPopup::create()) popup->show();
    }
}

class $modify(AutoDecorEditorUI, EditorUI) {
    bool init(LevelEditorLayer* layer) {
        if (!EditorUI::init(layer)) return false;

        auto menu = this->getChildByID("editor-buttons-menu");
        if (!menu) menu = this->getChildByType<CCMenu>(0);
        if (!menu) {
            log::warn("AutoDecor Pro: editor button menu not found; popup remains available through Geode mod menu.");
            return true;
        }

        auto sprite = CCSprite::createWithSpriteFrameName("GJ_plusBtn_001.png");
        if (!sprite) sprite = CCSprite::create("GJ_button_01.png");
        if (!sprite) return true;
        sprite->setScale(0.55f);
        auto button = CCMenuItemSpriteExtra::create(
            sprite, this, menu_selector(AutoDecorEditorUI::onAutoDecor)
        );
        button->setID("autodecor-pro-open");
        menu->addChild(button);
        menu->updateLayout();
        return true;
    }

    void onAutoDecor(CCObject*) {
        openAutoDecor();
    }
};
