#pragma once
#ifndef CATA_SRC_MCATAP_HOOK_H
#define CATA_SRC_MCATAP_HOOK_H

class input_context;

/**
 * MCATAP Hook — main integration point for agent mode.
 *
 * When agent mode is enabled (via MCATAP_AGENT_MODE env var),
 * the agent communicates with the game at every input prompt via
 * process_input_request(). This function:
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

/// Process an input request at any screen. Called from handle_input()
/// when agent mode is active and no key is queued.
/// Sends screen context to agent, handles queries, receives key command.
/// The key is queued via mcatap_input — caller reads it from the queue.
void process_input_request( input_context &ctxt );

/// Shut down agent mode. Call on game exit.
void shutdown();

} // namespace mcatap_hook

#endif // CATA_SRC_MCATAP_HOOK_H
