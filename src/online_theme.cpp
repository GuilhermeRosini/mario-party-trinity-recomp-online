// The look of Multiplayer Online's pages (online_theme.h). The pictures are shapes, drawn once into small images as
// the first page opens; the toolkit's own gradients, borders and labels make the rest.
#include "launcher_art.h"
#include "online_theme.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <tuple>
#include <utility>
#include <vector>

#include "RmlUi/Core/StyleSheetSpecification.h"
#include "recompui/recompui.h"
#include "ultramodern/ultramodern.hpp"
#include "elements/ui_image.h"

#include "language.h"

namespace {
    using namespace recompui;
    using online_theme::Colour;
    using online_theme::Picture;

    // ---- the pictures: shapes on a square of 0 to 1, each a distance (below 0 is inside) ----

    constexpr int SIZE = 160;

    struct Ink { float r, g, b; };

    constexpr Ink ink(uint32_t rgb) {
        return { float(rgb >> 16 & 255) / 255.0f, float(rgb >> 8 & 255) / 255.0f, float(rgb & 255) / 255.0f };
    }
    Ink mix(Ink a, Ink b, float t) {
        t = std::clamp(t, 0.0f, 1.0f);
        return { a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t };
    }

    float box(float x, float y, float cx, float cy, float half_w, float half_h, float round) {
        const float dx = std::abs(x - cx) - half_w + round, dy = std::abs(y - cy) - half_h + round;
        return std::hypot(std::max(dx, 0.0f), std::max(dy, 0.0f)) + std::min(std::max(dx, dy), 0.0f) - round;
    }
    float ellipse(float x, float y, float cx, float cy, float rx, float ry) {
        const float px = x - cx, py = y - cy;
        const float a = std::hypot(px / rx, py / ry), b = std::hypot(px / (rx * rx), py / (ry * ry));
        return b < 1e-5f ? -std::min(rx, ry) : a * (a - 1.0f) / b;
    }
    float line(float x, float y, float ax, float ay, float bx, float by, float thick) {
        const float vx = bx - ax, vy = by - ay, px = x - ax, py = y - ay;
        const float t = std::clamp((px * vx + py * vy) / std::max(vx * vx + vy * vy, 1e-9f), 0.0f, 1.0f);
        return std::hypot(px - vx * t, py - vy * t) - thick;
    }
    // Five points, the inner ones at `inner` of the outer's way; corners rounded by `round`.
    float star(float x, float y, float cx, float cy, float radius, float inner, float round) {
        float best = 1e9f;
        bool inside = false;
        std::array<std::pair<float, float>, 10> p;
        for (int i = 0; i < 10; i++) {
            const float a = float(i) * 3.14159265f / 5.0f, r = (radius - round) * (i % 2 ? inner : 1.0f);
            p[i] = { cx + r * std::sin(a), cy - r * std::cos(a) };
        }
        for (int i = 0, j = 9; i < 10; j = i++) {
            best = std::min(best, line(x, y, p[i].first, p[i].second, p[j].first, p[j].second, 0.0f));
            if ((p[i].second > y) != (p[j].second > y) &&
                x < (p[j].first - p[i].first) * (y - p[i].second) / (p[j].second - p[i].second) + p[i].first) {
                inside = !inside;
            }
        }
        return (inside ? -best : best) - round;
    }
    float question(float x, float y) {
        float d = 1e9f, ax = 0, ay = 0;
        for (int i = 0; i <= 14; i++) { // from the left, over the top, to under the right
            const float a = 3.14159265f * (1.05f + 1.45f * float(i) / 14.0f);
            const float bx = 0.5f + 0.15f * std::cos(a), by = 0.36f + 0.13f * std::sin(a);
            d = i ? std::min(d, line(x, y, ax, ay, bx, by, 0.055f)) : d;
            ax = bx, ay = by;
        }
        return std::min({ d, line(x, y, ax, ay, 0.5f, 0.60f, 0.055f), ellipse(x, y, 0.5f, 0.755f, 0.065f, 0.065f) });
    }

