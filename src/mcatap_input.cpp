#include "mcatap_input.h"

#include <map>
#include <queue>
#include <string>

#include "cata_imgui.h"
#include "input.h"
#include "input_enums.h"
#include "ui_manager.h"

namespace mcatap_input
{

// Frames a screen needs to show a new window, focus it and read the key.
static constexpr int idle_polls_per_key = 3;

static const std::map<std::string, int> named_keys = {
    { "ENTER", '\n' }, { "enter", '\n' },
    { "ESCAPE", 27 }, { "escape", 27 }, { "ESC", 27 },
    { "TAB", '\t' }, { "tab", '\t' },
    { "SPACE", ' ' }, { "space", ' ' },
    { "UP", KEY_UP }, { "DOWN", KEY_DOWN }, { "LEFT", KEY_LEFT }, { "RIGHT", KEY_RIGHT },
    { "PAGE_UP", KEY_PPAGE }, { "PAGE_DOWN", KEY_NPAGE },
    { "HOME", KEY_HOME }, { "END", KEY_END }, { "BACKTAB", KEY_BTAB },
};

static std::queue<int> key_queue;
static int idle_polls_owed = 0;

bool inject_key( const std::string &key )
{
    if( key.empty() ) {
        return false;
    }

    // Single character — use its ASCII value directly
    if( key.size() == 1 ) {
        key_queue.push( static_cast<int>( key[0] ) );
        return true;
    }

    const auto named = named_keys.find( key );
    if( named != named_keys.end() ) {
        key_queue.push( named->second );
        return true;
    }

    // Multi-character sequence — queue each character
    for( char c : key ) {
        key_queue.push( static_cast<int>( c ) );
    }
    return true;
}

bool has_queued_input()
{
    return !key_queue.empty();
}

bool consume_idle_poll()
{
    if( idle_polls_owed == 0 ) {
        return false;
    }
    idle_polls_owed--;
    return true;
}

input_event pop_queued_input_event()
{
    const int key = key_queue.front();
    key_queue.pop();
    if( key_queue.empty() ) {
        idle_polls_owed = idle_polls_per_key;
    }

    input_event event( key, input_event_t::keyboard_char );
    // Hotkey checks (e.g. main menu) read the text field.
    if( key > 0 && key < 127 ) {
        event.text = std::string( 1, static_cast<char>( key ) );
    }
#if !defined(TILES)
    // ImGui widgets receive keys through this call, not through input_context.
    imclient->process_input( &event );
#endif
    return event;
}

} // namespace mcatap_input
