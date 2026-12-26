#include <Geode/Geode.hpp>
#include <Geode/modify/LevelEditorLayer.hpp>
#include <algorithm>
#include <cmath>
#include <unordered_map>
#include <unordered_set>

using namespace geode::prelude;

namespace {
    constexpr int RING_SEGMENTS = 40;

    // gambar cincin (lingkaran kosong) di titik (0, 0)
    void drawRing(CCDrawNode* node, float radius, float thickness, ccColor3B color) {
        node->clear();

        const ccColor4F c = ccc4f(color.r / 255.f, color.g / 255.f, color.b / 255.f, 1.f);
        const float pi2 = 6.28318530718f;

        for (int i = 0; i < RING_SEGMENTS; i++) {
            const float a0 = pi2 * static_cast<float>(i) / RING_SEGMENTS;
            const float a1 = pi2 * static_cast<float>(i + 1) / RING_SEGMENTS;

            const CCPoint p0 = {std::cos(a0) * radius, std::sin(a0) * radius};
            const CCPoint p1 = {std::cos(a1) * radius, std::sin(a1) * radius};

            node->drawSegment(p0, p1, thickness * 0.5f, c);
        }
    }

    float desiredRadius(GameObject* obj, float scale) {
        auto size = obj->getScaledContentSize();
        float base = std::max(size.width, size.height) * 0.5f;
        if (base <= 0.f) base = 15.f;
        return base * scale;
    }
}

class $modify(SpawnMarkLayer, LevelEditorLayer) {
    struct Marker {
        Ref<GameObject> object;  // ditahan supaya objek yang dihapus tidak jadi pointer rusak
        Ref<CCDrawNode> node;
        float radius = 0.f;
    };

    struct Fields {
        Ref<CCNode> m_overlay;
        std::unordered_map<GameObject*, Marker> m_markers;
        float m_lastScale = -1.f;
        float m_lastThickness = -1.f;
        ccColor3B m_lastColor = {0, 0, 0};
    };

    bool init(GJGameLevel* level, bool noUI) {
        if (!LevelEditorLayer::init(level, noUI)) return false;

        auto overlay = CCNode::create();
        overlay->setID("spawn-marker-overlay"_spr);
        m_objectLayer->addChild(overlay, 10000);
        m_fields->m_overlay = overlay;

        // cari trigger "Spawn Triggered" 4x per detik, geser cincinnya tiap frame
        this->schedule(schedule_selector(SpawnMarkLayer::scanMarkers), 0.25f);
        this->schedule(schedule_selector(SpawnMarkLayer::syncMarkers));

        return true;
    }

    void scanMarkers(float) {
        auto f = m_fields.self();
        if (!f->m_overlay) return;

        const float scale = static_cast<float>(Mod::get()->getSettingValue<double>("ring-scale"));
        const float thickness = static_cast<float>(Mod::get()->getSettingValue<double>("ring-thickness"));
        const ccColor3B color = Mod::get()->getSettingValue<ccColor3B>("ring-color");

        // kalau pengaturan berubah, gambar ulang semua
        if (std::abs(scale - f->m_lastScale) > 0.001f ||
            std::abs(thickness - f->m_lastThickness) > 0.001f ||
            color.r != f->m_lastColor.r || color.g != f->m_lastColor.g || color.b != f->m_lastColor.b) {
            for (auto& [key, marker] : f->m_markers) marker.node->removeFromParent();
            f->m_markers.clear();
            f->m_lastScale = scale;
            f->m_lastThickness = thickness;
            f->m_lastColor = color;
        }

        std::unordered_set<GameObject*> seen;

        for (auto obj : CCArrayExt<GameObject*>(m_objects)) {
            auto effect = typeinfo_cast<EffectGameObject*>(obj);
            if (!effect || !effect->m_isSpawnTriggered || !effect->getParent()) continue;

            seen.insert(obj);
            if (f->m_markers.contains(obj)) continue;

            auto node = CCDrawNode::create();
            const float radius = desiredRadius(obj, scale);
            drawRing(node, radius, thickness, color);
            f->m_overlay->addChild(node);

            Marker marker;
            marker.object = Ref<GameObject>(obj);
            marker.node = Ref<CCDrawNode>(node);
            marker.radius = radius;
            f->m_markers[obj] = std::move(marker);
        }

        // hapus cincin untuk trigger yang tidak lagi tercentang / sudah dihapus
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

        for (auto& [key, marker] : f->m_markers) {
            auto obj = marker.object.data();
            auto node = marker.node.data();

            if (!obj->getParent()) {
                node->setVisible(false);
                continue;
            }

            // ukuran trigger bisa diubah (scale), jadi sesuaikan cincinnya
            const float radius = desiredRadius(obj, f->m_lastScale > 0.f ? f->m_lastScale : 1.2f);
            if (std::abs(radius - marker.radius) > 0.25f) {
                drawRing(node, radius, f->m_lastThickness > 0.f ? f->m_lastThickness : 1.5f, f->m_lastColor);
                marker.radius = radius;
            }

            node->setPosition(obj->getPosition());
            node->setVisible(obj->isVisible());
        }
    }
};