    class Canvas {
    public:
        // shape(x, y) is the distance, colour(x, y) the ink there.
        template <typename Shape, typename Fill>
        void paint(Shape shape, Fill colour) {
            for (int row = 0; row < SIZE; row++) {
                for (int column = 0; column < SIZE; column++) {
                    const float x = (float(column) + 0.5f) / SIZE, y = (float(row) + 0.5f) / SIZE;
                    const float cover = std::clamp(0.5f - shape(x, y) * SIZE, 0.0f, 1.0f);
                    if (cover <= 0.0f) {
                        continue;
                    }
                    const Ink c = colour(x, y);
                    std::array<float, 4>& p = pixels[size_t(row) * SIZE + column];
                    const float under = p[3] * (1.0f - cover), all = cover + under;
                    p = { (c.r * cover + p[0] * under) / all, (c.g * cover + p[1] * under) / all,
                          (c.b * cover + p[2] * under) / all, all };
                }
            }
        }
        template <typename Shape>
        void paint(Shape shape, Ink colour) {
            paint(shape, [colour](float, float) { return colour; });
        }
        std::vector<char> bytes() const {
            std::vector<char> out;
            out.reserve(pixels.size() * 4);
            for (const auto& p : pixels) {
                for (float v : p) {
                    out.push_back(char(uint8_t(std::lround(std::clamp(v, 0.0f, 1.0f) * 255.0f))));
                }
            }
            return out;
        }

    private:
        std::vector<std::array<float, 4>> pixels = std::vector<std::array<float, 4>>(size_t(SIZE) * SIZE);
    };

    void draw_question_block(Canvas& c) {
        c.paint([](float x, float y) { return box(x, y, 0.5f, 0.5f, 0.48f, 0.48f, 0.12f); }, ink(0x4A2200));
        c.paint([](float x, float y) { return box(x, y, 0.5f, 0.5f, 0.43f, 0.43f, 0.08f); },
            [](float, float y) { return mix(ink(0xFFE263), ink(0xF08A00), y); });
        for (const auto& [px, py] : { std::pair{ 0.17f, 0.17f }, { 0.83f, 0.17f }, { 0.17f, 0.83f }, { 0.83f, 0.83f } }) {
            c.paint([px, py](float x, float y) { return ellipse(x, y, px, py, 0.04f, 0.04f); }, ink(0x8A4300));
        }
        c.paint([](float x, float y) { return question(x - 0.035f, y - 0.035f); }, ink(0x8A4300));
        c.paint(question, ink(0xFFFFFF));
    }

    void draw_pipe(Canvas& c) {
        const auto green = [](float left, float right) {
            return [left, right](float x, float) {
                const float t = (x - left) / (right - left);
                return t < 0.28f ? mix(ink(0x138A2B), ink(0xB4FF8C), t / 0.28f) : mix(ink(0xB4FF8C), ink(0x0B6B20), (t - 0.28f) / 0.5f);
            };
        };
        c.paint([](float x, float y) { return box(x, y, 0.5f, 0.68f, 0.38f, 0.30f, 0.04f); }, ink(0x06300F));
        c.paint([](float x, float y) { return box(x, y, 0.5f, 0.67f, 0.33f, 0.26f, 0.02f); }, green(0.17f, 0.83f));
        c.paint([](float x, float y) { return box(x, y, 0.5f, 0.24f, 0.48f, 0.21f, 0.07f); }, ink(0x06300F));
        c.paint([](float x, float y) { return box(x, y, 0.5f, 0.24f, 0.43f, 0.16f, 0.04f); }, green(0.07f, 0.93f));
    }

    void eyes(Canvas& c, float middle, float apart, float half) {
        c.paint([=](float x, float y) {
            return std::min(line(x, y, 0.5f - apart, middle - half, 0.5f - apart, middle + half, 0.032f),
                line(x, y, 0.5f + apart, middle - half, 0.5f + apart, middle + half, 0.032f));
        }, ink(0x141428));
    }

    void draw_star(Canvas& c) {
        c.paint([](float x, float y) { return star(x, y, 0.5f, 0.53f, 0.51f, 0.56f, 0.09f); }, ink(0x5A2D00));
        c.paint([](float x, float y) { return star(x, y, 0.5f, 0.53f, 0.45f, 0.56f, 0.07f); },
            [](float, float y) { return mix(ink(0xFFF38A), ink(0xFFB300), y); });
        eyes(c, 0.52f, 0.075f, 0.055f);
    }

