#include "mcatap_input.h"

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

    // Named keys
    if( key == "ENTER" || key == "enter" ) {
        key_queue.push( '\n' );
        return true;
    }
    if( key == "ESCAPE" || key == "escape" || key == "ESC" ) {
        key_queue.push( 27 );
        return true;
    }
    if( key == "TAB" || key == "tab" ) {
        key_queue.push( '\t' );
        return true;
    }
    if( key == "SPACE" || key == "space" ) {
        key_queue.push( ' ' );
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
