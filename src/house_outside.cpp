#include "map.h"
#include "bn_regular_bg_items_rshos.h"
#include "bn_regular_bg_items_rshos_overlay.h"
#include "bn_string_view.h"

namespace map
{
    house_outside::house_outside(bn::sprite_text_generator& text_generator)
        : _bg(bn::regular_bg_items::rshos.create_bg(0, 0)),
          _overlay(bn::regular_bg_items::rshos_overlay.create_bg(0, 0)),
          _text_generator(text_generator)
    {
        _bg.set_priority(3);
        _overlay.set_priority(1); // Overlay above player (priority 2)
        _overlay.set_visible(true); // Always show overlay
        
        // Shift background and overlay down by 3 tiles (48 pixels)
        _bg.set_y(_bg.y() + 16);
        _overlay.set_y(_overlay.y() + 16);
        
        // Initialize collision tiles
        const tile_coord collision_data[] = {
            {8, 10}, {9, 10}, {10, 10}, {11, 10}, {12, 5}, {12, 6}, {12, 7}, {12, 8}, {12, 9}, {12, 10}, {1, 9}, {2, 9}, {3, 9}, {4, 9}, {5, 9}, {6, 9}, {7, 9}, {13, 4}, {14, 4}, {15, 4}, {15, 5}, {15, 6}, {15, 7}, {15, 8}, {15, 9}, {15, 10}, {15, 11}, {15, 12}, {15, 13}, {15, 14}, {15, 15}, {14, 16}, {13, 16}, {12, 16}, {11, 16}, {10, 16}, {9, 16}, {8, 16}, {7, 16}, {5, 16}, {4, 16}, {3, 16}, {2, 16}, {1, 16}, {1, 10}, {1, 11}, {1, 12}, {1, 13}, {1, 14}, {1, 15}
        };
        
        for(const auto& tile : collision_data)
        {
            _collision_tiles.push_back(tile);
        }
    }
    
    void house_outside::update(const yumi_sprite::yumi& player)
    {
        bn::fixed_point pos = player.sprite().position();
        int tile_x = (pos.x().integer() - ORIGIN_X) / TILE_SIZE;
        int tile_y = (pos.y().integer() - ORIGIN_Y + (yumi_sprite::yumi::sprite_height() / 2)) / TILE_SIZE;

        // Show overlay with lower priority when Yumi is at tile (7, 8) or (9, 8)
        if((tile_x == 7 && tile_y == 8) || (tile_x == 9 && tile_y == 8))
        {
            _overlay.set_priority(3); // Below Yumi's sprite (priority 2)
        }
        else
        {
            _overlay.set_priority(1);
        }

        _update_text(tile_x, tile_y);
    }
    
    bool house_outside::can_move_to(int tile_x, int tile_y) const
    {
        if(tile_x < 0 || tile_x >= MAP_WIDTH || tile_y < 0 || tile_y >= MAP_HEIGHT)
            return false;
        
        for(const auto& tile : _collision_tiles)
        {
            if(tile.x == tile_x && tile.y == tile_y)
                return false;
        }
        return true;
    }
    
    bool house_outside::is_overlay([[maybe_unused]] int tile_x, [[maybe_unused]] int tile_y) const
    {
        return false; // Not used, as overlay is always visible
    }
    
    void house_outside::_update_text(int player_x, int player_y)
    {
        _text_sprites.clear();
        bn::string<32> text;
        bn::ostringstream text_stream(text);
        text_stream << "Pos: (" << player_x << ", " << player_y << ")";
        _text_generator.set_bg_priority(1);
        _text_generator.generate(-110, -70, text, _text_sprites);
    }
}