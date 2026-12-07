#pragma once

#include <string>
#include <vector>
#include <algorithm>
#include <cmath>

namespace PhotoEditorPro {

struct SelectionMask {
    int width = 0;
    int height = 0;
    std::vector<float> mask; // 0.0f..1.0f мягкость края (feathering)

    SelectionMask(int w, int h)
        : width(w), height(h), mask(static_cast<size_t>(w) * h, 0.0f) {}

    void clear() {
        std::fill(mask.begin(), mask.end(), 0.0f);
    }

    void selectAll() {
        std::fill(mask.begin(), mask.end(), 1.0f);
    }

    void setValue(int x, int y, float val) {
        if (x < 0 || x >= width || y < 0 || y >= height) return;
        mask[static_cast<size_t>(y) * width + x] = std::max(0.0f, std::min(1.0f, val));
    }

    float getValue(int x, int y) const {
        if (x < 0 || x >= width || y < 0 || y >= height) return 0.0f;
        return mask[static_cast<size_t>(y) * width + x];
    }
};

struct LiquifyPoint {
    float x = 0.0f;
    float y = 0.0f;
    float dx = 0.0f;
    float dy = 0.0f;
};

class MobileGestureConfig {
public:
    bool twoFingerPinchZoom = true;
    bool twoFingerTapUndo = true;
    bool threeFingerTapRedo = true;
    bool thumbZoneBottomBar = true;
    bool antiOcclusionLoupe = true;
    float loupeScale = 2.5f;

    std::string summary() const {
        return std::string("PinchZoom=") + (twoFingerPinchZoom ? "ON" : "OFF") +
               ", Undo2F=" + (twoFingerTapUndo ? "ON" : "OFF") +
               ", Redo3F=" + (threeFingerTapRedo ? "ON" : "OFF") +
               ", ThumbZone=" + (thumbZoneBottomBar ? "ON" : "OFF") +
               ", Loupe=" + (antiOcclusionLoupe ? "ON" : "OFF") +
               " (x" + std::to_string(loupeScale) + ")";
    }
};

class FrequencyRetouch {
public:
    explicit FrequencyRetouch(float detailStrength = 0.5f)
        : detailStrength_(clampStrength(detailStrength)) {}

    float detailStrength() const { return detailStrength_; }
    void setDetailStrength(float s) { detailStrength_ = clampStrength(s); }

    float blendDetail(float lowFreq, float highFreq) const {
        return lowFreq + highFreq * detailStrength_;
    }

private:
    float detailStrength_;

    static float clampStrength(float v) {
        return std::max(0.0f, std::min(2.0f, v));
    }
};

} // namespace PhotoEditorPro
