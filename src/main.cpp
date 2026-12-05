// Polls the local bridge once per second while the level editor is open and
// places the objects it receives. Written for Geode v4.x - API names may need
// small changes on other SDK versions.
#include <Geode/Geode.hpp>
#include <Geode/modify/LevelEditorLayer.hpp>
#include <Geode/utils/web.hpp>

using namespace geode::prelude;

static constexpr int MAX_PER_BATCH = 300;

class $modify(BridgeEditorLayer, LevelEditorLayer) {
    struct Fields {
        float m_timer = 0.f;
        bool m_busy = false;
        EventListener<web::WebTask> m_listener;
    };

    void update(float dt) {
        LevelEditorLayer::update(dt);

        m_fields->m_timer += dt;
        if (m_fields->m_timer < 1.f || m_fields->m_busy) return;
        m_fields->m_timer = 0.f;
        m_fields->m_busy = true;

        m_fields->m_listener.bind([this](web::WebTask::Event* e) {
            if (auto* res = e->getValue()) {
                m_fields->m_busy = false;
                if (res->ok()) {
                    if (auto json = res->json()) {
                        this->runCommands(json.unwrap());
                    }
                }
            } else if (e->isCancelled()) {
                m_fields->m_busy = false;
            }
        });
        m_fields->m_listener.setFilter(
            web::WebRequest().get("http://127.0.0.1:8765/commands"));
    }

    void runCommands(matjson::Value const& json) {
        auto arr = json.asArray();
        if (!arr) return;

        int placed = 0;
        for (auto const& c : arr.unwrap()) {
            if (placed >= MAX_PER_BATCH) break;
            if (c["op"].asString().unwrapOr("") != "place") continue;

            int id = static_cast<int>(c["id"].asInt().unwrapOr(0));
            float x = static_cast<float>(c["x"].asDouble().unwrapOr(0.0));
            float y = static_cast<float>(c["y"].asDouble().unwrapOr(0.0));
            float rot = static_cast<float>(c["rot"].asDouble().unwrapOr(0.0));
            if (id <= 0) continue;

            auto* obj = this->createObject(id, ccp(x, y), true);
            if (!obj) continue;
            if (rot != 0.f) obj->setRotation(rot);
            placed++;
        }

        if (placed > 0) {
            Notification::create(
                fmt::format("AI placed {} objects", placed),
                NotificationIcon::Success)->show();
        }
    }
};
