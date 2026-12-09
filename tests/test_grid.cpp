#include <cassert>
#include <iostream>
#include "rpg_grid.h"

using namespace rpg;

int main()
{
    static_assert(collision_width == 16 && collision_height == 16, "Wrong collision map dimensions");
    static_assert(tile_size == 16, "Wrong tile dimension");
    static_assert(step_frames == 8, "Wrong step duration");
    static_assert(collision_shift_tile_x == -1, "Wrong tile-wise X shift");
    static_assert(collision_nudge_x_px == 3, "Wrong X pixel nudge");
    static_assert(collision_nudge_y_px == -6, "Wrong Y pixel nudge");
    static_assert(collision_offset_x_px == -13, "Expected -13px total X");
    static_assert(collision_offset_y_px == -6, "Expected -6px Y");
    static_assert(blocked_tile_count == 94, "Original collision data changed");
    static_assert(can_walk(8, 10), "The initial tile must be walkable");
    static_assert(! can_walk(7, 8), "Known wall must be blocked");
    static_assert(! can_walk(-1, 5), "Left outside the map must be blocked");
    static_assert(! can_walk(16, 5), "Right outside the map must be blocked");
    static_assert(! can_walk(5, -1), "Top outside the map must be blocked");
    static_assert(! can_walk(5, 16), "Bottom outside the map must be blocked");

    grid_mover player(8, 10);
    assert(player.sprite_world_x() == 123);
    assert(player.sprite_world_y() == 154);
    assert(player.foot_world_x() == 123);
    assert(player.foot_world_y() == 162);  // shifted center of the lower 16x16 box
    assert(! player.tick()); // no motion unless a step has been accepted

    // One tile down: verify exact 2px/frame linear interpolation and stop.
    assert(player.begin_step(direction::down));
    assert(! player.begin_step(direction::right)); // reject mid-step changes
    for(int elapsed=1; elapsed<=8; ++elapsed)
    {
        bool completed = player.tick();
        assert(player.sprite_world_x() == 123);
        assert(player.sprite_world_y() == 154 + elapsed * 2);
        assert(completed == (elapsed == 8));
    }
    assert(player.tile().x == 8 && player.tile().y == 11);
    assert(! player.moving());
    assert(! player.tick());

    // Tile below is blocked, collision must not alter tile position.
    assert(! player.begin_step(direction::down));
    assert(player.facing() == direction::down);
    assert(player.tile().x == 8 && player.tile().y == 11);

    // Move left and verify that no diagonal movement took place.
    assert(player.begin_step(direction::left));
    for(int i=0; i<step_frames; ++i)
    {
        static_cast<void>(player.tick());
    }
    assert(player.tile().x == 7 && player.tile().y == 11);
    assert(player.sprite_world_x() == 7 * 16 + 8 + collision_offset_x_px);

    // Check the exact world-space foot box and projection for every cell.
    // The background top-left and all sprites must use the SAME origin.
    for(int y = 0; y < collision_height; ++y)
    {
        for(int x = 0; x < collision_width; ++x)
        {
            const grid_mover p(x, y);
            assert(p.sprite_world_x() == x * 16 + 8 + collision_offset_x_px);
            assert(p.sprite_world_y() == y * 16 + collision_offset_y_px);
            assert(p.foot_world_x() == tile_center_world_x(x));
            assert(p.foot_world_y() == tile_center_world_y(y));
            for(camera_position cam : {camera_position{0, 0},
                                       camera_position{16, 96},
                                       camera_for_player(p.sprite_world_x(), p.sprite_world_y())})
            {
                const int bg_x = bg_top_left_x(cam);
                const int bg_y = bg_top_left_y(cam);
                const int obj_x = sprite_screen_offset_x(cam);
                const int obj_y = sprite_screen_offset_y(cam);
                // BG top-left origin and OBJ center origin differ by half
                // the screen size. This is required by Butano's two APIs.
                assert(bg_x == obj_x + gba_screen_width / 2);
                assert(bg_y == obj_y + gba_screen_height / 2);
                assert(bg_x == -cam.x && bg_y == -cam.y);
                // For an unshifted source pixel, the bg and sprite must
                // project to the exact same physical screen pixel.
                const int source_px = x * 16;
                const int source_py = y * 16;
                assert(source_px + bg_x == source_px + obj_x + gba_screen_width / 2);
                assert(source_py + bg_y == source_py + obj_y + gba_screen_height / 2);

                const int marker_screen_x = tile_center_world_x(x) + obj_x;
                const int marker_screen_y = tile_center_world_y(y) + obj_y;
                const int character_screen_x = p.sprite_world_x() + obj_x;
                const int character_screen_y = p.sprite_world_y() + obj_y;
                // Pixel-perfect alignment of foot rectangle with world tile.
                assert(marker_screen_x == character_screen_x);
                assert(marker_screen_y == character_screen_y + 8);
                assert(marker_screen_x - obj_x == x * 16 + 8 + collision_offset_x_px);
                assert(marker_screen_y - obj_y == y * 16 + 8 + collision_offset_y_px);
            }
        }
    }
    assert(camera_for_player(123, 154).x == 3);
    assert(camera_for_player(123, 154).y == 74);
    assert(camera_for_player(-11, -6).x == 0);
    assert(camera_for_player(300, 300).x == map_width_px - gba_screen_width);
    assert(camera_for_player(300, 300).y == map_height_px - gba_screen_height);

    // Regression: 256x256 regular BG must stay within the source bounds
    // for every possible camera position (no four-corner seam/wrap).
    for(int camera_y = 0; camera_y <= map_height_px - gba_screen_height; ++camera_y)
    {
        for(int camera_x = 0; camera_x <= map_width_px - gba_screen_width; ++camera_x)
        {
            const camera_position camera{camera_x, camera_y};
            const int left = -bg_top_left_x(camera);
            const int top = -bg_top_left_y(camera);
            assert(left == camera_x);
            assert(top == camera_y);
            assert(left >= 0 && left + gba_screen_width <= map_width_px);
            assert(top >= 0 && top + gba_screen_height <= map_height_px);
        }
    }

    // Every possible walkable tile is single-cell and respects map bounds.
    for(int y = 0; y < collision_height; ++y)
    {
        for(int x = 0; x < collision_width; ++x)
        {
            grid_mover unit(x, y);
            for(direction d : {direction::down, direction::up, direction::left, direction::right})
            {
                const tile_position next = adjacent_tile({x, y}, d);
                const bool expected = can_walk(next.x, next.y);
                assert(unit.begin_step(d) == expected);
                if(expected)
                {
                    for(int i=0; i<step_frames; ++i)
                    {
                        static_cast<void>(unit.tick());
                    }
                    assert(unit.tile().x == next.x && unit.tile().y == next.y);
                    unit = grid_mover(x, y);
                }
            }
        }
    }
    std::cout << "RPG grid/collision tests PASSED" << std::endl;
}
