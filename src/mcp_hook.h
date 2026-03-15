#pragma once
#ifndef CATA_SRC_MCP_HOOK_H
#define CATA_SRC_MCP_HOOK_H

/**
 * MCP Hook — main integration point for agent mode.
 *
 * When agent mode is enabled (via --mcp flag or MCP_AGENT_MODE env var),
 * the game loop calls mcp_hook::process_turn() instead of waiting for
 * keyboard input. This function:
 *   1. Exports current game state as JSON
 *   2. Sends it to the connected agent via socket
 *   3. Waits for the agent's command
 *   4. Injects the commanded keystroke
 *
 * If agent mode is not enabled or no client is connected, all functions
 * are no-ops and the game runs normally.
 */
namespace mcp_hook
{

/// Initialize agent mode. Call once at game start.
/// Reads MCP_SOCKET_PATH env var (default: /tmp/mcp_cdda.sock).
/// Returns true if socket was created and is listening.
bool init();

/// Check if agent mode is active (socket listening or client connected).
bool is_active();

/// Process one agent turn: export state, receive command, inject keys.
/// Called from do_turn.cpp before handle_action().
/// Returns true if a keystroke was injected (game should process it).
/// Returns false if no agent connected or error (game falls through to normal input).
bool process_turn();

/// Shut down agent mode. Call on game exit.
void shutdown();

} // namespace mcp_hook

#endif // CATA_SRC_MCP_HOOK_H
