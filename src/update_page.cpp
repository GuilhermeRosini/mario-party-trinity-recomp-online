// The launcher's button over the version, and the page it opens. The button says "What's New", and once src/updater.cpp
// has found a newer version a large green block takes its place, "Update to the latest version". The page is the same one
// for both, in the online pages' look (src/online_theme.h): what the newest release changed, and over it Update and
// Restart when that is newer than this one, with how far it is.
//
// The launcher looks at every start, with Check for Updates (src/settings.cpp) on. With it off, or started by a
// launcher that updates the program itself, only opening the page looks.
//
// A release's notes are text from the network: every label here gets them through set_text, which escapes them.
#include "update_page.h"

#include <cstdio>
#include <functional>
#include <string>
#include <string_view>
#include <vector>

#include "recompui/recompui.h"
#include "elements/ui_button.h"
#include "elements/ui_container.h"
#include "elements/ui_label.h"
#include "elements/ui_scroll_container.h"
#include "librecomp/game.hpp"
#include "ultramodern/ultramodern.hpp"

#if __has_include("SDL.h")
#include "SDL.h"
#else
#include "SDL2/SDL.h"
#endif

#include "../lib/mario-party-3-recomp/lib/mario-party-engine/src/netplay/ui_ticker.h"
#include "language.h"
#include "online_theme.h"
#include "updater.h"

bool combined_check_for_updates(); // src/settings.cpp

namespace {
    using namespace recompui;
    using updater::Phase;
    using updater::Way;

    // One change of a release, which can have the focus: a pad's way down the page, as only a mouse scrolls it.
    class Note : public Element {
    public:
        Note(ResourceId rid, Element* parent) : Element(rid, parent, Events(EventType::Focus)) {
            set_display(Display::Flex);
            set_flex_direction(FlexDirection::Column);
            set_gap(4.0f);
            set_padding(12.0f);
            set_border_radius(theme::border::radius_sm);
            enable_focus();
            // Its own background too, or the focus's would stay on after it.
            set_background_color(Color{ 0, 0, 0, 0 });
            focus_style.set_background_color(theme::color::Elevated);
            add_style(&focus_style, focus_state);
        }

    protected:
        void process_event(const Event& e) override {
            if (e.type == EventType::Focus) {
                const bool active = std::get<EventFocus>(e.variant).active;
                set_style_enabled(focus_state, active);
                if (active) {
                    scroll_into_view();
                }
            }
        }
        std::string_view get_type_name() override { return "UpdateNote"; }

    private:
        Style focus_style;
    };

    void close_page();

    // The whole page: a pad's B and Escape leave it, as Back does.
    class Sheet : public Element {
    public:
        Sheet(ResourceId rid, Element* parent) : Element(rid, parent, Events(EventType::MenuAction)) {
            set_display(Display::Flex);
            set_flex_direction(FlexDirection::Column);
            set_align_items(AlignItems::Center);
            set_position(Position::Absolute);
            set_top(0.0f);
            set_left(0.0f);
            set_width(100.0f, Unit::Percent);
            set_height(100.0f, Unit::Percent);
            set_background_color(theme::color::Background1);
            online_theme::dress(this);
        }

    protected:
        void process_event(const Event& e) override {
            if (e.type == EventType::MenuAction) {
                const MenuAction action = std::get<EventMenuAction>(e.variant).action;
                if (action == MenuAction::Back || action == MenuAction::Toggle) {
                    close_page();
                }
            }
        }
        std::string_view get_type_name() override { return "UpdateSheet"; }
    };

    struct Page {
        Button* open = nullptr;  // the launcher's, What's New
        Button* offer = nullptr; // and the one in its place when there is a newer version
        bool offers = false;     // looked for one, and changed them if there was
        bool started = false;    // the launcher has drawn once, and looked if it was to

        ContextId ctx = ContextId::null();
        Element* title = nullptr;
        Label* status = nullptr;
        Button* update = nullptr;
        Button* web = nullptr;
        Button* back = nullptr;
        Element* notes = nullptr;
        std::string listed;   // what notes has: a version, and the language it is in
        std::string shown;    // what update_page last showed, so that it only changes when that does
        Phase phase = Phase::Idle; // the one the focus was last placed for
        bool restarting = false;
    };

