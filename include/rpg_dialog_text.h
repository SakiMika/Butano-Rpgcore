#ifndef RPG_DIALOG_TEXT_H
#define RPG_DIALOG_TEXT_H

// Pure C++ UTF-8 + inline color markup scanner (no Butano dependency).
// Supported control sequences: \n or actual newline; \e(red text).
// Each UTF-8 codepoint is one typewriter step; tags are zero-width.
namespace rpg
{
    enum class dialog_token_type { glyph, newline, format, end };

    struct dialog_token
    {
        dialog_token_type type;
        int start;
        int bytes;
        bool red;
    };

    inline dialog_token next_dialog_token(const char* text, int size, int& position, bool& red)
    {
        if(position >= size)
        {
            return { dialog_token_type::end, position, 0, red };
        }

        const int at = position;
        const unsigned char first = static_cast<unsigned char>(text[position]);

        if(first == '\\' && position + 1 < size)
        {
            if(text[position + 1] == 'n')
            {
                position += 2;
                return { dialog_token_type::newline, at, 2, red };
            }
            if(text[position + 1] == 'e' && position + 2 < size && text[position + 2] == '(')
            {
                position += 3;
                red = true;
                return { dialog_token_type::format, at, 3, red };
            }
        }
        if(first == '\n')
        {
            ++position;
            return { dialog_token_type::newline, at, 1, red };
        }
        if(first == ')' && red)
        {
            ++position;
            red = false;
            return { dialog_token_type::format, at, 1, red };
        }

        int byte_count = 1;
        if((first & 0xE0) == 0xC0)
        {
            byte_count = 2;
        }
        else if((first & 0xF0) == 0xE0)
        {
            byte_count = 3;
        }
        else if((first & 0xF8) == 0xF0)
        {
            byte_count = 4;
        }
        // Do not consume beyond the supplied byte range on truncated data.
        if(position + byte_count > size)
        {
            byte_count = 1;
        }
        position += byte_count;
        return { dialog_token_type::glyph, at, byte_count, red };
    }

    inline int count_dialog_visible_chars(const char* text, int size)
    {
        int position = 0;
        bool red = false;
        int count = 0;
        while(position < size)
        {
            const dialog_token token = next_dialog_token(text, size, position, red);
            if(token.type == dialog_token_type::glyph || token.type == dialog_token_type::newline)
            {
                ++count;
            }
        }
        return count;
    }
}

#endif
