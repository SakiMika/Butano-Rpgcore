#include "dialogsystem.h"
#include "rpg_dialog_text.h"

#include "bn_sprite_item.h"
#include "bn_sprite_items_covan_avt.h"
#include "bn_sprite_items_ritsu_avt.h"
#include "bn_sprite_items_aspr.h"
#include "bn_sprite_items_dialog_font.h"
#include "bn_sprite_items_dialog_font_red_palette.h"

#include "bn_regular_bg_items_dialog.h"
#include "bn_regular_bg_items_speech_leftbg.h"
#include "bn_regular_bg_items_speech_rightbg.h"
#include "bn_regular_bg_items_shout_leftbg.h"
#include "bn_regular_bg_items_shout_rightbg.h"
#include "bn_regular_bg_items_think_leftbg.h"
#include "bn_regular_bg_items_think_rightbg.h"

namespace rpg
{
    namespace
    {
        bool left_side(dialog_box_type box)
        {
            return box == dialog_box_type::speechleft ||
                   box == dialog_box_type::shoutleft ||
                   box == dialog_box_type::thinkleft ||
                   box == dialog_box_type::hethong;
        }

        bn::fixed avatar_x(dialog_box_type box)
        {
            return left_side(box) ? bn::fixed(-100) : bn::fixed(100);
        }

        int name_center_x(dialog_box_type box)
        {
            return left_side(box) ? -45 : 44;
        }

        int text_start_x(dialog_box_type box)
        {
            return left_side(box) ? -64 : -114;
        }

        int text_end_x(dialog_box_type box)
        {
            // Stop four pixels before the 16px A-button sprite.
            return left_side(box) ? 96 : 48;
        }

        int indicator_x(dialog_box_type box)
        {
            return left_side(box) ? 108 : 60;
        }
    }

    dialog_system::dialog_system(bn::sprite_text_generator& text_generator) :
        _text_generator(text_generator)
    {
        _text_generator.set_left_alignment();
        _text_generator.set_bg_priority(0);
        _text_generator.set_z_order(0);
    }

    void dialog_system::show(dialog_box_type box, avatar_id avatar, bn::string_view name, bn::string_view text)
    {
        hide();
        _box = box;
        _name = name;
        _text = text;
        _total_chars = count_dialog_visible_chars(_text.data(), _text.size());
        _visible_chars = 0;
        _char_timer = 0;
        _blink_timer = 0;
        _active = true;

        _load_background(box);
        _load_avatar(box, avatar);
        _draw_name();
        _draw_text();
    }

    void dialog_system::hide()
    {
        _indicator_button.reset();
        _name_sprites.clear();
        _text_sprites.clear();
        _avatar_top.reset();
        _avatar_bottom.reset();
        _bg.reset();
        _name.clear();
        _text.clear();
        _visible_chars = 0;
        _total_chars = 0;
        _char_timer = 0;
        _active = false;
    }

    void dialog_system::reset()
    {
        hide();
    }

    void dialog_system::update()
    {
        if(! _active)
        {
            return;
        }

        if(_visible_chars < _total_chars)
        {
            if(++_char_timer >= _frames_per_glyph)
            {
                _char_timer = 0;
                ++_visible_chars;
                _draw_text();
            }
        }
        else
        {
            _ensure_indicator();
            ++_blink_timer;
            if(_blink_timer >= 40)
            {
                _blink_timer = 0;
            }
            // Two original ASpr frames: alternating lit/dim, without redrawing text.
            if(_indicator_button && (_blink_timer == 0 || _blink_timer == 20))
            {
                _indicator_button->set_tiles(bn::sprite_items::aspr.tiles_item(),
                                             _blink_timer == 0 ? 0 : 1);
            }
        }
    }

    void dialog_system::finish_text()
    {
        if(! _active)
        {
            return;
        }
        _visible_chars = _total_chars;
        _char_timer = 0;
        _draw_text();
        _ensure_indicator();
    }

    void dialog_system::_load_background(dialog_box_type box)
    {
        switch(box)
        {
        case dialog_box_type::speechleft:
            _bg = bn::regular_bg_items::speech_leftbg.create_bg(0, 0); break;
        case dialog_box_type::speechright:
            _bg = bn::regular_bg_items::speech_rightbg.create_bg(0, 0); break;
        case dialog_box_type::shoutleft:
            _bg = bn::regular_bg_items::shout_leftbg.create_bg(0, 0); break;
        case dialog_box_type::shoutright:
            _bg = bn::regular_bg_items::shout_rightbg.create_bg(0, 0); break;
        case dialog_box_type::thinkleft:
            _bg = bn::regular_bg_items::think_leftbg.create_bg(0, 0); break;
        case dialog_box_type::thinkright:
            _bg = bn::regular_bg_items::think_rightbg.create_bg(0, 0); break;
        case dialog_box_type::hethong:
            _bg = bn::regular_bg_items::dialog.create_bg(0, 0); break;
        }
        _bg->set_priority(0);
    }

