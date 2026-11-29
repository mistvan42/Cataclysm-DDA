#include "mcatap_context.h"

#include <string>

#include "avatar.h"
#include "game.h"
#include "player_activity.h"

namespace mcatap_context
{

static std::string current_context = "DEFAULTMODE";

std::string get_context()
{
    return current_context;
}

void set_context( const std::string &ctx )
{
    current_context = ctx;
}

std::string get_activity()
{
    const avatar &u = get_avatar();
    if( u.activity ) {
        return u.activity.id().str();
    }
    return "";
}

std::string to_json()
{
    std::string activity = get_activity();
    return "{\"context\":\"" + current_context + "\",\"activity\":\"" + activity + "\"}";
}

} // namespace mcatap_context
