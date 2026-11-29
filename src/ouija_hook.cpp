#include "ouija_hook.h"

#include <cstdlib>
#include <sstream>
#include <string>
#include <vector>

#include "input_context.h"
#include "ouija_context.h"
#include "ouija_export.h"
#include "ouija_input.h"
#include "ouija_socket.h"

// Minimal JSON field extraction (avoids pulling in a JSON library dependency).
static std::string json_get_string( const std::string &json, const std::string &key )
{
    // Try both "key":"val" and "key": "val" (with optional space after colon)
    std::string search = "\"" + key + "\":\"";
    size_t pos = json.find( search );
    if( pos == std::string::npos ) {
        search = "\"" + key + "\": \"";
        pos = json.find( search );
        if( pos == std::string::npos ) {
            return "";
        }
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
    // Skip optional whitespace after colon
    while( pos < json.size() && json[pos] == ' ' ) {
        pos++;
    }
    return std::atoi( json.c_str() + pos );
}

// Build JSON for current screen context and available actions
static std::string build_screen_state( input_context &ctxt )
{
    std::ostringstream os;
    os << "{\"context\":\"" << ctxt.ouija_get_category() << "\"";
    os << ",\"registered_actions\":[";
    const std::vector<std::string> &actions = ctxt.ouija_get_registered_actions();
    for( size_t i = 0; i < actions.size(); i++ ) {
        if( i > 0 ) {
            os << ",";
        }
        os << "\"" << actions[i] << "\"";
    }
    os << "]}";
    return os.str();
}

namespace ouija_hook
{

static bool active = false;

bool init()
{
    const char *env_path = std::getenv( "OUIJA_SOCKET_PATH" );
    std::string socket_path = env_path ? env_path : "/tmp/ouija_cdda.sock";

    if( !ouija_socket::init( socket_path ) ) {
        return false;
    }

    active = true;
    return true;
}

bool is_active()
{
    return active;
}

void process_input_request( input_context &ctxt )
{
    if( !active ) {
        return;
    }

    // Outer loop: re-accept clients that disconnect without sending a key.
    // Without this, a disconnect would fall through to terminal input and
    // block the game forever in headless/agent mode.
    while( true ) {
        if( !ouija_socket::has_client() ) {
            if( !ouija_socket::accept_client() ) {
                return;
            }
        }

        // Auto-send current screen state so the agent knows where it is
        std::string screen_state = build_screen_state( ctxt );
        if( !ouija_socket::send_json( screen_state ) ) {
            ouija_socket::close_client();
            continue;
        }

        bool got_key = false;

        // Request loop: agent can query state before sending a key
        while( true ) {
            std::string request = ouija_socket::recv_json();
            if( request.empty() ) {
                ouija_socket::close_client();
                break;
            }

            std::string type = json_get_string( request, "type" );

            std::string response;
            if( type == "send_key" ) {
                std::string key = json_get_string( request, "key" );
                bool ok = ouija_input::inject_key( key );
                response = ok ? "{\"ok\":true}" : "{\"ok\":false,\"error\":\"unknown key\"}";
                ouija_socket::send_json( response );
                got_key = true;
                break;
            } else if( type == "get_state" ) {
                response = ouija_export::get_state();
            } else if( type == "get_creatures" ) {
                response = ouija_export::get_creatures();
            } else if( type == "get_inventory" ) {
                response = ouija_export::get_inventory();
            } else if( type == "get_messages" ) {
                int count = json_get_int( request, "count" );
                if( count <= 0 ) {
                    count = 10;
                }
                response = ouija_export::get_messages( count );
            } else if( type == "get_tile" ) {
                int x = json_get_int( request, "x" );
                int y = json_get_int( request, "y" );
                response = ouija_export::get_tile( x, y );
            } else if( type == "get_ground_items" ) {
                response = ouija_export::get_ground_items();
            } else if( type == "get_context" ) {
                response = ouija_context::to_json();
            } else if( type == "get_screen" ) {
                response = build_screen_state( ctxt );
            } else {
                response = "{\"error\":\"unknown request type: " + type + "\"}";
            }

            ouija_socket::send_json( response );
        }

        if( got_key ) {
            return;
        }
        // Client disconnected without sending a key — loop back and re-accept
    }
}

void shutdown()
{
    active = false;
    ouija_socket::shutdown();
}

} // namespace ouija_hook
