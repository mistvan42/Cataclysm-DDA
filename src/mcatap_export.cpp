#include "mcatap_export.h"

#include <sstream>
#include <string>
#include <vector>

#include "avatar.h"
#include "bodypart.h"
#include "calendar.h"
#include "character.h"
#include "character_attire.h"
#include "color.h"
#include "creature_tracker.h"
#include "display.h"
#include "game.h"
#include "item.h"
#include "item_location.h"
#include "map.h"
#include "mapdata.h"
#include "mcatap_screen.h"
#include "messages.h"
#include "monster.h"
#include "mtype.h"
#include "npc.h"

// Simple JSON string escaping
static std::string json_escape( const std::string &s )
{
    std::string out;
    out.reserve( s.size() + 8 );
    for( char c : s ) {
        switch( c ) {
            case '"':
                out += "\\\"";
                break;
            case '\\':
                out += "\\\\";
                break;
            case '\n':
                out += "\\n";
                break;
            case '\r':
                out += "\\r";
                break;
            case '\t':
                out += "\\t";
                break;
            default:
                out += c;
        }
    }
    return out;
}

// Color name from nc_color (simplified mapping)
static std::string color_name( const nc_color &col )
{
    if( col == c_black ) {
        return "black";
    }
    if( col == c_red ) {
        return "red";
    }
    if( col == c_green ) {
        return "green";
    }
    if( col == c_brown ) {
        return "brown";
    }
    if( col == c_blue ) {
        return "blue";
    }
    if( col == c_magenta ) {
        return "magenta";
    }
    if( col == c_cyan ) {
        return "cyan";
    }
    if( col == c_light_gray ) {
        return "light_gray";
    }
    if( col == c_dark_gray ) {
        return "dark_gray";
    }
    if( col == c_light_red ) {
        return "light_red";
    }
    if( col == c_light_green ) {
        return "light_green";
    }
    if( col == c_yellow ) {
        return "yellow";
    }
    if( col == c_light_blue ) {
        return "light_blue";
    }
    if( col == c_pink ) {
        return "pink";
    }
    if( col == c_light_cyan ) {
        return "light_cyan";
    }
    if( col == c_white ) {
        return "white";
    }
    return "white";
}

// Build a JSON position object
static std::string json_pos( int x, int y, int z )
{
    std::ostringstream os;
    os << "{\"x\":" << x << ",\"y\":" << y << ",\"z\":" << z << "}";
    return os.str();
}

// Build grid JSON by reading map terrain directly
static std::string build_grid_json()
{
    map &here = get_map();
    const avatar &u = get_avatar();
    const tripoint_bub_ms pos = u.pos_bub();

    // Use a view size matching typical terminal (TERRAIN_WINDOW_WIDTH/HEIGHT)
    // but capped at reasonable defaults
    const int radius = 30; // ~60x60 view, covers standard viewport
    const int min_x = pos.x() - radius;
    const int min_y = pos.y() - radius;
    const int max_x = pos.x() + radius;
    const int max_y = pos.y() + radius;
    const int width = max_x - min_x + 1;
    const int height = max_y - min_y + 1;

    here.update_visibility_cache( pos.z() );
    const auto &visibility_cache = here.get_cache_ref( pos.z() ).visibility_cache;
    const visibility_variables &vis_vars = here.get_visibility_variables_cache();

    std::ostringstream os;
    os << "{\"width\":" << width << ",\"height\":" << height;
    os << ",\"origin\":" << json_pos( min_x, min_y, pos.z() );
    os << ",\"cells\":[";

    for( int y = min_y; y <= max_y; y++ ) {
        if( y > min_y ) {
            os << ",";
        }
        os << "[";
        for( int x = min_x; x <= max_x; x++ ) {
            if( x > min_x ) {
                os << ",";
            }
            tripoint_bub_ms p( x, y, pos.z() );

            // Default: unexplored/dark
            std::string ch = " ";
            std::string fg = "black";

            if( here.inbounds( p ) ) {
                const lit_level lighting = visibility_cache[p.x()][p.y()];
                const visibility_type vis = here.get_visibility( lighting, vis_vars );

                if( vis == visibility_type::CLEAR ) {
                    // Player position
                    if( x == pos.x() && y == pos.y() ) {
                        ch = "@";
                        fg = "white";
                    } else {
                        const ter_id t = here.ter( p );
                        const furn_id f = here.furn( p );
                        // Use terrain symbol and color
                        ch = std::string( 1, static_cast<char>( t->symbol() ) );
                        fg = color_name( t->color() );
                        // Furniture overrides terrain display
                        if( f != furn_str_id::NULL_ID() ) {
                            ch = std::string( 1, static_cast<char>( f->symbol() ) );
                            fg = color_name( f->color() );
                        }
                    }
                }
            }

            os << "{\"ch\":\"" << json_escape( ch ) << "\",\"fg\":\"" << fg << "\"}";
        }
        os << "]";
    }

    os << "]}";
    return os.str();
}

