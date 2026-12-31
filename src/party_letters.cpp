// The letters of the menus' titles and other large texts, as the games' logo has them: wooden, red, green and violet by
// turns, with a dark outline, a golden side and a white rim. The font is the program's own (fonts/, tools/party_font.py).
//
// recompui gives it to every text of a large typography (runtime-patches/letters.patch), with the font effects below. They
// are drawn by size, not in fixed pixels as RmlUi's own outline is, so a letter looks the same at any size of window.
#include "party_letters.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <string>
#include <vector>

#include "online_theme.h"
#include "recompui/recompui.h"

#include "RmlUi/Core.h"
#include "RmlUi/Core/FontEffect.h"
#include "RmlUi/Core/FontEffectInstancer.h"
#include "RmlUi/Core/FontGlyph.h"

namespace {
    // Of the font's size.
    constexpr float INK = 0.05f, SIDE = 0.085f, LEAN = 0.02f, RIM = 0.045f, GRAIN = 0.12f;

    enum class Part { Rim, Side, Ink, Grain };

    // How far each pixel is from the letter, squared, along one row or column (Felzenszwalb and Huttenlocher's).
    void nearest(float* f, int n, int step, std::vector<float>& was, std::vector<int>& at, std::vector<float>& from) {
        constexpr float FAR = 1e12f;
        for (int i = 0; i < n; i++) {
            was[i] = f[i * step];
        }
        int k = 0;
        at[0] = 0;
        from[0] = -FAR;
        from[1] = FAR;
        for (int q = 1; q < n; q++) {
            float s;
            do {
                const int r = at[k];
                s = ((was[q] + float(q) * q) - (was[r] + float(r) * r)) / (2.0f * (q - r));
            } while (s <= from[k] && --k >= 0);
            k++;
            at[k] = q;
            from[k] = s;
            from[k + 1] = FAR;
        }
        k = 0;
        for (int q = 0; q < n; q++) {
            while (from[k + 1] < q) {
                k++;
            }
            f[q * step] = float(q - at[k]) * (q - at[k]) + was[at[k]];
        }
    }

    class Letter : public Rml::FontEffect {
    public:
        Letter(Part part, float size) : part(part), size(size) {
            SetLayer(part == Part::Grain ? Layer::Front : Layer::Back);
        }

        bool HasUniqueTexture() const override { return true; }

        bool GetGlyphMetrics(Rml::Vector2i& origin, Rml::Vector2i& dimensions, const Rml::FontGlyph& glyph) const override {
            if (!glyph.bitmap_data || dimensions.x * dimensions.y <= 0 || (part == Part::Grain && em() < 34.0f)) {
                return false; // the wood's lines would only blur a small letter
            }
            const Shape s = shape();
            origin.x -= s.pad;
            origin.y -= s.pad;
            dimensions.x += 2 * s.pad + (int)std::ceil(s.across);
            dimensions.y += 2 * s.pad + (int)std::ceil(s.down);
            return true;
        }

        void GenerateGlyphTexture(Rml::byte* out, Rml::Vector2i dimensions, int stride, const Rml::FontGlyph& glyph) const override {
            // The window may have changed size since the metrics were asked for: the box given is what there is.
            const Shape s = shape();
            const int w = dimensions.x, h = dimensions.y;
            if (w <= 0 || h <= 0 || glyph.color_format != Rml::ColorFormat::A8) {
                return;
            }
            const auto cover = [&](int x, int y) {
                x -= s.pad, y -= s.pad;
                return x >= 0 && y >= 0 && x < glyph.bitmap_dimensions.x && y < glyph.bitmap_dimensions.y
                    ? glyph.bitmap_data[y * glyph.bitmap_dimensions.x + x] / 255.0f : 0.0f;
            };
            std::vector<float> a((size_t)w * h);
            for (int y = 0; y < h; y++) {
                for (int x = 0; x < w; x++) {
                    float& v = a[(size_t)y * w + x];
                    if (part == Part::Grain) {
                        const float line = (y + x * 0.5f) / (GRAIN * em()), in = line - std::floor(line);
                        v = cover(x, y) * std::clamp((0.42f - std::abs(in - 0.5f) * 2.0f) * 3.0f, 0.0f, 1.0f);
                        continue;
                    }
                    const int steps = (int)std::ceil(s.down); // the letter drawn along its side
                    for (int i = 0; i <= steps; i++) {
                        const float part_way = steps ? float(i) / steps : 0.0f;
                        v = std::max(v, cover(x - (int)std::lround(s.across * part_way), y - i));
                    }
                }
            }
            if (part != Part::Grain) {
                for (float& v : a) {
                    v = v <= 0.0f ? 1e6f : v >= 1.0f ? 0.0f : std::max(0.0f, 0.5f - v) * std::max(0.0f, 0.5f - v);
                }
                const size_t n = (size_t)std::max(w, h) + 2;
                std::vector<float> was(n), from(n);
                std::vector<int> at(n);
                for (int x = 0; x < w; x++) {
                    nearest(&a[x], h, w, was, at, from);
                }
                for (int y = 0; y < h; y++) {
                    nearest(&a[(size_t)y * w], w, 1, was, at, from);
                }
                for (float& v : a) {
                    v = std::clamp(s.out + 0.5f - std::sqrt(v), 0.0f, 1.0f);
                }
            }
            for (int y = 0; y < h; y++) {
                for (int x = 0; x < w; x++) {
                    std::fill_n(out + y * stride + x * 4, 4, (Rml::byte)std::lround(a[(size_t)y * w + x] * 255.0f));
                }
            }
        }

