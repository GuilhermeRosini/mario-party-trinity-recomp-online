// The launcher's button that changes the menus' language, in the corner across from the version: a press goes to the
// other one at once and saves it. It is the General tab's Language (src/settings.cpp), for a player who can't yet read the
// menu that has it.
#include "language_button.h"

#include "recompui/config.h"

#include "language.h"

void language_button::add(recompui::LauncherMenu* menu) {
    using namespace recompui;
    // One text for both: in Portuguese it is shown as that language's (src/portuguese.h).
    Button* b = get_current_context().create_element<Button>(menu->get_menu_container(), "Language: English",
        ButtonStyle::Secondary, ButtonSize::Medium);
    b->set_position(Position::Absolute);
    b->set_right(0.0f);
    b->set_bottom(0.0f);
    // Solid, as the buttons over the version are (src/update_page.cpp).
    b->set_background_color(Color{ 0, 0, 0, 160 });
    for (Style* s : { b->get_hover_style(), b->get_focus_style() }) {
        s->set_background_color(Color{ 0, 0, 0, 230 });
        s->set_border_color(theme::color::Text);
    }
    b->add_pressed_callback([] {
        const auto to = language::now() == language::Tongue::English ? language::Tongue::Portuguese
                                                                     : language::Tongue::English;
        recomp::config::Config& general = config::get_general_config();
        general.update_option_value("language", static_cast<uint32_t>(to));
        general.save_config();
    });
}
