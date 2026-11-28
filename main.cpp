#include <Geode/Geode.hpp>
#include <Geode/modify/LevelSearchLayer.hpp>
#include <Geode/utils/web.hpp>

using namespace geode::prelude;

struct ListDef { const char* key; const char* title; };

// The 15 extra lists. Data lives at <data-url>/<key>.json
static const std::array<ListDef, 15> LISTS = {{
    {"challenge",   "Challenge List"},
    {"platformer",  "Platformer List"},
    {"non-circle",  "Non-Circle List"},
    {"mobile",      "Mobile List"},
    {"two-player",  "2-Player List"},
    {"layout",      "Layout List"},
    {"unrated",     "Unrated List"},
    {"shitty",      "Shitty List"},
    {"speedrun",    "Speedrun List"},
    {"classic-ext", "Classic Extreme List"},
    {"insane",      "Insane List"},
    {"nong",        "Showcase List"},
    {"remake",      "Remake List"},
    {"legacy",      "Legacy List"},
    {"future",      "Future List"},
}};

class ListHubLayer : public CCLayer {
protected:
    EventListener<web::WebTask> m_listener;
    LoadingCircle* m_loading = nullptr;

    bool init() override {
        if (!CCLayer::init()) return false;
        auto win = CCDirector::get()->getWinSize();

        // Vanilla-style background + side art, same as GD's own list screens
        auto bg = CCSprite::create("GJ_gradientBG.png");
        if (bg) {
            bg->setAnchorPoint({0, 0});
            bg->setScaleX(win.width / bg->getContentWidth());
            bg->setScaleY(win.height / bg->getContentHeight());
            bg->setColor({0, 102, 255});
            addChild(bg, -2);
        }

        // Vanilla GJListLayer = same green/cyan frame as Global Demonlist
        auto menu = CCMenu::create();
        menu->setPosition({0, 0});
        float w = 360.f, h = 220.f;

        auto list = ListView::create(CCArray::create(), 0.f, w, h);
        auto frame = GJListLayer::create(list, "More Lists", {191, 114, 62, 255}, w, h, 0);
        frame->setPosition(win / 2 - CCPoint{w / 2, h / 2 - 10.f});
        addChild(frame);

        // 15 buttons in a 3-column grid inside the frame
        for (size_t i = 0; i < LISTS.size(); ++i) {
            auto spr = ButtonSprite::create(LISTS[i].title, 110, true, "bigFont.fnt", "GJ_button_01.png", 28.f, .45f);
            auto btn = CCMenuItemExt::createSpriteExtra(spr, [this, i](auto) { openList(i); });
            float x = win.width / 2 + ((int)(i % 3) - 1) * 118.f;
            float y = win.height / 2 + 85.f - (int)(i / 3) * 36.f;
            btn->setPosition({x, y});
            menu->addChild(btn);
        }

        auto back = CCMenuItemExt::createSpriteExtra(
            CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png"),
            [](auto) { CCDirector::get()->popSceneWithTransition(.5f, PopTransition::kPopTransitionFade); });
        back->setPosition({25.f, win.height - 25.f});
        menu->addChild(back);
        addChild(menu);

        setKeypadEnabled(true);
        return true;
    }

    void keyBackClicked() override {
        CCDirector::get()->popSceneWithTransition(.5f, PopTransition::kPopTransitionFade);
    }

    void openList(size_t idx) {
        auto url = fmt::format("{}/{}.json", Mod::get()->getSettingValue<std::string>("data-url"), LISTS[idx].key);
        m_loading = LoadingCircle::create();
        m_loading->setParentLayer(this);
        m_loading->show();

        m_listener.bind([this](web::WebTask::Event* e) {
            if (auto res = e->getValue()) {
                if (m_loading) { m_loading->fadeAndRemove(); m_loading = nullptr; }
                if (!res->ok()) return FLAlertLayer::create("Error", "Could not load list.", "OK")->show();
                auto json = res->json();
                if (!json) return FLAlertLayer::create("Error", "Bad list data.", "OK")->show();
                std::string ids;
                if (auto arr = (*json)["levels"].asArray()) {
                    for (auto& v : arr.unwrap()) {
                        if (!ids.empty()) ids += ",";
                        ids += std::to_string(v.asInt().unwrapOr(0));
                    }
                }
                // Opens GD's normal level browser, so Global List Integration
                // and other mods keep working on the results untouched.
                auto obj = GJSearchObject::create(SearchType::Search, ids);
                CCDirector::get()->pushScene(CCTransitionFade::create(.5f, LevelBrowserLayer::scene(obj)));
            }
        });
        m_listener.setFilter(web::WebRequest().get(url));
    }

public:
    static ListHubLayer* create() {
        auto r = new ListHubLayer();
        if (r && r->init()) { r->autorelease(); return r; }
        CC_SAFE_DELETE(r);
        return nullptr;
    }
};

class $modify(MLSearchLayer, LevelSearchLayer) {
    bool init(int p0) {
        if (!LevelSearchLayer::init(p0)) return false;
        // Placed bottom-left-ish so it doesn't overlap Global List Integration's button
        auto spr = CCSprite::createWithSpriteFrameName("GJ_demonIcon_001.png");
        if (!spr) spr = CCSprite::createWithSpriteFrameName("GJ_moreGamesBtn_001.png");
        spr->setScale(.9f);
        auto btn = CCMenuItemExt::createSpriteExtra(spr, [](auto) {
            auto scene = CCScene::create();
            scene->addChild(ListHubLayer::create());
            CCDirector::get()->pushScene(CCTransitionFade::create(.5f, scene));
        });
        btn->setID("more-lists-button"_spr);
        if (auto menu = this->getChildByID("other-filter-menu")) {
            menu->addChild(btn);
            menu->updateLayout();
        }
        return true;
    }
};
