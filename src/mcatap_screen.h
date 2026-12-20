#pragma once
#ifndef CATA_SRC_MCATAP_SCREEN_H
#define CATA_SRC_MCATAP_SCREEN_H

#include <optional>
#include <string>
#include <vector>

/**
 * MCATAP Screen — reads back what the terminal shows.
 *
 * Every window of the game ends up on the terminal, so reading it covers all
 * menus and popups, including ones added to the game later.
 */
namespace mcatap_screen
{

struct screen_cell {
    int column;
    std::string glyph;
    // Drawn on a background color, which is how menus mark the selected entry
    bool highlighted;
};

/// The rows of the terminal as last drawn, or nothing in builds without a terminal.
std::optional<std::vector<std::vector<screen_cell>>> read_terminal_rows();

} // namespace mcatap_screen

#endif // CATA_SRC_MCATAP_SCREEN_H