    void dialog_system::_load_avatar(dialog_box_type box, avatar_id avatar)
    {
        if(avatar == avatar_id::none || box == dialog_box_type::hethong)
        {
            return;
        }

        const bool is_left = left_side(box);
        const bn::fixed x = avatar_x(box);
        const bn::fixed y_bottom = 65;
        const bn::fixed y_top = y_bottom - 64;

        auto assign_frames = [&](const bn::sprite_item& item)
        {
            _avatar_bottom = item.create_sprite(x, y_bottom);
            _avatar_top = item.create_sprite(x, y_top);
            _avatar_top->set_tiles(item.tiles_item(), 0);
            _avatar_bottom->set_tiles(item.tiles_item(), 1);
            // BG 0 dialog frame covers avatar. Portrait stays above map BG 1/2.
            _avatar_top->set_bg_priority(1);
            _avatar_bottom->set_bg_priority(1);
            _avatar_top->set_z_order(2);
            _avatar_bottom->set_z_order(2);
            if(! is_left)
            {
                _avatar_top->set_horizontal_flip(true);
                _avatar_bottom->set_horizontal_flip(true);
            }
        };

        switch(avatar)
        {
        case avatar_id::covan: assign_frames(bn::sprite_items::covan_avt); break;
        case avatar_id::ritsu: assign_frames(bn::sprite_items::ritsu_avt); break;
        case avatar_id::none: break;
        }
    }

    void dialog_system::_draw_name()
    {
        _name_sprites.clear();
        if(_name.empty())
        {
            return;
        }
        _text_generator.set_center_alignment();
        _text_generator.set_palette_item(bn::sprite_items::dialog_font.palette_item());
        _text_generator.generate(name_center_x(_box), 35, _name, _name_sprites);
        _text_generator.set_left_alignment();
    }

    void dialog_system::_draw_text()
    {
        _text_sprites.clear();

        const int start_x = text_start_x(_box);
        const int end_x = text_end_x(_box);
        int x = start_x;
        int y = 55;
        int index = 0;
        int visible = 0;
        bool red = false;
        bn::string<192> segment;
        bool segment_red = false;
        int segment_x = start_x;

        auto flush = [&]()
        {
            if(! segment.empty())
            {
                _text_generator.set_palette_item(segment_red ?
                    bn::sprite_items::dialog_font_red_palette.palette_item() :
                    bn::sprite_items::dialog_font.palette_item());
                _text_generator.generate(segment_x, y, segment, _text_sprites);
                segment.clear();
            }
        };

        while(index < _text.size() && visible < _visible_chars)
        {
            const dialog_token token = next_dialog_token(_text.data(), _text.size(), index, red);
            if(token.type == dialog_token_type::format)
            {
                continue;
            }
            if(token.type == dialog_token_type::newline)
            {
                ++visible;
                flush();
                y += 16;
                x = start_x;
                if(y > 71)
                {
                    break; // dialog panel has room for 2 text lines
                }
                continue;
            }
            if(token.type == dialog_token_type::glyph)
            {
                const bn::string_view glyph(_text.data() + token.start, token.bytes);
                const int width = _text_generator.width(glyph);
                if(x + width > end_x && x > start_x)
                {
                    flush();
                    y += 16;
                    x = start_x;
                    if(y > 71)
                    {
                        break;
                    }
                }
                if(segment.empty())
                {
                    segment_red = token.red;
                    segment_x = x;
                }
                else if(token.red != segment_red)
                {
                    flush();
                    segment_red = token.red;
                    segment_x = x;
                }
                segment.append(glyph);
                x += width;
                ++visible;
            }
        }
        flush();
        _text_generator.set_palette_item(bn::sprite_items::dialog_font.palette_item());
    }

    void dialog_system::_ensure_indicator()
    {
        if(_indicator_button)
        {
            return;
        }
        // ASpr source provides 2 animation frames of a 16x16 A button.
        _indicator_button = bn::sprite_items::aspr.create_sprite(
            indicator_x(_box), 70);
        _indicator_button->set_bg_priority(0);  // Always above dialog BG 0.
        _indicator_button->set_z_order(-1);
        _indicator_button->set_tiles(bn::sprite_items::aspr.tiles_item(), 0);
        _blink_timer = 0;
    }
}
