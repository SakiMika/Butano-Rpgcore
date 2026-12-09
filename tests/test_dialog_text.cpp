#include <cassert>
#include <cstring>
#include "rpg_dialog_text.h"

int main()
{
    const char* one = "Hello";
    assert(rpg::count_dialog_visible_chars(one, int(std::strlen(one))) == 5);

    const char* vn = "Chào Ritsu!";
    assert(rpg::count_dialog_visible_chars(vn, int(std::strlen(vn))) == 11);

    const char* markup = "A\\n\\e(đỏ)B\nC";
    assert(rpg::count_dialog_visible_chars(markup, int(std::strlen(markup))) == 7);
    int index = 0;
    bool red = false;
    const int size = int(std::strlen(markup));
    assert(rpg::next_dialog_token(markup, size, index, red).type == rpg::dialog_token_type::glyph);
    assert(rpg::next_dialog_token(markup, size, index, red).type == rpg::dialog_token_type::newline);
    auto token = rpg::next_dialog_token(markup, size, index, red);
    assert(token.type == rpg::dialog_token_type::format && red);
    token = rpg::next_dialog_token(markup, size, index, red);
    assert(token.type == rpg::dialog_token_type::glyph && token.bytes == 2 && token.red);
    token = rpg::next_dialog_token(markup, size, index, red);
    assert(token.type == rpg::dialog_token_type::glyph && token.bytes == 3 && token.red);
    token = rpg::next_dialog_token(markup, size, index, red);
    assert(token.type == rpg::dialog_token_type::format && !red);

    const char* incomplete = "A\xE1";
    assert(rpg::count_dialog_visible_chars(incomplete, 2) == 2);
    return 0;
}
