#include "mcp_hook.h"

#include <cstdlib>
#include <string>

#include "mcp_context.h"
#include "mcp_export.h"
#include "mcp_input.h"
#include "mcp_socket.h"

// Minimal JSON field extraction (avoids pulling in a JSON library dependency).
// Expects: {"type":"value",...}  — extracts the value for a given key.
static std::string json_get_string( const std::string &json, const std::string &key )
{
    std::string search = "\"" + key + "\":\"";
    size_t pos = json.find( search );
    if( pos == std::string::npos ) {
        return "";
    }
    pos += search.size();
    size_t end = json.find( '"', pos );
    if( end == std::string::npos ) {
        return "";
    }
    return json.substr( pos, end - pos );
}

static int json_get_int( const std::string &json, const std::string &key )
{
    std::string search = "\"" + key + "\":";
    size_t pos = json.find( search );
    if( pos == std::string::npos ) {
        return 0;
    }
    pos += search.size();
    return std::atoi( json.c_str() + pos );
}

namespace mcp_hook
{

static bool active = false;

bool init()
{
    const char *env_path = std::getenv( "MCP_SOCKET_PATH" );
    std::string socket_path = env_path ? env_path : "/tmp/mcp_cdda.sock";

    if( !mcp_socket::init( socket_path ) ) {
        return false;
    }

    active = true;
    return true;
}

bool is_active()
{
    return active;
}

bool process_turn()
{
    if( !active ) {
        return false;
    }

    // Accept a client if we don't have one yet
    if( !mcp_socket::has_client() ) {
        // Non-blocking check: try to accept, but don't block the game
        // For now, we block — the agent should connect before game starts
        if( !mcp_socket::accept_client() ) {
            return false;
        }
    }

    // Receive the agent's request
    std::string request = mcp_socket::recv_json();
    if( request.empty() ) {
        // Client disconnected
        return false;
    }

    std::string type = json_get_string( request, "type" );

    // Dispatch based on request type
    std::string response;
    if( type == "get_state" ) {
        response = mcp_export::get_state();
    } else if( type == "get_creatures" ) {
        response = mcp_export::get_creatures();
    } else if( type == "get_inventory" ) {
        response = mcp_export::get_inventory();
    } else if( type == "get_messages" ) {
        int count = json_get_int( request, "count" );
        if( count <= 0 ) {
            count = 10;
        }
        response = mcp_export::get_messages( count );
    } else if( type == "get_tile" ) {
        int x = json_get_int( request, "x" );
        int y = json_get_int( request, "y" );
        response = mcp_export::get_tile( x, y );
    } else if( type == "get_ground_items" ) {
        response = mcp_export::get_ground_items();
    } else if( type == "get_context" ) {
        response = mcp_context::to_json();
    } else if( type == "send_key" ) {
        std::string key = json_get_string( request, "key" );
        bool ok = mcp_input::inject_key( key );
        response = ok ? "{\"ok\":true}" : "{\"ok\":false,\"error\":\"unknown key\"}";
        if( ok ) {
            // Send response, then return true so game processes the injected key
            mcp_socket::send_json( response );
            return true;
        }
    } else {
        response = "{\"error\":\"unknown request type: " + type + "\"}";
    }

    mcp_socket::send_json( response );

    // Observation requests don't advance the game — loop back for more
    return process_turn();
}

void shutdown()
{
    active = false;
    mcp_socket::shutdown();
}

} // namespace mcp_hook
