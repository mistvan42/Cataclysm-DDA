#pragma once
#ifndef CATA_SRC_OUIJA_INPUT_H
#define CATA_SRC_OUIJA_INPUT_H

#include <string>

/**
 * Ouija Input — keystroke injection from agent to game.
 *
 * Converts agent key commands into input_events and queues them
 * for the game's input pipeline. The game processes these exactly
 * as if a human typed them.
 */
namespace ouija_input
{

/// Queue a keystroke for injection. The key is a single character or key name.
/// Returns true if the key was recognized and queued.
bool inject_key( const std::string &key );

/// Check if there are queued keystrokes waiting to be consumed.
bool has_queued_input();

/// Get and remove the next queued key code. Returns -1 if none.
int pop_queued_key();

} // namespace ouija_input

#endif // CATA_SRC_OUIJA_INPUT_H
