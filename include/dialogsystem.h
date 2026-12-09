#ifndef RPG_DIALOG_SYSTEM_H
#define RPG_DIALOG_SYSTEM_H

#include "bn_optional.h"
#include "bn_regular_bg_ptr.h"
#include "bn_sprite_ptr.h"
#include "bn_sprite_text_generator.h"
#include "bn_string.h"
#include "bn_string_view.h"
#include "bn_vector.h"

namespace rpg
{
    // Types preserved from the provided dialogsystem.cpp.
    enum class dialog_box_type
    {
        speechleft, speechright,
        shoutleft, shoutright,
        thinkleft, thinkright,
        hethong
    };

    // Only these portraits are present in dialog.zip.
    enum class avatar_id { none, covan, ritsu };

    class dialog_system
    {
    public:
        explicit dialog_system(bn::sprite_text_generator& text_generator);

        void show(dialog_box_type box, avatar_id avatar, bn::string_view name, bn::string_view text);
        void hide();
        void reset();
        void update();
        void finish_text();

        [[nodiscard]] bool active() const { return _active; }
        [[nodiscard]] bool finished() const { return _active && _visible_chars >= _total_chars; }

    private:
        void _load_background(dialog_box_type box);
        void _load_avatar(dialog_box_type box, avatar_id avatar);
        void _draw_name();
        void _draw_text();
        void _ensure_indicator();

        bn::sprite_text_generator& _text_generator;
        bn::optional<bn::regular_bg_ptr> _bg;
        bn::optional<bn::sprite_ptr> _avatar_top;
        bn::optional<bn::sprite_ptr> _avatar_bottom;
        bn::vector<bn::sprite_ptr, 24> _name_sprites;
        bn::vector<bn::sprite_ptr, 64> _text_sprites;
        bn::optional<bn::sprite_ptr> _indicator_button;
        bn::string<32> _name;
        bn::string<192> _text;
        dialog_box_type _box = dialog_box_type::hethong;
        int _visible_chars = 0;
        int _total_chars = 0;
        int _char_timer = 0;
        int _blink_timer = 0;
        bool _active = false;

        static constexpr int _frames_per_glyph = 2;
    };
}

#endif