// Build player status JSON
std::string mcatap_export::build_player_json()
{
    const avatar &u = get_avatar();
    const tripoint_abs_ms abs_pos = u.pos_abs();

    std::ostringstream os;
    os << "{";
    os << "\"position\":" << json_pos( abs_pos.x(), abs_pos.y(), abs_pos.z() );

    // Body part HP
    os << ",\"hp\":[";
    bool first = true;
    for( const bodypart_id &bp : u.get_all_body_parts( get_body_part_flags::only_main ) ) {
        if( !first ) {
            os << ",";
        }
        first = false;
        os << "{\"id\":\"" << bp->id.str() << "\""
           << ",\"cur\":" << u.get_part_hp_cur( bp )
           << ",\"max\":" << u.get_part_hp_max( bp ) << "}";
    }
    os << "]";

    // Stats
    os << ",\"str\":" << u.get_str()
       << ",\"dex\":" << u.get_dex()
       << ",\"int\":" << u.get_int()
       << ",\"per\":" << u.get_per();

    // Stamina
    os << ",\"stamina\":" << u.get_stamina()
       << ",\"stamina_max\":" << u.get_stamina_max();

    // Needs (display text from the same functions the sidebar uses)
    os << ",\"hunger\":\"" << json_escape( display::hunger_text_color( u ).first ) << "\"";
    os << ",\"thirst\":\"" << json_escape( display::thirst_text_color( u ).first ) << "\"";
    os << ",\"fatigue\":\"" << json_escape( display::sleepiness_text_color( u ).first ) << "\"";

    // Pain, morale, speed
    os << ",\"pain\":" << u.get_perceived_pain();
    os << ",\"morale\":" << u.get_morale_level();
    os << ",\"speed\":" << u.get_speed();
    os << ",\"move_cost\":" << u.get_moves();

    // Turn and time
    os << ",\"turn\":" << to_turns<int>( calendar::turn - calendar::turn_zero );
    os << ",\"time\":\"" << json_escape( to_string_time_of_day( calendar::turn ) ) << "\"";

    os << "}";
    return os.str();
}

// Build a single creature JSON object
static std::string build_creature_json( const Creature &critter, const tripoint_bub_ms &player_pos )
{
    const tripoint_abs_ms cpos = critter.pos_abs();
    const tripoint_bub_ms cbub = critter.pos_bub();

    std::string type_id = "unknown";
    std::string name = critter.disp_name();
    std::string attitude = "neutral";

    if( const monster *mon = dynamic_cast<const monster *>( &critter ) ) {
        type_id = mon->type->id.str();
        if( mon->friendly != 0 ) {
            attitude = "friendly";
        } else {
            attitude = "hostile";
        }
    } else if( const npc *np = dynamic_cast<const npc *>( &critter ) ) {
        type_id = "npc";
        attitude = npc_attitude_id( np->get_attitude() );
    }

    int rel_x = cbub.x() - player_pos.x();
    int rel_y = cbub.y() - player_pos.y();

    std::ostringstream os;
    os << "{\"type_id\":\"" << json_escape( type_id ) << "\""
       << ",\"name\":\"" << json_escape( name ) << "\""
       << ",\"position\":" << json_pos( cpos.x(), cpos.y(), cpos.z() )
       << ",\"rel_x\":" << rel_x
       << ",\"rel_y\":" << rel_y
       << ",\"hp_cur\":" << critter.get_hp()
       << ",\"hp_max\":" << critter.get_hp_max()
       << ",\"attitude\":\"" << attitude << "\""
       << "}";
    return os.str();
}

