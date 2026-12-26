#include <Geode/Geode.hpp>
#include <Geode/modify/LevelEditorLayer.hpp>
#include <algorithm>
#include <cmath>
#include <unordered_map>
#include <unordered_set>

using namespace geode::prelude;

class $modify(SpawnMarkLayer, LevelEditorLayer) {
    struct Marker {
        Ref<GameObject> object;  // ditahan supaya objek yang dihapus tidak jadi pointer rusak
        Ref<CCDrawNode> node;
    };

    struct Fields {
        Ref<CCNode> m_overlay;
        std::unordered_map<GameObject*, Marker> m_markers;
        float m_lastRadius = -1.f;
        ccColor3B m_lastColor = {0, 0, 0};
    };

    bool init(GJGameLevel* level, bool noUI) {
        if (!LevelEditorLayer::init(level, noUI)) return false;

        auto overlay = CCNode::create();
        overlay->setID("spawn-marker-overlay"_spr);
        m_objectLayer->addChild(overlay, 10000);
        m_fields->m_overlay = overlay;

        // cari trigger "Spawn Triggered" 4x per detik, geser lingkarannya tiap frame
        this->schedule(schedule_selector(SpawnMarkLayer::scanMarkers), 0.25f);
        this->schedule(schedule_selector(SpawnMarkLayer::syncMarkers));

        return true;
    }

    CCDrawNode* makeCircle(float radius, ccColor3B color) {
        auto node = CCDrawNode::create();
        // garis tepi putih lalu isi berwarna
        node->drawDot({0.f, 0.f}, radius + 1.2f, ccc4f(1.f, 1.f, 1.f, 1.f));
        node->drawDot({0.f, 0.f}, radius, ccc4f(color.r / 255.f, color.g / 255.f, color.b / 255.f, 1.f));
        return node;
    }

    void scanMarkers(float) {
        auto f = m_fields.self();
        if (!f->m_overlay) return;

        const float radius = static_cast<float>(Mod::get()->getSettingValue<double>("marker-size"));
        const ccColor3B color = Mod::get()->getSettingValue<ccColor3B>("marker-color");

        // kalau pengaturan berubah, gambar ulang semua
        if (std::abs(radius - f->m_lastRadius) > 0.001f ||
            color.r != f->m_lastColor.r || color.g != f->m_lastColor.g || color.b != f->m_lastColor.b) {
            for (auto& [key, marker] : f->m_markers) marker.node->removeFromParent();
            f->m_markers.clear();
            f->m_lastRadius = radius;
            f->m_lastColor = color;
        }

        std::unordered_set<GameObject*> seen;

        for (auto obj : CCArrayExt<GameObject*>(m_objects)) {
            auto effect = typeinfo_cast<EffectGameObject*>(obj);
            if (!effect || !effect->m_isSpawnTriggered || !effect->getParent()) continue;

            seen.insert(obj);
            if (f->m_markers.contains(obj)) continue;

            auto node = this->makeCircle(radius, color);
            f->m_overlay->addChild(node);
            f->m_markers[obj] = Marker{Ref<GameObject>(obj), Ref<CCDrawNode>(node)};
        }

        // hapus lingkaran untuk trigger yang tidak lagi tercentang / sudah dihapus
        for (auto it = f->m_markers.begin(); it != f->m_markers.end();) {
            if (!seen.contains(it->first)) {
                it->second.node->removeFromParent();
                it = f->m_markers.erase(it);
            } else {
                ++it;
            }
        }
    }

    void syncMarkers(float) {
        auto f = m_fields.self();
        if (!f->m_overlay) return;

        // sembunyikan saat playtest
        f->m_overlay->setVisible(m_playbackMode != PlaybackMode::Playing);

        const float radius = f->m_lastRadius > 0.f ? f->m_lastRadius : 5.f;

        for (auto& [key, marker] : f->m_markers) {
            auto obj = marker.object.data();
            auto node = marker.node.data();

            if (!obj->getParent()) {
                node->setVisible(false);
                continue;
            }

            auto size = obj->getScaledContentSize();
            if (size.width <= 0.f || size.height <= 0.f) size = CCSize(30.f, 30.f);

            // pojok kanan atas trigger
            const CCPoint offset = {
                size.width * 0.5f - radius * 0.3f,
                size.height * 0.5f - radius * 0.3f
            };

            node->setPosition(obj->getPosition() + offset);
            node->setVisible(obj->isVisible());
        }
    }
};