    void draw_mushroom(Canvas& c, Ink light, Ink dark) {
        const auto cap = [](float x, float y, float grow) {
            return std::max(ellipse(x, y, 0.5f, 0.45f, 0.44f + grow, 0.38f + grow), y - 0.60f - grow);
        };
        c.paint([](float x, float y) { return box(x, y, 0.5f, 0.73f, 0.29f, 0.24f, 0.13f); }, ink(0x141428));
        c.paint([](float x, float y) { return box(x, y, 0.5f, 0.73f, 0.24f, 0.19f, 0.10f); },
            [](float, float y) { return mix(ink(0xFFF6DC), ink(0xE8C48C), (y - 0.6f) / 0.35f); });
        c.paint([cap](float x, float y) { return cap(x, y, 0.05f); }, ink(0x141428));
        c.paint([cap](float x, float y) { return cap(x, y, 0.0f); }, [=](float, float y) { return mix(light, dark, y / 0.6f); });
        c.paint([cap](float x, float y) {
            return std::max(cap(x, y, 0.0f), std::min({ ellipse(x, y, 0.5f, 0.29f, 0.15f, 0.14f),
                ellipse(x, y, 0.11f, 0.45f, 0.11f, 0.13f), ellipse(x, y, 0.89f, 0.45f, 0.11f, 0.13f) }));
        }, ink(0xFFFFFF));
        eyes(c, 0.74f, 0.085f, 0.04f);
    }

    void draw_brick(Canvas& c) {
        c.paint([](float x, float y) { return box(x, y, 0.5f, 0.5f, 0.48f, 0.48f, 0.08f); }, ink(0x2A0E05));
        for (int row = 0; row < 3; row++) {
            for (int i = 0; i < 3; i++) {
                const float left = std::max(0.06f, (row % 2 ? -0.16f : 0.06f) + float(i) * 0.45f);
                const float right = std::min(0.94f, (row % 2 ? -0.16f : 0.06f) + float(i) * 0.45f + 0.41f);
                const float middle = 0.195f + float(row) * 0.305f;
                if (right - left > 0.05f) {
                    c.paint([=](float x, float y) { return box(x, y, (left + right) / 2, middle, (right - left) / 2, 0.125f, 0.025f); },
                        [=](float, float y) { return mix(ink(0xE9854A), ink(0xA8431A), (y - middle + 0.125f) / 0.25f); });
                }
            }
        }
    }

    void draw_coin(Canvas& c) {
        c.paint([](float x, float y) { return ellipse(x, y, 0.5f, 0.5f, 0.38f, 0.48f); }, ink(0x5A2D00));
        c.paint([](float x, float y) { return ellipse(x, y, 0.5f, 0.5f, 0.33f, 0.43f); },
            [](float x, float y) { return mix(ink(0xFFF08A), ink(0xF2A200), (x + y) / 2); });
        c.paint([](float x, float y) { return box(x, y, 0.53f, 0.5f, 0.085f, 0.25f, 0.03f); }, ink(0xA86200));
        c.paint([](float x, float y) { return box(x, y, 0.5f, 0.5f, 0.075f, 0.24f, 0.03f); }, ink(0xFFFBD0));
    }

    void draw_bot(Canvas& c) {
        c.paint([](float x, float y) { return std::min(line(x, y, 0.5f, 0.12f, 0.5f, 0.3f, 0.035f),
            ellipse(x, y, 0.5f, 0.12f, 0.10f, 0.10f)); }, ink(0x141428));
        c.paint([](float x, float y) { return ellipse(x, y, 0.5f, 0.12f, 0.06f, 0.06f); }, ink(0xFF4B3E));
        c.paint([](float x, float y) { return box(x, y, 0.5f, 0.60f, 0.48f, 0.15f, 0.07f); }, ink(0x141428));
        c.paint([](float x, float y) { return box(x, y, 0.5f, 0.59f, 0.40f, 0.35f, 0.12f); }, ink(0x141428));
        c.paint([](float x, float y) { return box(x, y, 0.5f, 0.59f, 0.35f, 0.30f, 0.09f); },
            [](float, float y) { return mix(ink(0xDDE6F2), ink(0x8492AC), (y - 0.29f) / 0.6f); });
        c.paint([](float x, float y) { return box(x, y, 0.5f, 0.53f, 0.27f, 0.13f, 0.07f); }, ink(0x141428));
        c.paint([](float x, float y) { return std::min(ellipse(x, y, 0.38f, 0.53f, 0.06f, 0.06f),
            ellipse(x, y, 0.62f, 0.53f, 0.06f, 0.06f)); }, ink(0x5CF0FF));
        c.paint([](float x, float y) { return line(x, y, 0.38f, 0.77f, 0.62f, 0.77f, 0.025f); }, ink(0x141428));
    }

