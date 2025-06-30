#ifndef MAP_H
#define MAP_H

#include "bn_regular_bg_ptr.h"
#include "bn_sprite_text_generator.h"
#include "yumi_sprite.h"
#include "bn_string.h"
#include "bn_vector.h"

namespace map
{
    class house_outside
    {
    public:
        house_outside(bn::sprite_text_generator& text_generator);
        
        void update(const yumi_sprite::yumi& player);
        bool can_move_to(int tile_x, int tile_y) const;
        bool is_overlay(int tile_x, int tile_y) const;
        bn::regular_bg_ptr& background() { return _bg; }
        bn::regular_bg_ptr& overlay() { return _overlay; }
        bn::sprite_text_generator& text_generator() { return _text_generator; }
        
        static constexpr int MAP_WIDTH = 16;
        static constexpr int MAP_HEIGHT = 16;
        static constexpr int TILE_SIZE = 16;
        static constexpr int ORIGIN_X = -120; // tile_x = 0 at x = -120
        static constexpr int ORIGIN_Y = -112; // tile_y = 0 at y = -112
        
    private:
        struct tile_coord
        {
            int x;
            int y;
        };
        
        bn::regular_bg_ptr _bg;
        bn::regular_bg_ptr _overlay;
        bn::sprite_text_generator& _text_generator;
        bn::vector<bn::sprite_ptr, 32> _text_sprites;
        bn::vector<tile_coord, 128> _collision_tiles;
        
        void _update_text(int player_x, int player_y);
    };

    class house_inside
    {
    public:
        house_inside(bn::sprite_text_generator& text_generator);
        
        void update(const yumi_sprite::yumi& player);
        bool can_move_to(int tile_x, int tile_y) const;
        bool is_overlay(int tile_x, int tile_y) const;
        bn::regular_bg_ptr& background() { return _bg; }
        bn::regular_bg_ptr& overlay() { return _overlay; }
        bn::sprite_text_generator& text_generator() { return _text_generator; }
        
        static constexpr int MAP_WIDTH = 16;
        static constexpr int MAP_HEIGHT = 16;
        static constexpr int TILE_SIZE = 16;
        static constexpr int ORIGIN_X = -120; // tile_x = 0 at x = -120
        static constexpr int ORIGIN_Y = -112; // tile_y = 0 at y = -112
        
    private:
        struct tile_coord
        {
            int x;
            int y;
        };
        
        bn::regular_bg_ptr _bg;
        bn::regular_bg_ptr _overlay;
        bn::sprite_text_generator& _text_generator;
        bn::vector<bn::sprite_ptr, 32> _text_sprites;
        bn::vector<tile_coord, 128> _collision_tiles;
        
        void _update_text(int player_x, int player_y);
    };
}

#endif