#include <iostream>
#include <vector>
#include <string>
#include <memory>
#include <algorithm>
#include <cmath>
#include <map>

namespace PhotoEditorPro {

struct ColorRGBA {
    float r = 0.0f;
    float g = 0.0f;
    float b = 0.0f;
    float a = 1.0f;

    ColorRGBA() = default;
    ColorRGBA(float red, float green, float blue, float alpha = 1.0f)
        : r(clamp01(red)), g(clamp01(green)), b(clamp01(blue)), a(clamp01(alpha)) {}

    static float clamp01(float v) {
        return std::max(0.0f, std::min(1.0f, v));
    }
};

struct ToolTipInfo {
    std::string toolName;
    std::string shortHint;
    std::string mobileTip;
};

class ToolGuide {
public:
    ToolGuide() {
        tips_["selection"] = {
            "Выделение (AI + Лассо)",
            "Изолирует объект или область для точечной обработки без затрагивания фона.",
            "Нажмите на объект пальцем для быстрого выделения или используйте лупу для краёв."
        };
        tips_["layers"] = {
            "Слои и маски",
            "Позволяет собирать композицию из независимых уровней и скрывать части слоя маской.",
            "Смахивайте слой влево для маски или удержанием меняйте порядок слоёв."
        };
        tips_["retouch"] = {
            "Ретушь и частотное разделение",
            "Разделяет текстуру и цвет для аккуратной чистки дефектов без мыла.",
            "Ведите большим пальцем в зоне Thumb-Zone и проверяйте результат через лупу."
        };
        tips_["color"] = {
            "Цветокоррекция и кривые",
            "Настраивает яркость, контраст, тени, света и цветовой баланс.",
            "Тяните точки кривой плавно или используйте быстрый жест «до/после»."
        };
        tips_["transform"] = {
            "Трансформация и пластика",
            "Меняет масштаб, угол, перспективу и форму объектов сеткой.",
            "Сводите/разводите два пальца для масштаба или тяните узлы сетки."
        };
    }

    std::string getTip(const std::string& key) const {
        auto it = tips_.find(key);
        if (it == tips_.end()) {
            return "Подсказка не найдена. Выберите инструмент из панели.";
        }
        const auto& t = it->second;
        return "[" + t.toolName + "] " + t.shortHint + " Мобильный совет: " + t.mobileTip;
    }

private:
    std::map<std::string, ToolTipInfo> tips_;
};

class Layer {
public:
    Layer(const std::string& name, int width, int height)
        : name_(name), width_(width), height_(height),
          pixels_(static_cast<size_t>(width) * height, ColorRGBA(0, 0, 0, 0)),
          visible_(true), opacity_(1.0f) {}

    const std::string& name() const { return name_; }
    bool isVisible() const { return visible_; }
    void setVisible(bool v) { visible_ = v; }

    float opacity() const { return opacity_; }
    void setOpacity(float op) { opacity_ = ColorRGBA::clamp01(op); }

    void fill(const ColorRGBA& c) {
        std::fill(pixels_.begin(), pixels_.end(), c);
    }

    void applyBrightnessContrast(float brightness, float contrast) {
        for (auto& px : pixels_) {
            float r = ((px.r - 0.5f) * contrast + 0.5f) + brightness;
            float g = ((px.g - 0.5f) * contrast + 0.5f) + brightness;
            float b = ((px.b - 0.5f) * contrast + 0.5f) + brightness;
            px.r = ColorRGBA::clamp01(r);
            px.g = ColorRGBA::clamp01(g);
            px.b = ColorRGBA::clamp01(b);
        }
    }

    void applyInvert() {
        for (auto& px : pixels_) {
            px.r = 1.0f - px.r;
            px.g = 1.0f - px.g;
            px.b = 1.0f - px.b;
        }
    }

    void applyGrayscale() {
        for (auto& px : pixels_) {
            float lum = 0.299f * px.r + 0.587f * px.g + 0.114f * px.b;
            px.r = px.g = px.b = ColorRGBA::clamp01(lum);
        }
    }

    ColorRGBA pixelAt(size_t idx) const {
        if (idx >= pixels_.size()) return ColorRGBA();
        return pixels_[idx];
    }