    void draw_keyboard(Canvas& c) {
        c.paint([](float x, float y) { return box(x, y, 0.5f, 0.52f, 0.49f, 0.31f, 0.08f); }, ink(0x141428));
        c.paint([](float x, float y) { return box(x, y, 0.5f, 0.52f, 0.44f, 0.26f, 0.05f); },
            [](float, float y) { return mix(ink(0xDDE6F2), ink(0x8492AC), (y - 0.26f) / 0.52f); });
        const auto key = [&c](float cx, float cy, float half_w, Ink face) {
            c.paint([=](float x, float y) { return box(x, y, cx, cy, half_w, 0.062f, 0.02f); }, ink(0x141428));
            c.paint([=](float x, float y) { return box(x, y, cx, cy - 0.008f, half_w - 0.014f, 0.044f, 0.015f); }, face);
        };
        for (int row = 0; row < 2; row++) {
            for (int i = 0; i < 5; i++) {
                key(0.18f + 0.16f * float(i), 0.36f + 0.155f * float(row), 0.068f, ink(row == 0 && i == 1 ? 0xFFD630 : 0xFFFFFF));
            }
        }
        key(0.18f, 0.67f, 0.068f, ink(0x5CD642));
        key(0.5f, 0.67f, 0.228f, ink(0x4AA6FF));
        key(0.82f, 0.67f, 0.068f, ink(0xFF5A48));
    }

    void draw_controller(Canvas& c) {
        const auto body = [](float x, float y, float grow) {
            return std::min({ box(x, y, 0.5f, 0.42f, 0.34f + grow, 0.17f + grow, 0.15f),
                line(x, y, 0.22f, 0.45f, 0.13f, 0.72f, 0.105f + grow), line(x, y, 0.78f, 0.45f, 0.87f, 0.72f, 0.105f + grow) });
        };
        c.paint([body](float x, float y) { return body(x, y, 0.045f); }, ink(0x141428));
        c.paint([body](float x, float y) { return body(x, y, 0.0f); },
            [](float, float y) { return mix(ink(0xF4F7FC), ink(0x8E9BB4), (y - 0.25f) / 0.55f); });
        c.paint([](float x, float y) { return std::min(box(x, y, 0.27f, 0.39f, 0.085f, 0.03f, 0.01f),
            box(x, y, 0.27f, 0.39f, 0.03f, 0.085f, 0.01f)); }, ink(0x141428));
        for (const auto& [px, py, colour] : { std::tuple{ 0.73f, 0.325f, 0x5CD642u }, { 0.795f, 0.39f, 0xFF5A48u },
                 { 0.73f, 0.455f, 0x4AA6FFu }, { 0.665f, 0.39f, 0xFFD630u } }) {
            c.paint([px, py](float x, float y) { return ellipse(x, y, px, py, 0.036f, 0.036f); }, ink(colour));
        }
        for (float px : { 0.39f, 0.61f }) {
            c.paint([px](float x, float y) { return ellipse(x, y, px, 0.53f, 0.068f, 0.068f); }, ink(0x141428));
            c.paint([px](float x, float y) { return ellipse(x, y, px, 0.52f, 0.042f, 0.042f); }, ink(0x5C6688));
        }
    }

    // A name starting with '?' reaches the queued images as it is (the engine's src/launcher_background.cpp).
    std::string source(Picture which) { return "?/online/" + std::to_string(int(which)); }

