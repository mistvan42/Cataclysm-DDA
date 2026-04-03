#pragma once
#ifndef CATA_SRC_OUIJA_CONTEXT_H
#define CATA_SRC_OUIJA_CONTEXT_H

#include <string>

/**
 * Ouija Context — reports what screen/mode the game is currently in.
 *
 * The middleware uses this to know whether keystrokes will go to the
 * main game, an inventory menu, a crafting screen, or a yes/no prompt.
 */
namespace ouija_context
{

/// Get the current input context category string.
/// Examples: "DEFAULTMODE", "INVENTORY", "CRAFTING", etc.
std::string get_context();

/// Set the current context (called by the game when context changes).
void set_context( const std::string &ctx );

/// Get the current player activity description (empty if idle).
std::string get_activity();

/// Build JSON representation of current context.
std::string to_json();

} // namespace ouija_context

#endif // CATA_SRC_OUIJA_CONTEXT_H
