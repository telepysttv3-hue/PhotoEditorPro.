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
class LiquifyGrid {
public:
    LiquifyGrid(int cols, int rows)
        : cols_(std::max(2, cols)),
          rows_(std::max(2, rows)),
          points_(static_cast<size_t>(std::max(2, cols)) * std::max(2, rows)) {
        reset();
    }

    int cols() const { return cols_; }
    int rows() const { return rows_; }

    void reset() {
        for (int r = 0; r < rows_; ++r) {
            float ny = (rows_ > 1) ? static_cast<float>(r) / static_cast<float>(rows_ - 1) : 0.0f;
            for (int c = 0; c < cols_; ++c) {
                float nx = (cols_ > 1) ? static_cast<float>(c) / static_cast<float>(cols_ - 1) : 0.0f;
                size_t idx = static_cast<size_t>(r) * cols_ + c;
                points_[idx] = {nx, ny, 0.0f, 0.0f};
            }
        }
    }

    void pushAt(float normX, float normY, float deltaX, float deltaY, float radius = 0.15f, float strength = 0.6f) {
        float r2 = std::max(0.0001f, radius * radius);
        float s = std::max(0.0f, std::min(1.0f, strength));
        for (auto& pt : points_) {
            float vx = (pt.x + pt.dx) - normX;
            float vy = (pt.y + pt.dy) - normY;
            float dist2 = vx * vx + vy * vy;
            if (dist2 < r2) {
                float falloff = 1.0f - (dist2 / r2);
                float weight = falloff * falloff * s;
                pt.dx += deltaX * weight;
                pt.dy += deltaY * weight;
            }
        }
    }

    LiquifyPoint pointAt(int col, int row) const {
        if (col < 0 || col >= cols_ || row < 0 || row >= rows_) {
            return LiquifyPoint{};
        }
        return points_[static_cast<size_t>(row) * cols_ + col];
    }

private:
    int cols_;
    int rows_;
    std::vector<LiquifyPoint> points_;
};
} // namespace PhotoEditorPro