    void draw_pictures() {
        static bool drawn = false;
        if (std::exchange(drawn, true)) {
            return;
        }
        const auto add = [](Picture which, auto draw) {
            Canvas c;
            draw(c);
            queue_image_from_bytes_rgba32(source(which), c.bytes(), SIZE, SIZE);
        };
        const auto mushroom = [](uint32_t light, uint32_t dark) {
            return [=](Canvas& c) { draw_mushroom(c, ink(light), ink(dark)); };
        };
        add(Picture::QuestionBlock, draw_question_block);
        add(Picture::Pipe, draw_pipe);
        add(Picture::Star, draw_star);
        add(Picture::OneUp, mushroom(0x6BE04B, 0x178A2A));
        add(Picture::Brick, draw_brick);
        add(Picture::Coin, draw_coin);
        add(Picture::Bot, draw_bot);
        add(Picture::Player1, mushroom(0xFF5A48, 0xC80F1A));
        add(Picture::Player2, mushroom(0x54A8FF, 0x1546C8));
        add(Picture::Player3, mushroom(0x6BE04B, 0x178A2A));
        add(Picture::Player4, mushroom(0xFFE04A, 0xE09000));
        add(Picture::Keyboard, draw_keyboard);
        add(Picture::Controller, draw_controller);
    }

    // ---- the pages' styles ----

    constexpr Color WHITE{ 255, 255, 255, 255 }, YELLOW{ 255, 214, 48, 255 }, GOOD{ 140, 255, 120, 255 };
    constexpr float BUTTON_HEIGHT = 76.0f;

    struct Outline : Style {
        explicit Outline(const char* effect) {
            Rml::PropertyDictionary properties;
            Rml::StyleSheetSpecification::ParsePropertyDeclaration(properties, "font-effect", effect);
            for (const auto& [id, property] : properties.GetProperties()) {
                set_property(id, property);
            }
        }
    };

    void outline(Element* element, bool big) {
        static Outline thin("outline(2dp #0a0a28)"), thick("outline(5dp #0a0a28)");
        element->add_style(big ? &thick : &thin, "online_outline");
        element->set_style_enabled("online_outline", true);
    }

    // face, and edge: the border, thicker below, as a key's or a block's.
    struct Shades { Color face, edge; };
    Shades shades(Colour colour) {
        switch (colour) {
            case Colour::Red: return { { 226, 32, 38, 255 }, { 112, 0, 14, 255 } };
            case Colour::Green: return { { 38, 168, 52, 255 }, { 4, 76, 20, 255 } };
            case Colour::Blue: return { { 36, 104, 232, 255 }, { 8, 30, 116, 255 } };
            case Colour::Yellow: return { { 246, 168, 0, 255 }, { 134, 68, 0, 255 } };
            default: return { { 92, 102, 136, 255 }, { 34, 40, 66, 255 } };
        }
    }
    Color lighter(Color c) {
        const auto up = [](uint8_t v) { return uint8_t(std::min(255, int(v) + 40)); };
        return { up(c.r), up(c.g), up(c.b), c.a };
    }

    // The light on the upper half of a button or a card. (The toolkit's gradients would cover the borders.)
    void gloss(Element* parent, float high, float round) {
        Container* g = get_current_context().create_element<Container>(parent, FlexDirection::Row, JustifyContent::Center);
        g->set_position(Position::Absolute);
        g->set_top(3.0f);
        g->set_left(4.0f);
        g->set_right(4.0f);
        g->set_height(high);
        g->set_border_radius(round);
        g->set_decorator_vertical_gradient(Color{ 255, 255, 255, 110 }, Color{ 255, 255, 255, 20 });
        g->set_pointer_events(PointerEvents::None);
    }

    Label* label(Element* parent, const std::string& text, float size, Color color) {
        Label* l = get_current_context().create_element<Label>(parent, text, theme::Typography::LabelMD);
        l->set_font_size(size);
        l->set_line_height(size * 1.15f);
        l->set_letter_spacing(size * 0.04f);
        l->set_color(color);
        return l;
    }
}

