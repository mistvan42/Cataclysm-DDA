#pragma once
#ifndef CATA_SRC_MCATAP_EVENTS_H
#define CATA_SRC_MCATAP_EVENTS_H

#include <string>

/**
 * MCATAP Events — writes what happens in the game to a JSONL file, one record per line.
 *
 * Records every event on the game's event bus, the keys the agent sends, new message log
 * lines and, every few turns, the player's status. Each record carries the game turn and
 * the wall clock time, and is flushed at once, so a killed game loses nothing.
 */
namespace mcatap_events
{

/// Open `path` for appending and start listening to game events.
/// Returns false if the file cannot be opened.
bool init( const std::string &path );

/// A key the agent sent, and the screen it was sent on.
void record_key( const std::string &key, const std::string &context );

/// The game waits for input on the screen `context`: record new messages, and the player's
/// status when it is due.
void record_prompt( const std::string &context );

/// An agent connected or disconnected.
void record_agent( bool connected );

/// Stop listening and close the file.
void shutdown();

} // namespace mcatap_events

#endif // CATA_SRC_MCATAP_EVENTS_H
