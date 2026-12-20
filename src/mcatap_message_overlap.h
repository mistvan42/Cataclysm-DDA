#pragma once
#ifndef CATA_SRC_MCATAP_MESSAGE_OVERLAP_H
#define CATA_SRC_MCATAP_MESSAGE_OVERLAP_H

#include <string>
#include <utility>
#include <vector>

// Uses the standard library only, so it can be tested without building the game.
namespace mcatap_events
{

/// Message log entries as the game hands them out: time of day and text, oldest first.
using message_log = std::vector<std::pair<std::string, std::string>>;

/**
 * The entries of `current` that were not in `previous`, two snapshots of the newest lines of
 * the message log. The game merges a repeated message into the newest line and counts it,
 * so a newest line whose count changed is new again.
 */
message_log new_message_log_entries( const message_log &previous, const message_log &current );

} // namespace mcatap_events

#endif // CATA_SRC_MCATAP_MESSAGE_OVERLAP_H
