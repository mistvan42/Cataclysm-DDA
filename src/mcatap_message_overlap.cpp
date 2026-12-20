#include "mcatap_message_overlap.h"

#include <algorithm>
#include <cstddef>

static std::string without_repeat_count( const std::string &text )
{
    const size_t separator = text.rfind( " x " );
    if( separator == std::string::npos ||
        text.find_first_not_of( "0123456789", separator + 3 ) != std::string::npos ) {
        return text;
    }
    return text.substr( 0, separator );
}

namespace mcatap_events
{

message_log new_message_log_entries( const message_log &previous, const message_log &current )
{
    // Find where the newest lines of `previous` start off `current`
    for( size_t kept = std::min( previous.size(), current.size() ); kept > 0; kept-- ) {
        if( !std::equal( previous.end() - kept, previous.end() - 1, current.begin() ) ) {
            continue;
        }
        const auto &seen = previous.back();
        const auto &now = current[kept - 1];
        if( now == seen ) {
            return message_log( current.begin() + kept, current.end() );
        }
        if( without_repeat_count( now.second ) == without_repeat_count( seen.second ) ) {
            return message_log( current.begin() + kept - 1, current.end() );
        }
    }
    return current;
}

} // namespace mcatap_events