void online_theme::colour_menus() {
    using theme::color;
    using theme::set_theme_color;
    set_theme_color(color::Background1, Color{ 10, 20, 78, 255 });
    set_theme_color(color::Background2, Color{ 14, 27, 96, 255 });
    set_theme_color(color::Background3, Color{ 28, 48, 146, 255 });
    set_theme_color(color::ModalOverlay, Color{ 20, 36, 118, 236 });
    set_theme_color(color::BGShadow, Color{ 6, 12, 64, 96 });
    set_theme_color(color::BGShadow2, Color{ 10, 20, 78, 184 });
    set_theme_color(color::Primary, Color{ 128, 184, 255, 255 }); // to be read on the blue
    set_theme_color(color::Secondary, Color{ 255, 214, 48, 255 });
    set_theme_color(color::SecondaryD, Color{ 236, 162, 18, 255 });
    set_theme_color(color::BorderSoft, Color{ 140, 170, 255, 90 });
    set_theme_color(color::Border, Color{ 140, 170, 255, 150 });
    set_theme_color(color::BGOverlay, Color{ 60, 96, 220, 60 });
    // Over a running game a modal keeps showing the game.
    register_modal_backdrop([]() -> const char* { return ultramodern::is_game_started() ? nullptr : launcher_art::background_name(); });
}

void online_theme::dress(Element* page) {
    draw_pictures();
    ContextId context = get_current_context();
    page->set_overflow(Overflow::Hidden);
    // The launcher's, as it lays it out (src/launcher.cpp).
    Image* back = context.create_element<Image>(page, launcher_art::background_name());
    back->set_position(Position::Absolute);
    back->set_top(50.0f, Unit::Percent);
    back->set_left(50.0f, Unit::Percent);
    back->set_height(100.0f, Unit::Percent);
    back->set_width_auto();
    back->set_min_width(100.0f, Unit::Percent);
    back->set_translate_2D(-50.0f, -50.0f, Unit::Percent);
    outline(page, false);
}

void online_theme::title(Element* parent, const std::string& text) {
    static constexpr std::array<Color, 4> colours = { Color{ 255, 74, 60, 255 }, Color{ 255, 214, 48, 255 },
        Color{ 92, 214, 66, 255 }, Color{ 74, 166, 255, 255 } };
    Container* line = get_current_context().create_element<Container>(parent, FlexDirection::Row, JustifyContent::Center);
    line->set_align_items(AlignItems::Center);
    line->set_width(100.0f, Unit::Percent);
    line->set_padding(6.0f);
    line->set_flex_shrink(0.0f);
    outline(line, true);
    int n = 0;
    // A letter each, in the menus' language (a letter alone has no translation): one with an accent is several bytes.
    const std::string shown = language::of(text);
    for (size_t at = 0, next; at < shown.size(); at = next) {
        next = at + 1;
        while (next < shown.size() && (uint8_t(shown[next]) & 0xC0) == 0x80) {
            next++;
        }
        if (shown[at] == ' ') {
            Container* gap = get_current_context().create_element<Container>(line, FlexDirection::Row, JustifyContent::Center);
            gap->set_width(26.0f);
            continue;
        }
        Label* l = label(line, language::as_is(shown.substr(at, next - at)), 72.0f, colours[size_t(n) % colours.size()]);
        l->set_translate_2D(0.0f, n % 2 ? 4.0f : -4.0f);
        l->set_rotation(n % 2 ? 4.0f : -4.0f);
        n++;
    }
}

Element* online_theme::window(Element* parent) {
    Container* w = get_current_context().create_element<Container>(parent, FlexDirection::Column, JustifyContent::FlexStart);
    w->set_width(100.0f, Unit::Percent);
    w->set_align_items(AlignItems::Center);
    w->set_padding(26.0f);
    w->set_gap(16.0f);
    w->set_border_width(5.0f);
    w->set_border_radius(28.0f);
    w->set_border_color(YELLOW);
    w->set_background_color(Color{ 20, 36, 118, 236 });
    w->set_flex_shrink(0.0f);
    return w;
}

Element* online_theme::picture(Element* parent, Picture which, float size) {
    draw_pictures();
    Image* i = get_current_context().create_element<Image>(parent, source(which));
    i->set_width(size);
    i->set_height(size);
    i->set_flex_shrink(0.0f);
    i->set_pointer_events(PointerEvents::None);
    return i;
}