    Page& page() {
        static Page p;
        return p;
    }

    const updater::Release* newer(const std::vector<updater::Release>& releases) {
        return !releases.empty() && releases.front().newer ? &releases.front() : nullptr;
    }

    // A release's own change list, without the lines every release has over it (what the program is, how to unzip it).
    std::string_view changes(std::string_view notes) {
        const size_t since = notes.find("**Since ");
        if (since == std::string_view::npos) {
            return notes;
        }
        const size_t end = notes.find('\n', since);
        return end == std::string_view::npos ? std::string_view() : notes.substr(end + 1);
    }

    // The same in the menus' language: a release may hold its list in Portuguese too, in a comment, which GitHub's page
    // doesn't show.
    std::string_view changes_to_read(std::string_view notes) {
        constexpr std::string_view OPEN = "<!-- pt-BR", CLOSE = "-->";
        if (language::now() == language::Tongue::Portuguese) {
            const size_t open = notes.find(OPEN);
            const size_t close = open == std::string_view::npos ? open : notes.find(CLOSE, open);
            if (close != std::string_view::npos) {
                return notes.substr(open + OPEN.size(), close - open - OPEN.size());
            }
        }
        return changes(notes);
    }

    // Markdown as plain words: no emphasis or code marks, and a link's text for the link.
    std::string plain(std::string_view s) {
        std::string out;
        for (size_t i = 0; i < s.size(); i++) {
            if (s[i] == '`' || s[i] == '\r' || (s[i] == '*' && i + 1 < s.size() && s[i + 1] == '*')) {
                i += s[i] == '*' ? 1 : 0;
                continue;
            }
            if (s[i] == '[') {
                const size_t close = s.find("](", i);
                const size_t end = close == std::string_view::npos ? close : s.find(')', close);
                if (end != std::string_view::npos && s.substr(i, close - i).find('\n') == std::string_view::npos) {
                    out += plain(s.substr(i + 1, close - i - 1));
                    i = end;
                    continue;
                }
            }
            out += s[i];
        }
        return out;
    }

    void add_release(Element* parent, const updater::Release& r, const std::string& mine) {
        Page& p = page();
        std::string heading = "Version " + r.version;
        if (r.version == mine) {
            heading += " (this one)";
        }
        Label* head = p.ctx.create_element<Label>(parent, heading, theme::Typography::Header3);
        head->set_margin_top(12.0f);
        head->set_color(Color{ 255, 214, 48, 255 });
        std::string_view rest = changes_to_read(r.notes);
        while (!rest.empty()) {
            const size_t end = std::min(rest.find('\n'), rest.size());
            std::string_view line = rest.substr(0, end);
            rest.remove_prefix(std::min(end + 1, rest.size()));
            while (!line.empty() && (line.back() == ' ' || line.back() == '\r')) {
                line.remove_suffix(1);
            }
            if (line.empty()) {
                continue;
            }
            if (line.substr(0, 2) == "- ") {
                line.remove_prefix(2);
            }
            Note* note = p.ctx.create_element<Note>(parent);
            // "**What changed.** The rest of it": the first as the note's own heading.
            if (line.substr(0, 2) == "**") {
                const size_t close = line.find("**", 2);
                if (close != std::string_view::npos) {
                    p.ctx.create_element<Label>(note, plain(line.substr(2, close - 2)), theme::Typography::LabelSM);
                    line.remove_prefix(close + 2);
                    while (!line.empty() && line.front() == ' ') {
                        line.remove_prefix(1);
                    }
                }
            }
            if (!line.empty()) {
                Label* body = p.ctx.create_element<Label>(note, plain(line), theme::Typography::Body);
                body->set_color(Color{ 222, 230, 255, 255 });
            }
        }
    }

    std::string megabytes(uint64_t bytes) {
        return std::to_string((bytes + 500000) / 1000000);
    }

    void show(Element* e, bool shown) {
        // Not display_show(), which makes a flex box a plain block.
        e->set_display(shown ? Display::Flex : Display::None);
    }

