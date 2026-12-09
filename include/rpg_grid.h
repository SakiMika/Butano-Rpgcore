#ifndef RPG_GRID_H
#define RPG_GRID_H

#include "rpg_collision_data.h"

// Platform-independent grid/collision/step logic. No Butano headers.
namespace rpg
{
    constexpr int tile_size = 16;
    constexpr int map_width_px = collision_width * tile_size;
    constexpr int map_height_px = collision_height * tile_size;
    constexpr int gba_screen_width = 240;
    constexpr int gba_screen_height = 160;
    constexpr int step_frames = 8; // 16px per step, 2px per update

    // Collision calibration against the background art.
    // User-calibrated absolute offset: shift LEFT 1 tile then X +3px, Y -6px (v7).
    // Keep actor foot box and blocked-cell markers in the same shifted grid.
    constexpr int collision_shift_tile_x = -1;
    constexpr int collision_nudge_x_px = 3;
    constexpr int collision_nudge_y_px = -6;
    constexpr int collision_offset_x_px = collision_shift_tile_x * tile_size + collision_nudge_x_px;
    constexpr int collision_offset_y_px = collision_nudge_y_px;

    struct tile_position
    {
        int x;
        int y;
    };

    // Camera scroll is measured from the top-left of the 256x256 map.
    struct camera_position
    {
        int x;
        int y;
    };

    [[nodiscard]] constexpr int tile_center_world_x(int tile_x)
    {
        return tile_x * tile_size + tile_size / 2 + collision_offset_x_px;
    }

    [[nodiscard]] constexpr int tile_center_world_y(int tile_y)
    {
        return tile_y * tile_size + tile_size / 2 + collision_offset_y_px;
    }

    [[nodiscard]] constexpr int count_blocked_tiles()
    {
        int count = 0;
        for(int y = 0; y < collision_height; ++y)
        {
            for(int x = 0; x < collision_width; ++x)
            {
                if(collision_grid[y][x] != 0)
                {
                    ++count;
                }
            }
        }
        return count;
    }

    constexpr int blocked_tile_count = count_blocked_tiles();

    enum class direction
    {
        down,
        up,
        left,
        right
    };

    [[nodiscard]] constexpr bool in_bounds(int tile_x, int tile_y)
    {
        return tile_x >= 0 && tile_x < collision_width &&
               tile_y >= 0 && tile_y < collision_height;
    }

    [[nodiscard]] constexpr bool can_walk(int tile_x, int tile_y)
    {
        // Anything outside the map is solid; 1 = blocked; 0 = walkable.
        return in_bounds(tile_x, tile_y) && collision_grid[tile_y][tile_x] == 0;
    }

    [[nodiscard]] constexpr tile_position adjacent_tile(tile_position from, direction face)
    {
        switch(face)
        {
        case direction::down:  return {from.x, from.y + 1};
        case direction::up:    return {from.x, from.y - 1};
        case direction::left:  return {from.x - 1, from.y};
        case direction::right: return {from.x + 1, from.y};
        }

        return from;
    }

    [[nodiscard]] constexpr int clamp_int(int value, int minimum, int maximum)
    {
        return value < minimum ? minimum : (value > maximum ? maximum : value);
    }

    // Center of 16x32 sprite; the collision box is its lower 16x16.
    // Collision tile (tx,ty) covers:
    //   x=[tx*16+collision_offset_x_px, (tx+1)*16+collision_offset_x_px)
    //   y=[ty*16+collision_offset_y_px, (ty+1)*16+collision_offset_y_px)
    // Sprite, foot box and red debug cells share the shifted world grid.
    class grid_mover
    {
    public:
        explicit grid_mover(int start_tile_x, int start_tile_y) :
            _tile{start_tile_x, start_tile_y},
            _target{start_tile_x, start_tile_y}
        {
        }

        [[nodiscard]] tile_position tile() const
        {
            return _tile;
        }

        [[nodiscard]] direction facing() const
        {
            return _facing;
        }

        [[nodiscard]] bool moving() const
        {
            return _moving;
        }

        [[nodiscard]] int elapsed_frames() const
        {
            return _elapsed;
        }

        void turn_to(direction face)
        {
            if(! _moving)
            {
                _facing = face;
            }
        }

        [[nodiscard]] bool begin_step(direction face)
        {
            if(_moving)
            {
                return false;
            }

            _facing = face; // Face a wall even if stepping into it is forbidden.
            const tile_position next = adjacent_tile(_tile, face);

            if(! can_walk(next.x, next.y))
            {
                return false;
            }

            _target = next;
            _elapsed = 0;
            _moving = true;
            return true;
        }

        // Returns true only on the frame when a complete tile step finishes.
        [[nodiscard]] bool tick()
        {
            if(! _moving)
            {
                return false;
            }

            ++_elapsed;

            if(_elapsed == step_frames)
            {
                _tile = _target;
                _moving = false;
                _elapsed = 0;
                return true;
            }

            return false;
        }

        [[nodiscard]] int sprite_world_x() const
        {
            int x = tile_center_world_x(_tile.x);

            if(_moving)
            {
                x += (_target.x - _tile.x) * tile_size * _elapsed / step_frames;
            }

            return x;
        }

        [[nodiscard]] int sprite_world_y() const
        {
            // The character visual extends 16px above the shifted foot tile.
            int y = _tile.y * tile_size + collision_offset_y_px;

            if(_moving)
            {
                y += (_target.y - _tile.y) * tile_size * _elapsed / step_frames;
            }

            return y;
        }

        [[nodiscard]] int foot_world_x() const
        {
            return sprite_world_x();
        }

        [[nodiscard]] int foot_world_y() const
        {
            // Center of the 16x16 collision box, NOT the bottom boundary.
            return sprite_world_y() + tile_size / 2;
        }

    private:
        tile_position _tile;
        tile_position _target;
        direction _facing = direction::down;
        int _elapsed = 0;
        bool _moving = false;
    };

    // Camera is measured in source-image pixels, from the map top-left.
    // Butano regular BG set_top_left_position() uses a SCREEN TOP-LEFT
    // origin; sprite set_position() uses a SCREEN CENTER origin.
    // Never send the same offset to both API calls: doing so wraps the
    // 256x256 background across the viewport (the old four-corner bug).
    [[nodiscard]] constexpr camera_position camera_for_player(int sprite_x, int sprite_y)
    {
        return {
            clamp_int(sprite_x - gba_screen_width / 2, 0, map_width_px - gba_screen_width),
            clamp_int(sprite_y - gba_screen_height / 2, 0, map_height_px - gba_screen_height)
        };
    }

    [[nodiscard]] constexpr int bg_top_left_x(camera_position camera)
    {
        return -camera.x;
    }

    [[nodiscard]] constexpr int bg_top_left_y(camera_position camera)
    {
        return -camera.y;
    }

    [[nodiscard]] constexpr int sprite_screen_offset_x(camera_position camera)
    {
        return -gba_screen_width / 2 - camera.x;
    }

    [[nodiscard]] constexpr int sprite_screen_offset_y(camera_position camera)
    {
        return -gba_screen_height / 2 - camera.y;
    }
}

#endif