Button* online_theme::button(Element* parent, const std::string& text, Colour colour, Picture which,
                             std::function<void()> pressed) {
    const Shades s = shades(colour), grey = shades(Colour::Grey);
    Button* b = get_current_context().create_element<Button>(parent, language::to_do(text), ButtonStyle::Primary);
    b->add_pressed_callback(std::move(pressed));
    b->set_height(BUTTON_HEIGHT);
    b->set_min_height(BUTTON_HEIGHT);
    b->set_max_height(BUTTON_HEIGHT);
    b->set_flex_shrink(0.0f);
    b->set_white_space(WhiteSpace::Nowrap); // a button is one line high
    b->set_border_width(3.0f);
    b->set_border_bottom_width(9.0f);
    b->set_border_color(s.edge);
    b->set_background_color(s.face);
    b->set_color(WHITE);
    for (Style* over : { b->get_hover_style(), b->get_focus_style() }) {
        over->set_border_color(over == b->get_hover_style() ? s.edge : WHITE);
        over->set_background_color(lighter(s.face));
        over->set_color(WHITE);
    }
    for (Style* off : { b->get_disabled_style(), b->get_hover_disabled_style() }) {
        off->set_border_color(grey.edge);
        off->set_background_color(grey.face);
        off->set_color(Color{ 200, 206, 224, 255 });
    }
    gloss(b, 28.0f, 9.0f);
    if (which != Picture::None) {
        Element* i = picture(b, which, 52.0f);
        i->set_position(Position::Absolute);
        i->set_left(14.0f);
        i->set_top(6.0f);
        b->set_padding_left(82.0f);
        b->set_padding_right(which == Picture::Brick ? 30.0f : 82.0f);
    }
    return b;
}

TextInput* online_theme::input(Element* parent, const std::string& value, float width) {
    TextInput* t = get_current_context().create_element<TextInput>(parent);
    t->set_width(width);
    t->set_text(value);
    t->set_background_color(Color{ 8, 14, 52, 255 });
    t->set_border_width(3.0f);
    t->set_border_color(Color{ 140, 170, 255, 255 });
    t->set_padding(12.0f);
    t->set_color(WHITE);
    return t;
}

Element* online_theme::cards(Element* parent) {
    Container* r = get_current_context().create_element<Container>(parent, FlexDirection::Row, JustifyContent::Center);
    r->set_width(100.0f, Unit::Percent);
    r->set_align_items(AlignItems::Stretch);
    r->set_gap(16.0f);
    return r;
}

online_theme::Card online_theme::card(Element* cards, int seat, bool bot, const std::string& name, const std::string& tag,
                                      const std::string& state) {
    static constexpr std::array<Colour, 4> colours = { Colour::Red, Colour::Blue, Colour::Green, Colour::Yellow };
    return card(cards, bot ? Colour::Grey : colours[size_t(seat) % 4],
        bot ? Picture::Bot : Picture(int(Picture::Player1) + seat % 4), bot ? name : language::as_is(name), tag, state);
}

online_theme::Card online_theme::card(Element* cards, Colour colour, Picture which, const std::string& name,
                                      const std::string& tag, const std::string& state) {
    const Shades s = shades(colour);
    Container* c = get_current_context().create_element<Container>(cards, FlexDirection::Column, JustifyContent::FlexStart);
    c->set_flex(1.0f, 1.0f, 0.0f);
    c->set_max_width(270.0f);
    c->set_align_items(AlignItems::Center);
    c->set_padding(12.0f);
    c->set_gap(4.0f);
    c->set_border_width(4.0f);
    c->set_border_radius(20.0f);
    c->set_border_color(colour == Colour::Grey ? Color{ 170, 180, 205, 255 } : WHITE);
    c->set_background_color(s.face);
    c->set_position(Position::Relative);
    c->set_overflow(Overflow::Hidden);
    gloss(c, 52.0f, 14.0f);
    picture(c, which, 88.0f)->set_position(Position::Relative);
    label(c, name, 28.0f, WHITE)->set_text_align(TextAlign::Center);
    if (!tag.empty()) {
        label(c, tag, 20.0f, YELLOW);
    }
    Card out;
    out.box = c;
    out.state = label(c, state, 20.0f, WHITE);
    out.state->set_text_align(TextAlign::Center);
    return out;
}

void online_theme::set_state(const Card& card, const std::string& state, bool good) {
    card.state->set_text(state);
    card.state->set_color(good ? GOOD : YELLOW);
}
