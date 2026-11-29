#pragma once
#ifndef CATA_SRC_MCATAP_SOCKET_H
#define CATA_SRC_MCATAP_SOCKET_H

#include <string>

/**
 * mcatap Socket — Unix domain socket for agent communication.
 *
 * Provides newline-delimited JSON messaging between CDDA and the
 * Python middleware. The game acts as server: it creates the socket,
 * accepts one client connection, then exchanges messages per turn.
 */
namespace mcatap_socket
{

/// Initialize the socket server. Returns true on success.
bool init( const std::string &path = "/tmp/mcatap_cdda.sock" );

/// Accept a client connection (blocking). Returns true if connected.
bool accept_client();

/// Check if a client is currently connected.
bool has_client();

/// Send a JSON string (appends newline). Returns true on success.
bool send_json( const std::string &json_str );

/// Receive one newline-delimited JSON string (blocking). Returns empty on error.
std::string recv_json();

/// Close client connection.
void close_client();

/// Shut down socket server entirely.
void shutdown();

} // namespace mcatap_socket

#endif // CATA_SRC_MCATAP_SOCKET_H
