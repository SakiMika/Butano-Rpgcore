#include "bn_core.h"
#include "bn_keypad.h"
#include "bn_log.h"
#include "bn_regular_bg_ptr.h"
#include "bn_sprite_ptr.h"
#include "bn_sprite_text_generator.h"
#include "bn_vector.h"

#include "bn_regular_bg_items_ktx_inside.h"
#include "bn_regular_bg_items_ktx_inside_overlay.h"
#include "bn_sprite_items_ritsu.h"
#include "bn_sprite_items_covan.h"
#include "bn_sprite_items_collision_block.h"
#include "bn_sprite_items_collision_foot.h"

#include "rpg_grid.h"
#include "rpg_dialog_font.h"
#include "dialogsystem.h"

namespace
{
    constexpr int starting_tile_x = 8;
    constexpr int starting_tile_y = 10;
    constexpr int npc_tile_x = 8;
    constexpr int npc_tile_y = 11;

    static_assert(rpg::can_walk(starting_tile_x, starting_tile_y), "Spawn tile must be passable");
    static_assert(rpg::can_walk(npc_tile_x, npc_tile_y), "NPC tile must be passable in source map");
    static_assert(rpg::blocked_tile_count + 3 <= 128,
                  "Collision debug, NPC, player and foot marker must fit GBA OAM limit");

    struct dialog_page
    {
        rpg::dialog_box_type box;
        rpg::avatar_id avatar;
        const char* name;
        const char* text;
    };

    // UTF-8 NFC Vietnamese text, with manual line breaks for the 2-line panel.
    // Escape \e(text) highlights a phrase in red, as in the provided dialogsystem.cpp.
    constexpr dialog_page demo_pages[] = {
        {rpg::dialog_box_type::speechleft, rpg::avatar_id::covan,
         "Cố Vấn", "Chào Ritsu! Em hãy nhấn A để\nxem đoạn hội thoại."},
        {rpg::dialog_box_type::speechright, rpg::avatar_id::ritsu,
         "Ritsu", "Vâng! Em đã thấy cả avatar và\ntên nhân vật."},
        {rpg::dialog_box_type::thinkleft, rpg::avatar_id::covan,
         "Cố Vấn", "Đây là kiểu suy nghĩ...\nChữ sẽ hiện từng ký tự."},
        {rpg::dialog_box_type::shoutleft, rpg::avatar_id::covan,
         "Cố Vấn", "Tuyệt vời! \\e(Chữ màu đỏ) cũng\nhoạt động rồi!"},
        {rpg::dialog_box_type::hethong, rpg::avatar_id::none,
         "Hệ thống", "Demo đã hoàn tất.\nNhấn A để đóng hội thoại."}
    };
    constexpr int demo_page_count = sizeof(demo_pages) / sizeof(demo_pages[0]);

    bool held_direction(rpg::direction& result)
    {
        if(bn::keypad::down_held())
        {
            result = rpg::direction::down;
            return true;
        }
        if(bn::keypad::up_held())
        {
            result = rpg::direction::up;
            return true;
        }
        if(bn::keypad::left_held())
        {
            result = rpg::direction::left;
            return true;
        }
        if(bn::keypad::right_held())
        {
            result = rpg::direction::right;
            return true;
        }
        return false;
    }

    int pose_base_frame(rpg::direction direction)
    {
        switch(direction)
        {
        case rpg::direction::down:  return 0;
        case rpg::direction::up:    return 3;
        case rpg::direction::left:
        case rpg::direction::right: return 6;
        }
        return 0;
    }

    bool same_tile(rpg::tile_position a, int x, int y)
    {
        return a.x == x && a.y == y;
    }

    void log_tile_position(const rpg::grid_mover& mover)
    {
        const rpg::tile_position tile = mover.tile();
        BN_LOG("PLAYER tile=", tile.x, ",", tile.y,
               " foot_center_px=", mover.foot_world_x(), ",", mover.foot_world_y(),
               " collision_offset_px=", rpg::collision_offset_x_px, ",", rpg::collision_offset_y_px);
    }

