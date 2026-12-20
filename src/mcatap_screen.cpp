#include "mcatap_screen.h"

#if !(defined(TILES) || defined(_WIN32))

// ncurses can define some functions as macros, but we need those identifiers
// to be unchanged by the preprocessor, as we use them as function names.
#define NCURSES_NOMACROS
#if !defined(__APPLE__)
#define NCURSES_WIDECHAR 1
#endif
#if defined(__CYGWIN__)
#include <ncurses/curses.h>
#else
#include <curses.h>
#endif

#include <algorithm>
#include <cstdint>
#include <cwchar>

#include "catacharset.h"
#include "wcwidth.h"

namespace mcatap_screen
{

// The game leaves values beyond Unicode in a few cells, which the terminal shows
// as blanks
static constexpr uint32_t last_unicode_code_point = 0x10FFFF;

// Line drawing characters are stored as letters of the alternate character set
static std::string line_drawing_glyph( const wchar_t letter )
{
    switch( letter ) {
        case L'q':
            return "─";
        case L'x':
            return "│";
        case L'l':
            return "┌";
        case L'k':
            return "┐";
        case L'm':
            return "└";
        case L'j':
            return "┘";
        case L't':
            return "├";
        case L'u':
            return "┤";
        case L'w':
            return "┬";
        case L'v':
            return "┴";
        case L'n':
            return "┼";
        default:
            return utf32_to_utf8( static_cast<uint32_t>( letter ) );
    }
}

// The xterm palette has several blacks and near blacks, and some windows paint
// their normal background with one of them
static bool is_black( const short color )
{
    constexpr short color_cube_black = 16;
    constexpr short darkest_gray = 232;
    constexpr short lightest_gray_that_looks_black = 235;
    return color <= COLOR_BLACK || color == color_cube_black ||
           ( color >= darkest_gray && color <= lightest_gray_that_looks_black );
}

static bool has_background_color( const attr_t attributes, const short color_pair )
{
    short foreground = 0;
    short background = 0;
    pair_content( color_pair, &foreground, &background );
    const bool reversed = attributes & A_REVERSE;
    return reversed || !is_black( background );
}

std::optional<std::vector<std::vector<screen_cell>>> read_terminal_rows()
{
    // The terminal is normally brought up to date by the game's key read, which
    // the agent replaces
    refresh();

    // Reading moves the cursor, which ncurses relies on for its next update
    const int cursor_y = getcury( curscr );
    const int cursor_x = getcurx( curscr );

    std::vector<std::vector<screen_cell>> rows( getmaxy( curscr ) );
    for( int y = 0; y < getmaxy( curscr ); y++ ) {
        for( int x = 0; x < getmaxx( curscr ); ) {
            cchar_t cell;
            wchar_t characters[CCHARW_MAX + 1] = {};
            attr_t attributes = 0;
            short color_pair = 0;
            mvwin_wch( curscr, y, x, &cell );
            getcchar( &cell, characters, &attributes, &color_pair, nullptr );

            if( static_cast<uint32_t>( characters[0] ) > last_unicode_code_point ) {
                characters[0] = L' ';
                characters[1] = L'\0';
            }

            std::string glyph;
            for( const wchar_t *c = characters; *c != L'\0'; c++ ) {
                glyph += attributes & A_ALTCHARSET
                         ? line_drawing_glyph( *c )
                         : utf32_to_utf8( static_cast<uint32_t>( *c ) );
            }
            rows[y].push_back( { x, glyph, has_background_color( attributes, color_pair ) } );
            // A wide character covers the next column too
            x += std::max( 1, mk_wcwidth( static_cast<uint32_t>( characters[0] ) ) );
        }
    }

    wmove( curscr, cursor_y, cursor_x );
    return rows;
}

} // namespace mcatap_screen

#else

namespace mcatap_screen
{

std::optional<std::vector<std::vector<screen_cell>>> read_terminal_rows()
{
    return std::nullopt;
}

} // namespace mcatap_screen

#endif