// Build visible creatures JSON
static std::string build_creatures_json()
{
    const avatar &u = get_avatar();
    const map &here = get_map();
    const tripoint_bub_ms player_pos = u.pos_bub();

    std::ostringstream os;
    os << "[";
    bool first = true;

    for( monster &mon : g->all_monsters() ) {
        if( u.sees( here, mon ) ) {
            if( !first ) {
                os << ",";
            }
            first = false;
            os << build_creature_json( mon, player_pos );
        }
    }

    for( npc &guy : g->all_npcs() ) {
        if( u.sees( here, guy ) ) {
            if( !first ) {
                os << ",";
            }
            first = false;
            os << build_creature_json( guy, player_pos );
        }
    }

    os << "]";
    return os.str();
}

// Build messages JSON
static std::string build_messages_json( int count )
{
    const auto msgs = Messages::recent_messages( count );
    std::ostringstream os;
    os << "[";
    bool first = true;
    for( const auto &msg : msgs ) {
        if( !first ) {
            os << ",";
        }
        first = false;
        os << "{\"text\":\"" << json_escape( msg.second )
           << "\",\"type\":\"m_neutral\"}";
    }
    os << "]";
    return os.str();
}

// Build screen context JSON
static std::string build_screen_json()
{
    std::ostringstream os;
    os << "{\"context\":\"DEFAULTMODE\",\"activity\":\"\"}";
    return os.str();
}

// Build item JSON
static std::string build_item_json( const item &it )
{
    std::ostringstream os;
    os << "{\"type_id\":\"" << json_escape( it.typeId().str() ) << "\""
       << ",\"name\":\"" << json_escape( it.tname() ) << "\""
       << ",\"count\":" << it.count()
       << ",\"damage\":" << it.damage()
       << ",\"charges\":" << it.charges
       << "}";
    return os.str();
}

