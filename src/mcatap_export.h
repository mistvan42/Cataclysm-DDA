#pragma once
#ifndef CATA_SRC_MCATAP_EXPORT_H
#define CATA_SRC_MCATAP_EXPORT_H

#include <string>

/**
 * MCATAP Export — builds JSON representations of game state.
 *
 * Each function queries live game data (map, avatar, creatures, messages)
 * and returns a JSON string ready to send over the socket.
 *
 * All data is read from the same sources the UI uses — no new game logic.
 */
namespace mcatap_export
{

/// The player's position, hit points, stats and needs.
std::string build_player_json();

/// Full game state: grid + player + creatures + messages + screen context.
std::string get_state();

/// Visible creatures with position, HP, type.
std::string get_creatures();

/// Player inventory summary.
std::string get_inventory();

/// Text shown on the terminal, with the parts drawn on a background color.
std::string get_screen_text();

/// Recent game messages.
std::string get_messages( int count = 10 );

/// Detailed tile info at relative coordinates.
std::string get_tile( int rel_x, int rel_y );

/// Items on the ground near the player.
std::string get_ground_items();

} // namespace mcatap_export

#endif // CATA_SRC_MCATAP_EXPORT_H