    class rpg_scene
    {
    public:
        rpg_scene() :
            _floor(bn::regular_bg_items::ktx_inside.create_bg(0, 0)),
            _overlay(bn::regular_bg_items::ktx_inside_overlay.create_bg(0, 0)),
            _player_sprite(bn::sprite_items::ritsu.create_sprite(0, 0)),
            _npc_sprite(bn::sprite_items::covan.create_sprite(0, 0)),
            _foot_marker(bn::sprite_items::collision_foot.create_sprite(0, 0)),
            _mover(starting_tile_x, starting_tile_y),
            _text_generator(rpg::dialog_font),
            _dialog(_text_generator)
        {
            _floor.set_priority(3);
            _overlay.set_priority(0);
            _player_sprite.set_bg_priority(1);
            _player_sprite.set_horizontal_flip(false);
            _npc_sprite.set_tiles(bn::sprite_items::covan.tiles_item(), 1);
            _npc_sprite.set_bg_priority(1);
            _npc_sprite.set_z_order(-1);

            _foot_marker.set_bg_priority(0);
            _foot_marker.set_z_order(-2);
            _foot_marker.set_visible(false);

            set_animation_frame(1);
            refresh_positions();
            log_tile_position(_mover);
            BN_LOG("DEMO NPC tile=", npc_tile_x, ",", npc_tile_y,
                   "; stand next to NPC, face it and press A");
        }

        void update()
        {
            if(_dialog.active())
            {
                if(bn::keypad::b_pressed())
                {
                    close_dialog();
                }
                else if(bn::keypad::a_pressed())
                {
                    if(! _dialog.finished())
                    {
                        _dialog.finish_text();
                    }
                    else
                    {
                        ++_dialog_page;
                        if(_dialog_page == demo_page_count)
                        {
                            close_dialog();
                        }
                        else
                        {
                            show_dialog_page();
                        }
                    }
                }
                _dialog.update();
                return;  // No movement, animation or collision debug while dialog is open.
            }

            if(bn::keypad::select_pressed())
            {
                toggle_collision_debug();
            }

            if(! _mover.moving())
            {
                if(bn::keypad::a_pressed() && facing_npc())
                {
                    open_dialog();
                    return;
                }

                rpg::direction requested;
                if(held_direction(requested))
                {
                    const rpg::tile_position next = rpg::adjacent_tile(_mover.tile(), requested);
                    if(same_tile(next, npc_tile_x, npc_tile_y))
                    {
                        _mover.turn_to(requested);  // NPC blocks this cell, but player can face it.
                    }
                    else
                    {
                        static_cast<void>(_mover.begin_step(requested));
                    }
                }
            }

            if(_mover.moving())
            {
                if(_mover.tick())
                {
                    log_tile_position(_mover);
                }
            }

            const rpg::direction direction = _mover.facing();
            _player_sprite.set_horizontal_flip(direction == rpg::direction::right);
            const int base_frame = pose_base_frame(direction);
            if(_mover.moving())
            {
                const int walk_frame = (_mover.elapsed_frames() - 1) / 3;
                set_animation_frame(base_frame + walk_frame);
            }
            else
            {
                set_animation_frame(base_frame + 1);
            }
            refresh_positions();
        }

    private:
        bool facing_npc() const
        {
            const rpg::tile_position target = rpg::adjacent_tile(_mover.tile(), _mover.facing());
            return same_tile(target, npc_tile_x, npc_tile_y);
        }

        void open_dialog()
        {
            // Existing SELECT mode draws up to 94 collision sprites. Release OAM entries
            // before creating text/avatar sprites, otherwise GBA's 128 OBJ limit is exceeded.
            if(_debug_visible)
            {
                toggle_collision_debug();
            }
            _overlay.set_priority(2);  // Keep map below portrait (OBJ 1) and dialogue BG 0.
            _dialog_page = 0;
            show_dialog_page();
            BN_LOG("DIALOG opened");
        }

