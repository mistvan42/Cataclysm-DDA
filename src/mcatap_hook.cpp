#include "mcatap_hook.h"

#include <cstdlib>
#include <sstream>
#include <string>
#include <vector>

#include "input.h"
#include "input_context.h"
#include "input_enums.h"
#include "mcatap_context.h"
#include "mcatap_events.h"
#include "mcatap_export.h"
#include "mcatap_input.h"
#include "mcatap_socket.h"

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
    os << "{\"context\":\"" << ctxt.mcatap_get_category() << "\"";
    os << ",\"registered_actions\":[";
    const std::vector<std::string> &actions = ctxt.mcatap_get_registered_actions();
    for( size_t i = 0; i < actions.size(); i++ ) {
        if( i > 0 ) {
            os << ",";
        }
        os << "\"" << actions[i] << "\"";
    }
    os << "]}";
    return os.str();
}

namespace mcatap_hook
{

static bool active = false;

bool init()
{
    // Before the socket: an agent must not play a game that cannot keep the record it was asked for
    const char *event_log_path = std::getenv( "MCATAP_EVENT_LOG" );
    if( event_log_path && !mcatap_events::init( event_log_path ) ) {
        return false;
    }

    const char *env_path = std::getenv( "MCATAP_SOCKET_PATH" );
    std::string socket_path = env_path ? env_path : "/tmp/mcatap_cdda.sock";

    if( !mcatap_socket::init( socket_path ) ) {
        return false;
    }

    active = true;
    return true;
}

bool is_active()
{
    return active;
}

static void disconnect_agent()
{
    mcatap_socket::close_client();
    mcatap_events::record_agent( false );
}

static void process_input_request( input_context &ctxt )
{
    mcatap_events::record_prompt( ctxt.mcatap_get_category() );

    // Outer loop: re-accept clients that disconnect without sending a key.
    // Without this, a disconnect would fall through to terminal input and
    // block the game forever in headless/agent mode.
    while( true ) {
        if( !mcatap_socket::has_client() ) {
            if( !mcatap_socket::accept_client() ) {
                return;
            }
            mcatap_events::record_agent( true );
        }

        // Auto-send current screen state so the agent knows where it is
        std::string screen_state = build_screen_state( ctxt );
        if( !mcatap_socket::send_json( screen_state ) ) {
            disconnect_agent();
            continue;
        }

        bool got_key = false;

        // Request loop: agent can query state before sending a key
        while( true ) {
            std::string request = mcatap_socket::recv_json();
            if( request.empty() ) {
                disconnect_agent();
                break;
            }

            std::string type = json_get_string( request, "type" );

            std::string response;
            if( type == "send_key" ) {
                std::string key = json_get_string( request, "key" );
                mcatap_events::record_key( key, ctxt.mcatap_get_category() );
                bool ok = mcatap_input::inject_key( key );
                response = ok ? "{\"ok\":true}" : "{\"ok\":false,\"error\":\"unknown key\"}";
                mcatap_socket::send_json( response );
                got_key = true;
                break;
            } else if( type == "get_state" ) {
                response = mcatap_export::get_state();
            } else if( type == "get_creatures" ) {
                response = mcatap_export::get_creatures();
            } else if( type == "get_inventory" ) {
                response = mcatap_export::get_inventory();
            } else if( type == "get_messages" ) {
                int count = json_get_int( request, "count" );
                if( count <= 0 ) {
                    count = 10;
                }
                response = mcatap_export::get_messages( count );
            } else if( type == "get_tile" ) {
                int x = json_get_int( request, "x" );
                int y = json_get_int( request, "y" );
                response = mcatap_export::get_tile( x, y );
            } else if( type == "get_ground_items" ) {
                response = mcatap_export::get_ground_items();
            } else if( type == "get_context" ) {
                response = mcatap_context::to_json();
            } else if( type == "get_screen_text" ) {
                response = mcatap_export::get_screen_text();
            } else if( type == "get_screen" ) {
                response = build_screen_state( ctxt );
            } else {
                response = "{\"error\":\"unknown request type: " + type + "\"}";
            }

            mcatap_socket::send_json( response );
        }

        if( got_key ) {
            return;
        }
        // Client disconnected without sending a key — loop back and re-accept
    }
}

input_event next_input_event( input_context &ctxt, keyboard_mode preferred_keyboard_mode )
{
    if( inp_mngr.get_timeout() > 0 && mcatap_input::consume_idle_poll() ) {
        input_event idle_poll;
        idle_poll.type = input_event_t::timeout;
        return idle_poll;
    }
    if( !mcatap_input::has_queued_input() ) {
        // A zero timeout only asks whether a key is already waiting, as a running
        // activity does every turn. Answering "no" lets the activity finish.
        if( inp_mngr.get_timeout() == 0 ) {
            input_event no_key;
            no_key.type = input_event_t::timeout;
            return no_key;
        }
        process_input_request( ctxt );
    }
    if( mcatap_input::has_queued_input() ) {
        return mcatap_input::pop_queued_input_event();
    }
    return inp_mngr.get_input_event( preferred_keyboard_mode );
}

void shutdown()
{
    active = false;
    mcatap_socket::shutdown();
    mcatap_events::shutdown();
}

} // namespace mcatap_hook