    // Once a frame while the page is open.
    void update_page_now() {
        Page& p = page();
        const updater::View v = updater::view();
        const std::string mine = recomp::get_project_version().to_string();

        if (v.phase == Phase::Installed && !p.restarting) {
            p.restarting = true;
            updater::restart();
            mp_netplay_menu::later([] { ultramodern::quit(); });
        }

        const bool known = v.phase != Phase::Looking && v.phase != Phase::Idle && v.phase != Phase::NoAnswer;
        const std::string tongue = std::to_string(int(language::now()));
        const std::string key = tongue + "/" + std::to_string(int(v.phase)) + "/" + megabytes(v.got) + "/" + v.why;
        if (key == p.shown) {
            return;
        }
        p.shown = key;

        const std::vector<updater::Release> releases = known ? updater::releases() : std::vector<updater::Release>();
        const updater::Release* next = newer(releases);
        const bool can = next && updater::way() == Way::Here && !next->archive.empty();
        const bool busy = v.phase == Phase::Downloading || v.phase == Phase::Installing || v.phase == Phase::Installed;

        p.title->clear_children(); // its letters are apart, so it doesn't follow the language by itself
        online_theme::title(p.title, "What's New");
        std::string status;
        switch (v.phase) {
            case Phase::Idle:
            case Phase::Looking:
                status = "Looking for a newer version...";
                break;
            case Phase::NoAnswer:
                status = "Could not look for a newer version: " + v.why + ". You have version " + mine + ".";
                break;
            case Phase::Downloading:
                status = "Downloading: " + megabytes(v.got) + " of " + megabytes(v.size) + " MB";
                break;
            case Phase::Installing:
                status = "Checking the download and putting it in place...";
                break;
            case Phase::Installed:
                status = "Done. Starting the new version...";
                break;
            case Phase::Failed:
                status = v.why + " You still have version " + mine + ", as it was.";
                break;
            case Phase::Looked:
                if (!next) {
                    status = "You have the newest version, " + mine + ".";
                } else if (can) {
                    status = "You have version " + mine + ". Update downloads the new one (" + megabytes(next->size) +
                        " MB), puts it in this one's place and starts it. Your saves, settings, ROMs and mods stay.";
                } else if (updater::way() == Way::Launcher) {
                    status = "You have version " + mine + ". Update it in the launcher you started it from.";
                } else {
                    status = "You have version " + mine + ". The new one is on the release page.";
                }
                break;
        }
        p.status->set_text(status);
        p.status->set_color(v.phase == Phase::Failed || v.phase == Phase::NoAnswer ? theme::color::Warning
            : theme::color::Text);

        show(p.update, can && !busy);
        show(p.web, !busy && next && updater::way() != Way::Launcher && (!can || v.phase == Phase::Failed));
        show(p.back, !busy || v.phase == Phase::Downloading);
        p.back->set_text(v.phase == Phase::Downloading ? "Cancel" : "Back");

        if (known && !releases.empty() && p.listed != tongue + releases.front().version) {
            p.listed = tongue + releases.front().version;
            p.notes->clear_children();
            add_release(p.notes, releases.front(), mine);
        }
        if (v.phase != p.phase && (!busy || v.phase == Phase::Downloading)) {
            // On Update as the page opens and after a failure; on Back after a cancel, and on Cancel, the same button.
            const bool opened = p.phase == Phase::Idle || p.phase == Phase::Looking;
            (can && (opened || v.phase == Phase::Failed) ? p.update : p.back)->focus();
        }
        p.phase = v.phase;
    }

    void close_page() {
        Page& p = page();
        const Phase phase = updater::view().phase;
        if (phase == Phase::Downloading) {
            updater::cancel();
        }
        if (phase == Phase::Downloading || phase == Phase::Installing || phase == Phase::Installed) {
            return;
        }
        if (is_context_shown(p.ctx)) {
            hide_context(p.ctx); // the launcher shows itself again
        }
    }