        // The logo's three colours by turns; a text shown darker (an option without the focus) has them darker.
        bool GetLetterColour(int letter, Rml::ColourbPremultiplied& colour) const override {
            if (part != Part::Ink) {
                return false;
            }
            static constexpr std::array<std::array<int, 3>, 3> COLOURS = { { { 255, 72, 32 }, { 96, 214, 84 }, { 158, 164, 255 } } };
            const float light = std::max({ colour.red, colour.green, colour.blue }) / 255.0f;
            const float shown = colour.alpha / 255.0f, k = std::clamp(1.25f * light - 0.25f * shown, 0.3f * shown, shown);
            const std::array<int, 3>& c = COLOURS[size_t(letter) % COLOURS.size()];
            colour = Rml::ColourbPremultiplied(Rml::byte(c[0] * k), Rml::byte(c[1] * k), Rml::byte(c[2] * k), colour.alpha);
            return true;
        }

    private:
        struct Shape {
            float out, across, down; // the outline's width, and where the side goes
            int pad;
        };

        float em() const {
            Rml::Context* context = Rml::GetNumContexts() > 0 ? Rml::GetContext(0) : nullptr;
            return std::max(size * (context ? context->GetDensityIndependentPixelRatio() : 1.0f), 1.0f);
        }

        Shape shape() const {
            const float e = em();
            Shape s{};
            if (part != Part::Grain) {
                s.out = std::max(INK * e, 1.0f) + (part == Part::Rim ? std::max(RIM * e, 1.0f) : 0.0f);
            }
            if (part == Part::Rim || part == Part::Side) {
                s.across = LEAN * e;
                s.down = SIDE * e;
            }
            s.pad = (int)std::ceil(s.out) + (part == Part::Grain ? 0 : 1);
            return s;
        }

        Part part;
        float size;
    };

    // "letter-ink(36 #2c1060)"
    class Instancer : public Rml::FontEffectInstancer {
    public:
        explicit Instancer(Part part) : part(part) {
            size = RegisterProperty("size", "28", true).AddParser("number").GetId();
            colour = RegisterProperty("color", "white", false).AddParser("color").GetId();
            RegisterShorthand("font-effect", "size, color", Rml::ShorthandType::FallThrough);
        }

        Rml::SharedPtr<Rml::FontEffect> InstanceFontEffect(const Rml::String&, const Rml::PropertyDictionary& properties) override {
            auto effect = Rml::MakeShared<Letter>(part, properties.GetProperty(size)->Get<float>());
            effect->SetColour(properties.GetProperty(colour)->Get<Rml::Colourb>());
            return effect;
        }

    private:
        Part part;
        Rml::PropertyId size, colour;
    };

    // The font-effect of a text this large. Asked for once the menus are being made, when RmlUi is there.
    std::string effects(float size) {
        static Instancer rim(Part::Rim), side(Part::Side), ink(Part::Ink), grain(Part::Grain);
        static const bool registered = [] {
            Rml::Factory::RegisterFontEffectInstancer("letter-rim", &rim);
            Rml::Factory::RegisterFontEffectInstancer("letter-side", &side);
            Rml::Factory::RegisterFontEffectInstancer("letter-ink", &ink);
            Rml::Factory::RegisterFontEffectInstancer("letter-grain", &grain);
            return true;
        }();
        (void)registered;
        const std::string n = std::to_string((int)size);
        return "letter-rim(" + n + " #ffffff), letter-side(" + n + " #eca012), letter-ink(" + n + " #2a1464), letter-grain(" + n +
            " #1c0c4a70)";
    }
}

void party_letters::begin() {
    recompui::register_extra_font("PartyLetters.ttf");
    recompui::register_title_letters("Party Letters", 36.0f, effects);
    online_theme::colour_menus();
}
