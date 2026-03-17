#include "mcatap_socket.h"

#include <cerrno>
#include <cstring>
#include <string>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>

namespace mcatap_socket
{

static int server_fd = -1;
static int client_fd = -1;
static std::string recv_buffer;

bool init( const std::string &path )
{
    // Clean up any stale socket file
    ::unlink( path.c_str() );

    server_fd = ::socket( AF_UNIX, SOCK_STREAM, 0 );
    if( server_fd < 0 ) {
        return false;
    }

    struct sockaddr_un addr;
    std::memset( &addr, 0, sizeof( addr ) );
    addr.sun_family = AF_UNIX;
    std::strncpy( addr.sun_path, path.c_str(), sizeof( addr.sun_path ) - 1 );

    if( ::bind( server_fd, reinterpret_cast<struct sockaddr *>( &addr ), sizeof( addr ) ) < 0 ) {
        ::close( server_fd );
        server_fd = -1;
        return false;
    }

    if( ::listen( server_fd, 1 ) < 0 ) {
        ::close( server_fd );
        server_fd = -1;
        return false;
    }

    return true;
}

bool accept_client()
{
    if( server_fd < 0 ) {
        return false;
    }
    client_fd = ::accept( server_fd, nullptr, nullptr );
    if( client_fd < 0 ) {
        return false;
    }
    recv_buffer.clear();
    return true;
}

bool has_client()
{
    return client_fd >= 0;
}

bool send_json( const std::string &json_str )
{
    if( client_fd < 0 ) {
        return false;
    }
    std::string msg = json_str + "\n";
    const char *data = msg.c_str();
    size_t remaining = msg.size();
    while( remaining > 0 ) {
        ssize_t sent = ::send( client_fd, data, remaining, MSG_NOSIGNAL );
        if( sent <= 0 ) {
            close_client();
            return false;
        }
        data += sent;
        remaining -= sent;
    }
    return true;
}

std::string recv_json()
{
    if( client_fd < 0 ) {
        return "";
    }

    // Check if we already have a complete line in the buffer
    while( true ) {
        size_t newline_pos = recv_buffer.find( '\n' );
        if( newline_pos != std::string::npos ) {
            std::string line = recv_buffer.substr( 0, newline_pos );
            recv_buffer.erase( 0, newline_pos + 1 );
            return line;
        }

        char buf[4096];
        ssize_t n = ::recv( client_fd, buf, sizeof( buf ), 0 );
        if( n <= 0 ) {
            close_client();
            return "";
        }
        recv_buffer.append( buf, n );
    }
}

void close_client()
{
    if( client_fd >= 0 ) {
        ::close( client_fd );
        client_fd = -1;
        recv_buffer.clear();
    }
}

void shutdown()
{
    close_client();
    if( server_fd >= 0 ) {
        ::close( server_fd );
        server_fd = -1;
    }
}

} // namespace mcatap_socket
