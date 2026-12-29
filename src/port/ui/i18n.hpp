// The menu's text in the console's language (i18n.cpp).
#pragma once

#include <string_view>

namespace partyboard::ui {

// 0 English, 1 German, 2 French, 3 Spanish, 4 Italian: the console's language when the game has it.
int ui_language() noexcept;
// The text in that language, looked up by its English wording; the English text when there is none.
std::string_view tr(std::string_view en) noexcept;

} // namespace partyboard::ui
