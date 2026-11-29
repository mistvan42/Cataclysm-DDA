#include "mcatap_input.h"

#include <queue>
#include <string>

namespace mcatap_input
{

static std::queue<int> key_queue;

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

int pop_queued_key()
{
    if( key_queue.empty() ) {
        return -1;
    }
    int k = key_queue.front();
    key_queue.pop();
    return k;
}

} // namespace mcatap_input
