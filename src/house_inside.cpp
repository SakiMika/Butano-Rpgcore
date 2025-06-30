#include "map.h"
#include "bn_regular_bg_items_rshis.h"
#include "bn_regular_bg_items_rshis_overlay.h"
#include "bn_string_view.h"

namespace map
{
    house_inside::house_inside(bn::sprite_text_generator& text_generator)
        : _bg(bn::regular_bg_items::rshis.create_bg(0, 0)),
          _overlay(bn::regular_bg_items::rshis_overlay.create_bg(0, 0)),
          _text_generator(text_generator)
    {
        _bg.set_priority(3);
        _overlay.set_priority(1); // Overlay above player (priority 2)
        _overlay.set_visible(true); // Always show overlay
        
        // Shift background and overlay down by 3 tiles (48 pixels)
        _bg.set_y(_bg.y() + 16);
        _overlay.set_y(_overlay.y() + 16);
        
        // Initialize collision tiles (dummy entry to avoid zero-size array)
        const tile_coord collision_data[] = {
            {0, 0}, {1, 14}, {2, 14}, {3, 14}, {4, 14}, {5, 14}, {6, 14}, {7, 14}, {9, 14}, {10, 15}, {11, 15}, {12, 15}, {13, 15}, {14, 15}, {15, 15}, {10, 13}, {11, 13}, {12, 13}, {13, 13}, {14, 13}, {15, 13}, {10, 9}, {10, 10}, {10, 11}, {10, 12}, {15, 1}, {15, 2}, {15, 3}, {15, 4}, {15, 5}, {15, 6}, {15, 7}, {15, 8}, {15, 9}, {15, 10}, {15, 11}, {15, 12}, {3, 4}, {4, 4}, {5, 4}, {6, 4}, {7, 4}, {8, 4}, {9, 4}, {10, 4}, {11, 4}, {12, 4}, {13, 4}, {14, 4}, {10, 5}, {10, 6}, {8, 7}, {8, 8}, {2, 7}, {2, 8}, {4, 8}, {5, 8}, {6, 8}, {7, 12}, {7, 13}, {6, 12}, {5, 12}, {4, 12}, {3, 12}, {2, 12}, {1, 12}, {1, 3}, {1, 4}, {1, 5}, {1, 6}, {1, 7}, {1, 8}, {1, 9}, {1, 10}, {1, 11}, {2, 3}, {9, 12}, {9, 13}, {13, 6}, {13, 7}, {13, 8}, {13, 9}, {14, 7}, {14, 8}, {14, 9}
        };
        
        for(const auto& tile : collision_data)
        {
            _collision_tiles.push_back(tile);
        }
    }
    
    void house_inside::update(const yumi_sprite::yumi& player)
    {
        bn::fixed_point pos = player.sprite().position();
        int tile_x = (pos.x().integer() - ORIGIN_X) / TILE_SIZE;
        int tile_y = (pos.y().integer() - ORIGIN_Y + (yumi_sprite::yumi::sprite_height() / 2)) / TILE_SIZE;

        // Set overlay priority based on Yumi's tile position
        if((tile_x == 3 && tile_y == 6) ||(tile_x == 4 && tile_y == 6) || (tile_x == 5 && tile_y == 6) || (tile_x == 6 && tile_y == 6))
        {
            _overlay.set_priority(3); // Below Yumi's sprite (priority 2)
        }
        else
        {
            _overlay.set_priority(1); // Above Yumi's sprite
        }

        _update_text(tile_x, tile_y);
    }
    
    bool house_inside::can_move_to(int tile_x, int tile_y) const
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
    
    bool house_inside::is_overlay([[maybe_unused]] int tile_x, [[maybe_unused]] int tile_y) const
    {
        return false; // Not used, as overlay is always visible
    }
    
    void house_inside::_update_text(int player_x, int player_y)
    {
        _text_sprites.clear();
        bn::string<32> text;
        bn::ostringstream text_stream(text);
        text_stream << "Pos: (" << player_x << ", " << player_y << ")";
        _text_generator.set_bg_priority(1);
        _text_generator.generate(-110, -70, text, _text_sprites);
    }
}