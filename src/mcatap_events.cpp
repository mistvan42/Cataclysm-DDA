#include "mcatap_events.h"

#include <chrono>
#include <cstddef>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <sstream>

#include "avatar.h"
#include "calendar.h"
#include "cata_variant.h"
#include "event.h"
#include "event_bus.h"
#include "event_subscriber.h"
#include "json.h"
#include "mcatap_export.h"
#include "mcatap_message_overlap.h"
#include "messages.h"

static constexpr int status_interval_turns = 10;
// Long activities pass many turns between two prompts, so look back further than a few lines
static constexpr size_t message_window = 200;
static const std::string main_view_context = "DEFAULTMODE";

static std::ofstream event_file;
static mcatap_events::message_log seen_messages;
static bool was_in_main_view = false;
static int last_status_turn = 0;

static int current_turn()
{
    return to_turns<int>( calendar::turn - calendar::turn_zero );
}

// ISO 8601 UTC with milliseconds, the format of the agent transcripts' timestamps
static std::string utc_timestamp()
{
    const std::chrono::system_clock::time_point now = std::chrono::system_clock::now();
    const std::time_t seconds = std::chrono::system_clock::to_time_t( now );
    const int milliseconds = std::chrono::duration_cast<std::chrono::milliseconds>(
                                 now.time_since_epoch() ).count() % 1000;
    std::ostringstream os;
    os << std::put_time( std::gmtime( &seconds ), "%Y-%m-%dT%H:%M:%S" )
       << '.' << std::setw( 3 ) << std::setfill( '0' ) << milliseconds << 'Z';
    return os.str();
}

template<typename WriteFields>
static void write_record( const char *kind, const WriteFields &write_fields )
{
    if( !event_file.is_open() ) {
        return;
    }
    std::ostringstream line;
    JsonOut record( line );
    record.start_object();
    record.member( "turn", current_turn() );
    record.member( "ts", utc_timestamp() );
    record.member( "kind", kind );
    write_fields( record );
    record.end_object();
    event_file << line.str() << '\n' << std::flush;
}

namespace
{

class event_recorder : public event_subscriber
{
    public:
        using event_subscriber::notify;
        void notify( const cata::event &e ) override {
            write_record( "event", [&e]( JsonOut & record ) {
                record.member( "type", io::enum_to_string( e.type() ) );
                record.member( "data" );
                record.start_object();
                for( const auto &field : e.data() ) {
                    record.member( field.first, field.second.get_string() );
                }
                record.end_object();
            } );
        }
};

} // namespace

static event_recorder recorder;

static void record_new_messages()
{
    const mcatap_events::message_log current = Messages::recent_messages( message_window );
    for( const auto &entry : mcatap_events::new_message_log_entries( seen_messages, current ) ) {
        write_record( "message", [&entry]( JsonOut & record ) {
            record.member( "text", entry.second );
        } );
    }
    seen_messages = current;
}

static void record_status()
{
    const avatar &u = get_avatar();
    write_record( "status", [&u]( JsonOut & record ) {
        record.member( "thirst", u.get_thirst() );
        record.member( "hunger", u.get_hunger() );
        record.member( "sleepiness", u.get_sleepiness() );
        // Already JSON, built by the same code that answers the agent
        record.member( "player" );
        *record.get_stream() << mcatap_export::build_player_json();
        record.set_need_separator();
    } );
    last_status_turn = current_turn();
}

namespace mcatap_events
{

bool init( const std::string &path )
{
    event_file.open( path, std::ios::app );
    if( !event_file.is_open() ) {
        return false;
    }
    get_event_bus().subscribe( &recorder );
    return true;
}

void record_key( const std::string &key, const std::string &context )
{
    write_record( "key", [&]( JsonOut & record ) {
        record.member( "key", key );
        record.member( "context", context );
    } );
}

void record_prompt( const std::string &context )
{
    if( !event_file.is_open() ) {
        return;
    }
    record_new_messages();

    // Only the main view guarantees that there is a character to report on
    const bool in_main_view = context == main_view_context;
    if( in_main_view &&
        ( !was_in_main_view || current_turn() - last_status_turn >= status_interval_turns ) ) {
        record_status();
    }
    was_in_main_view = in_main_view;
}

void record_agent( bool connected )
{
    write_record( "session", [connected]( JsonOut & record ) {
        record.member( "connected", connected );
    } );
}

void shutdown()
{
    if( event_file.is_open() ) {
        get_event_bus().unsubscribe( &recorder );
        event_file.close();
    }
}

} // namespace mcatap_events