        void show_dialog_page()
        {
            const dialog_page& page = demo_pages[_dialog_page];
            _dialog.show(page.box, page.avatar, page.name, page.text);
            BN_LOG("DIALOG page=", _dialog_page + 1, "/", demo_page_count);
        }

        void close_dialog()
        {
            _dialog.hide();
            _overlay.set_priority(0);  // Restore v7 world layering.
            BN_LOG("DIALOG closed");
        }

        void set_animation_frame(int frame)
        {
            if(frame != _visible_frame)
            {
                _player_sprite.set_tiles(bn::sprite_items::ritsu.tiles_item(), frame);
                _visible_frame = frame;
            }
        }

        void toggle_collision_debug()
        {
            _debug_visible = ! _debug_visible;
            _foot_marker.set_visible(_debug_visible);

            if(_debug_visible)
            {
                for(int y = 0; y < rpg::collision_height; ++y)
                {
                    for(int x = 0; x < rpg::collision_width; ++x)
                    {
                        if(! rpg::can_walk(x, y))
                        {
                            _blocked_markers.push_back(
                                bn::sprite_items::collision_block.create_sprite(0, 0));
                            _blocked_markers.back().set_bg_priority(0);
                        }
                    }
                }
                BN_LOG("COLLISION DEBUG ON; blocked tiles=", _blocked_markers.size());
            }
            else
            {
                _blocked_markers.clear();
                BN_LOG("COLLISION DEBUG OFF");
            }
            refresh_positions();
        }

        void refresh_positions()
        {
            const int world_x = _mover.sprite_world_x();
            const int world_y = _mover.sprite_world_y();
            const rpg::camera_position camera = rpg::camera_for_player(world_x, world_y);
            const int bg_x = rpg::bg_top_left_x(camera);
            const int bg_y = rpg::bg_top_left_y(camera);
            const int obj_x = rpg::sprite_screen_offset_x(camera);
            const int obj_y = rpg::sprite_screen_offset_y(camera);

            _floor.set_top_left_position(bg_x, bg_y);
            _overlay.set_top_left_position(bg_x, bg_y);
            _player_sprite.set_position(world_x + obj_x, world_y + obj_y);
            _npc_sprite.set_position(rpg::tile_center_world_x(npc_tile_x) + obj_x,
                                     npc_tile_y * rpg::tile_size + rpg::collision_offset_y_px + obj_y);

            if(_debug_visible)
            {
                int marker_index = 0;
                for(int y = 0; y < rpg::collision_height; ++y)
                {
                    for(int x = 0; x < rpg::collision_width; ++x)
                    {
                        if(! rpg::can_walk(x, y))
                        {
                            _blocked_markers[marker_index].set_position(
                                rpg::tile_center_world_x(x) + obj_x,
                                rpg::tile_center_world_y(y) + obj_y);
                            ++marker_index;
                        }
                    }
                }
                _foot_marker.set_position(_mover.foot_world_x() + obj_x,
                                          _mover.foot_world_y() + obj_y);
            }
        }

        bn::regular_bg_ptr _floor;
        bn::regular_bg_ptr _overlay;
        bn::sprite_ptr _player_sprite;
        bn::sprite_ptr _npc_sprite;
        bn::sprite_ptr _foot_marker;
        bn::vector<bn::sprite_ptr, rpg::blocked_tile_count> _blocked_markers;
        rpg::grid_mover _mover;
        bn::sprite_text_generator _text_generator;
        rpg::dialog_system _dialog;
        int _visible_frame = -1;
        int _dialog_page = 0;
        bool _debug_visible = false;
    };
}

int main()
{
    bn::core::init();
    rpg_scene scene;
    while(true)
    {
        scene.update();
        bn::core::update();
    }
}