    void build_page() {
        Page& p = page();
        ContextId prev = try_close_current_context();
        p.ctx = create_context();
        p.ctx.open();
        Sheet* root = p.ctx.create_element<Sheet>(p.ctx.get_root_element());
        Container* body = p.ctx.create_element<Container>(root, FlexDirection::Column, JustifyContent::FlexStart);
        body->set_position(Position::Relative); // over the picture behind the page
        body->set_width(100.0f, Unit::Percent);
        body->set_max_width(1180.0f);
        body->set_height(100.0f, Unit::Percent);
        body->set_padding(32.0f);
        body->set_gap(16.0f);

        using online_theme::Colour;
        using online_theme::Picture;
        p.title = p.ctx.create_element<Container>(body, FlexDirection::Column, JustifyContent::Center);
        p.title->set_flex_shrink(0.0f);
        Element* window = online_theme::window(body);
        window->set_flex(1.0f, 1.0f, 0.0f);
        window->set_min_height(0.0f);
        window->set_align_items(AlignItems::Stretch);
        p.status = p.ctx.create_element<Label>(window, std::string(), theme::Typography::Body);
        p.status->set_flex_shrink(0.0f);
        Container* row = p.ctx.create_element<Container>(window, FlexDirection::Row, JustifyContent::Center);
        row->set_gap(16.0f);
        row->set_flex_shrink(0.0f);
        row->set_as_navigation_container(NavigationType::Horizontal);
        p.update = online_theme::button(row, "Update and Restart", Colour::Green, Picture::OneUp, [] { updater::install(); });
        p.web = online_theme::button(row, "Open the Release Page", Colour::Blue, Picture::None, [] {
            SDL_OpenURL(updater::page().c_str());
        });
        p.back = online_theme::button(row, "Back", Colour::Grey, Picture::None, close_page);
        p.notes = p.ctx.create_element<ScrollContainer>(window, ScrollDirection::Vertical);
        p.ctx.set_autofocus_element(p.back);

        auto* ticker = p.ctx.create_element<mp_netplay_menu::Ticker>(root);
        ticker->tick = update_page_now;
        ticker->queue_update();
        p.ctx.close();
        if (prev != ContextId::null()) {
            prev.open();
        }
    }

    void open_page() {
        Page& p = page();
        updater::look();
        if (p.ctx == ContextId::null()) {
            build_page();
        }
        p.shown.clear();
        p.phase = Phase::Idle;
        hide_context(get_launcher_context_id());
        show_context(p.ctx, "");
    }
}

void update_page::add(LauncherMenu* menu) {
    Page& p = page();
    Element* parent = menu->get_menu_container();
    // Beside the menu's options, which are a list of their own: Left or Right goes from any of them to the button and
    // back, for a pad or the keys.
    parent->set_as_navigation_container(NavigationType::Horizontal);
    parent->set_nav_wrapping(true);
    // A button's own background is nearly clear, which is lost on the launcher's picture: this one's is dark, and with
    // the focus or the mouse it has a white edge.
    p.open = get_current_context().create_element<Button>(parent, "What's New", ButtonStyle::Secondary, ButtonSize::Medium);
    p.open->set_background_color(Color{ 0, 0, 0, 160 });
    for (Style* s : { p.open->get_hover_style(), p.open->get_focus_style() }) {
        s->set_background_color(Color{ 0, 0, 0, 230 });
        s->set_border_color(theme::color::Text);
    }
    p.open->add_pressed_callback(open_page);
    p.offer = online_theme::button(parent, "Update to the latest version", online_theme::Colour::Green,
        online_theme::Picture::OneUp, open_page);
    for (Button* b : { p.open, p.offer }) {
        b->set_position(Position::Absolute);
        b->set_left(0.0f);
        b->set_bottom(52.0f);
    }
    show(p.offer, false);
}

void update_page::tick() {
    Page& p = page();
    if (!p.started) {
        p.started = true;
        if (combined_check_for_updates() && updater::way() != Way::Launcher) {
            updater::look();
        }
    }
    if (p.open && !p.offers && updater::view().phase == Phase::Looked) {
        const std::vector<updater::Release> releases = updater::releases();
        const updater::Release* next = newer(releases);
        if (next && updater::way() != Way::Launcher) {
            const bool focused = get_current_context().get_focused_element() == p.open;
            show(p.offer, true);
            show(p.open, false);
            if (focused) {
                p.offer->focus();
            }
        }
        p.offers = true;
    }
}
