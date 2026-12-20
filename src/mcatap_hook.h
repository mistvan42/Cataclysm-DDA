#pragma once
#ifndef CATA_SRC_MCATAP_HOOK_H
#define CATA_SRC_MCATAP_HOOK_H

class input_context;
struct input_event;
enum class keyboard_mode;

/**
 * MCATAP Hook — main integration point for agent mode.
 *
 * When agent mode is enabled (via MCATAP_AGENT_MODE env var),
 * the agent communicates with the game at every input prompt via
 * next_input_event(). Asking the agent means:
 *   1. Accepts a client connection if needed
 *   2. Sends current screen context + available actions
 *   3. Handles observation requests (get_state, get_inventory, etc.)
 *   4. Waits for the agent's key command
 *   5. Injects the commanded keystroke into the input queue
 *
 * The hook fires in input_context::handle_input(), so the agent
 * participates in every input prompt — main game, menus, prompts.
 */
namespace mcatap_hook
{

/// Initialize agent mode. Call once at program start.
/// Reads MCATAP_SOCKET_PATH env var (default: /tmp/mcatap_cdda.sock).
/// Returns true if socket was created and is listening.
bool init();

/// Check if agent mode is active (socket listening or client connected).
bool is_active();

/// The next input of a screen in agent mode, replacing the terminal read.
/// Screens that poll with a timeout first get a few timeouts after each key, so they
/// redraw; otherwise the agent is sent the screen context and asked for a key.
/// Falls back to the terminal if no agent can be accepted.
input_event next_input_event( input_context &ctxt, keyboard_mode preferred_keyboard_mode );

/// Shut down agent mode. Call on game exit.
void shutdown();

} // namespace mcatap_hook

#endif // CATA_SRC_MCATAP_HOOK_H
