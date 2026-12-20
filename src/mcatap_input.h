#pragma once
#ifndef CATA_SRC_MCATAP_INPUT_H
#define CATA_SRC_MCATAP_INPUT_H

#include <string>

struct input_event;

/**
 * MCATAP Input — keystroke injection from agent to game.
 *
 * Converts agent key commands into input_events and queues them
 * for the game's input pipeline. The game processes these exactly
 * as if a human typed them.
 */
namespace mcatap_input
{

/// Queue a keystroke for injection. The key is a single character or key name.
/// Returns true if the key was recognized and queued.
bool inject_key( const std::string &key );

/// Check if there are queued keystrokes waiting to be consumed.
bool has_queued_input();

/// Remove the next queued key and return it as the event a real keypress would produce.
/// Must only be called while input is queued.
input_event pop_queued_input_event();

/// True, once per owed poll, while the screen is still catching up with the last key.
bool consume_idle_poll();

} // namespace mcatap_input

#endif // CATA_SRC_MCATAP_INPUT_H