namespace mcatap_export
{

std::string get_state()
{
    std::ostringstream os;
    os << "{";
    os << "\"turn\":" << to_turns<int>( calendar::turn - calendar::turn_zero );
    os << ",\"grid\":" << build_grid_json();
    os << ",\"player\":" << mcatap_export::build_player_json();
    os << ",\"messages\":" << build_messages_json( 10 );
    os << ",\"screen\":" << build_screen_json();
    os << ",\"creatures\":" << build_creatures_json();
    os << "}";
    return os.str();
}

std::string get_creatures()
{
    std::ostringstream os;
    os << "{\"creatures\":" << build_creatures_json() << "}";
    return os.str();
}

std::string get_inventory()
{
    const avatar &u = get_avatar();
    std::ostringstream os;
    os << "{";

    // Wielded item
    if( u.get_wielded_item() ) {
        os << "\"wielded\":" << build_item_json( *u.get_wielded_item() );
    } else {
        os << "\"wielded\":null";
    }

    // Worn items
    os << ",\"worn\":[";
    bool first = true;
    std::vector<const item *> worn_items;
    u.worn.inv_dump( worn_items );
    for( const item *it : worn_items ) {
        if( !first ) {
            os << ",";
        }
        first = false;
        os << build_item_json( *it );
    }
    os << "]";

    // Carried items: everything stored inside the wielded and worn items
    os << ",\"carried\":[";
    first = true;
    u.visit_carried( [&]( const item_location & loc ) {
        if( !loc.has_parent() ) {
            return VisitResponse::NEXT;
        }
        if( !first ) {
            os << ",";
        }
        first = false;
        os << build_item_json( *loc );
        return VisitResponse::NEXT;
    } );
    os << "]";

    os << "}";
    return os.str();
}

std::string get_messages( int count )
{
    std::ostringstream os;
    os << "{\"messages\":" << build_messages_json( count ) << "}";
    return os.str();
}

std::string get_tile( int rel_x, int rel_y )
{
    map &here = get_map();
    const avatar &u = get_avatar();
    const tripoint_bub_ms pos = u.pos_bub();
    const tripoint_bub_ms target( pos.x() + rel_x, pos.y() + rel_y, pos.z() );

    std::ostringstream os;
    os << "{";
    os << "\"position\":" << json_pos( target.x(), target.y(), target.z() );

    const ter_id t = here.ter( target );
    const furn_id f = here.furn( target );

    os << ",\"terrain_id\":\"" << json_escape( t.id().str() ) << "\"";
    os << ",\"terrain_name\":\"" << json_escape( t->name() ) << "\"";

    if( f != furn_str_id::NULL_ID() ) {
        os << ",\"furniture_id\":\"" << json_escape( f.id().str() ) << "\"";
        os << ",\"furniture_name\":\"" << json_escape( f->name() ) << "\"";
    } else {
        os << ",\"furniture_id\":\"\"";
        os << ",\"furniture_name\":\"\"";
    }

    // Items at this tile
    os << ",\"items\":[";
    bool first = true;
    for( const item &it : here.i_at( target ) ) {
        if( !first ) {
            os << ",";
        }
        first = false;
        os << build_item_json( it );
    }
    os << "]";

    // Creature at this tile
    const creature_tracker &creatures = get_creature_tracker();
    const Creature *critter = creatures.creature_at( target, true );
    if( critter ) {
        os << ",\"creature\":" << build_creature_json( *critter, pos );
    } else {
        os << ",\"creature\":null";
    }

    os << ",\"move_cost\":" << here.move_cost( target );
    os << "}";
    return os.str();
}

std::string get_ground_items()
{
    map &here = get_map();
    const avatar &u = get_avatar();
    const tripoint_bub_ms pos = u.pos_bub();

    const int radius = 5; // nearby tiles

    std::ostringstream os;
    os << "{\"ground_items\":[";
    bool first_tile = true;

    for( int dy = -radius; dy <= radius; dy++ ) {
        for( int dx = -radius; dx <= radius; dx++ ) {
            tripoint_bub_ms p( pos.x() + dx, pos.y() + dy, pos.z() );
            if( !here.inbounds( p ) ) {
                continue;
            }
            const auto &items = here.i_at( p );
            if( items.empty() ) {
                continue;
            }

            if( !first_tile ) {
                os << ",";
            }
            first_tile = false;

            os << "{\"position\":" << json_pos( dx, dy, 0 ) << ",\"items\":[";
            bool first_item = true;
            for( const item &it : items ) {
                if( !first_item ) {
                    os << ",";
                }
                first_item = false;
                os << build_item_json( it );
            }
            os << "]}";
        }
    }

    os << "]}";
    return os.str();
}

static std::string trim_trailing_spaces( const std::string &text )
{
    return text.substr( 0, text.find_last_not_of( ' ' ) + 1 );
}

std::string get_screen_text()
{
    const auto rows = mcatap_screen::read_terminal_rows();
    if( !rows ) {
        return "{\"error\":\"screen text needs the terminal build\"}";
    }

    std::ostringstream lines;
    std::ostringstream highlights;
    bool any_highlight = false;
    for( size_t row = 0; row < rows->size(); row++ ) {
        std::string line;
        std::string run;
        int run_column = 0;
        const auto end_run = [&]() {
            const std::string text = trim_trailing_spaces( run );
            if( !text.empty() ) {
                highlights << ( any_highlight ? "," : "" ) << "{\"row\":" << row
                           << ",\"col\":" << run_column
                           << ",\"text\":\"" << json_escape( text ) << "\"}";
                any_highlight = true;
            }
            run.clear();
        };
        for( const mcatap_screen::screen_cell &cell : ( *rows )[row] ) {
            line += cell.glyph;
            if( !cell.highlighted ) {
                end_run();
                continue;
            }
            if( run.empty() ) {
                run_column = cell.column;
            }
            run += cell.glyph;
        }
        end_run();
        lines << ( row > 0 ? "," : "" ) << "\"" << json_escape( trim_trailing_spaces( line ) ) << "\"";
    }

    return "{\"lines\":[" + lines.str() + "],\"highlights\":[" + highlights.str() + "]}";
}

} // namespace mcatap_export