    size_t pixelCount() const { return pixels_.size(); }

private:
    std::string name_;
    int width_;
    int height_;
    std::vector<ColorRGBA> pixels_;
    bool visible_;
    float opacity_;
};

} // namespace PhotoEditorPro
class LayerStack {
public:
    LayerStack(int width, int height)
        : width_(width), height_(height), thumbZoneEnabled_(true), loupeEnabled_(true) {}

    void addLayer(const std::string& name) {
        layers_.push_back(std::make_unique<Layer>(name, width_, height_));
    }

    size_t count() const { return layers_.size(); }

    Layer* getLayer(size_t index) {
        if (index >= layers_.size()) return nullptr;
        return layers_[index].get();
    }

    void moveLayer(size_t fromIndex, size_t toIndex) {
        if (fromIndex >= layers_.size() || toIndex >= layers_.size() || fromIndex == toIndex) {
            return;
        }
        auto item = std::move(layers_[fromIndex]);
        layers_.erase(layers_.begin() + static_cast<std::ptrdiff_t>(fromIndex));
        layers_.insert(layers_.begin() + static_cast<std::ptrdiff_t>(toIndex), std::move(item));
    }

    void setThumbZone(bool enabled) { thumbZoneEnabled_ = enabled; }
    bool isThumbZoneEnabled() const { return thumbZoneEnabled_; }

    void setLoupe(bool enabled) { loupeEnabled_ = enabled; }
    bool isLoupeEnabled() const { return loupeEnabled_; }

    ColorRGBA compositePixel(size_t pixelIndex) const {
        ColorRGBA out(0.0f, 0.0f, 0.0f, 0.0f);
        for (const auto& layerPtr : layers_) {
            if (!layerPtr || !layerPtr->isVisible()) continue;
            float alpha = layerPtr->opacity();
            if (alpha <= 0.0f) continue;

            ColorRGBA src = layerPtr->pixelAt(pixelIndex);
            float srcA = ColorRGBA::clamp01(src.a * alpha);
            float invA = 1.0f - srcA;

            out.r = ColorRGBA::clamp01(src.r * srcA + out.r * invA);
            out.g = ColorRGBA::clamp01(src.g * srcA + out.g * invA);
            out.b = ColorRGBA::clamp01(src.b * srcA + out.b * invA);
            out.a = ColorRGBA::clamp01(srcA + out.a * invA);
        }
        return out;
    }

    std::vector<ColorRGBA> renderCanvas() const {
        size_t total = static_cast<size_t>(width_) * height_;
        std::vector<ColorRGBA> result(total);
        for (size_t i = 0; i < total; ++i) {
            result[i] = compositePixel(i);
        }
        return result;
    }

private:
    int width_;
    int height_;
    bool thumbZoneEnabled_;
    bool loupeEnabled_;
    std::vector<std::unique_ptr<Layer>> layers_;
};

} // namespace PhotoEditorPro

int main() {
    using namespace PhotoEditorPro;

    ToolGuide guide;
    std::cout << guide.getTip("selection") << "\n";
    std::cout << guide.getTip("layers") << "\n\n";

    LayerStack editor(1920, 1080);
    editor.addLayer("Background");
    editor.addLayer("Retouch & Color");

    if (Layer* bg = editor.getLayer(0)) {
        bg->fill(ColorRGBA(0.20f, 0.35f, 0.65f, 1.0f));
        bg->applyBrightnessContrast(0.05f, 1.15f);
    }

    if (Layer* top = editor.getLayer(1)) {
        top->fill(ColorRGBA(0.90f, 0.85f, 0.75f, 0.45f));
        top->setOpacity(0.85f);
    }

    auto frame = editor.renderCanvas();
    std::cout << "PhotoEditorPro initialized. Layers: " << editor.count()
              << ", Rendered pixels: " << frame.size()
              << ", ThumbZone: " << (editor.isThumbZoneEnabled() ? "ON" : "OFF")
              << ", Loupe: " << (editor.isLoupeEnabled() ? "ON" : "OFF") << "\n";

    return 0;
}
