#include "rpgcore.h"
#include "bn_keypad.h"
#include "bn_math.h"
#include "bn_core.h"
#include "bn_sprite_text_generator.h"
#include "common_variable_8x16_sprite_font.h"
#include "yumi_sprite.h"
#include "map.h"
#include "bn_string.h"
#include "bn_string_view.h"

rpg_core::rpg_core(bn::sprite_text_generator& text_generator, yumi_sprite::yumi& player, bn::camera_ptr& camera)
    : _text_generator(text_generator),
      _house_outside_map(map::house_outside(text_generator)),
      _house_inside_map(),
      _player(player),
      _camera(camera),
      _current_map(map_type::HOUSE_OUTSIDE),
      _door_pos_outside(
          map::house_outside::ORIGIN_X + 6 * map::house_outside::TILE_SIZE,
          map::house_outside::ORIGIN_Y + 10 * map::house_outside::TILE_SIZE - (yumi_sprite::yumi::sprite_height() / 2)
      ),
      _door_pos_inside(
          map::house_inside::ORIGIN_X + 8 * map::house_inside::TILE_SIZE,
          map::house_inside::ORIGIN_Y + 15 * map::house_inside::TILE_SIZE - (yumi_sprite::yumi::sprite_height() / 2)
      ),
      _aspr_blinker("dialog_right", 70, 2), // Initialize AsprBlinker, hidden initially
      _current_pos(player.sprite().position()),
      _target_pos(player.sprite().position()),
      _is_moving(false),
      _last_direction(yumi_sprite::direction::DOWN),
      _input_lockout(0)
{
    // Attach camera to house_outside map
    _house_outside_map->background().set_camera(camera);
    _house_outside_map->overlay().set_camera(camera);
    // Hide AsprBlinker initially
    _aspr_blinker.hide();
}

bool rpg_core::_is_colliding_with_door() const
{
    bn::fixed_point player_pos = _player.sprite().position();
    // Adjust collision center to account for sprite_height / 2 offset
    bn::fixed_point collision_center(
        player_pos.x(),
        player_pos.y() + (yumi_sprite::yumi::collision_height() / 2) // Center at base of sprite
    );

    // Use 16x32 collision box
    int collision_width = yumi_sprite::yumi::collision_width(); // 16
    int collision_height = yumi_sprite::yumi::collision_height(); // 32
    int door_hitbox_size = map::house_outside::TILE_SIZE; // 16 pixels

    if(_current_map == map_type::HOUSE_OUTSIDE)
    {
        // AABB collision check for house_outside door, only when facing up
        if(_last_direction == yumi_sprite::direction::UP)
        {
            return bn::abs(collision_center.x() - _door_pos_outside.x()) < (collision_width / 2 + door_hitbox_size / 2) &&
                   bn::abs(collision_center.y() - _door_pos_outside.y()) < (collision_height / 2 + door_hitbox_size / 2);
        }
    }
    else if(_current_map == map_type::HOUSE_INSIDE)
    {
        // Tile-based collision for house_inside door, only when facing down and on tile (8, 15)
        if(_last_direction == yumi_sprite::direction::DOWN)
        {
            int tile_x = (player_pos.x().integer() - map::house_inside::ORIGIN_X) / map::house_inside::TILE_SIZE;
            int tile_y = (player_pos.y().integer() - map::house_inside::ORIGIN_Y + (yumi_sprite::yumi::sprite_height() / 2)) / map::house_inside::TILE_SIZE;
            return tile_x == 8 && tile_y == 15; // Only collide at (8, 15)
        }
    }
    return false;
}

void rpg_core::_switch_to_house_inside()
{
    // Hide AsprBlinker during transition
    _aspr_blinker.hide();

    // Reset house_outside backgrounds
    if(_house_outside_map)
    {
        _house_outside_map->background().set_visible(false);
        _house_outside_map->overlay().set_visible(false);
        _house_outside_map.reset();
    }

    // Initialize house_inside map if not already created
    if(!_house_inside_map)
    {
        _house_inside_map.emplace(_text_generator);
        _house_inside_map->background().set_camera(_camera);
        _house_inside_map->overlay().set_camera(_camera);
    }

    // Set player position in house_inside (tile 8,15)
    int start_tile_x = 8;
    int start_tile_y = 15;
    int start_x = map::house_inside::ORIGIN_X + start_tile_x * map::house_inside::TILE_SIZE;
    int start_y = map::house_inside::ORIGIN_Y + start_tile_y * map::house_inside::TILE_SIZE - (yumi_sprite::yumi::sprite_height() / 2);
    _player.set_position(start_x, start_y);
    _current_pos = bn::fixed_point(start_x, start_y);
    _target_pos = _current_pos;

    // Update map type
    _current_map = map_type::HOUSE_INSIDE;
}

void rpg_core::_switch_to_house_outside()
{
    // Hide AsprBlinker during transition
    _aspr_blinker.hide();

    // Reset house_inside backgrounds
    if(_house_inside_map)
    {
        _house_inside_map->background().set_visible(false);
        _house_inside_map->overlay().set_visible(false);
        _house_inside_map.reset();
    }

    // Initialize house_outside map if not already created
    if(!_house_outside_map)
    {
        _house_outside_map.emplace(_text_generator);
        _house_outside_map->background().set_camera(_camera);
        _house_outside_map->overlay().set_camera(_camera);
    }

    // Set player position in house_outside (tile 6,10) facing down
    int start_tile_x = 6;
    int start_tile_y = 10;
    int start_x = map::house_outside::ORIGIN_X + start_tile_x * map::house_outside::TILE_SIZE;
    int start_y = map::house_outside::ORIGIN_Y + start_tile_y * map::house_outside::TILE_SIZE - (yumi_sprite::yumi::sprite_height() / 2);
    _player.set_position(start_x, start_y);
    _player.set_direction(yumi_sprite::direction::DOWN); // Face downward
    _last_direction = yumi_sprite::direction::DOWN; // Update last direction
    _current_pos = bn::fixed_point(start_x, start_y);
    _target_pos = _current_pos;

    // Update map type
    _current_map = map_type::HOUSE_OUTSIDE;
}

void rpg_core::update()
{
    // Get current player tile position
    int tile_x, tile_y;
    if(_current_map == map_type::HOUSE_OUTSIDE)
    {
        tile_x = (_current_pos.x().integer() - map::house_outside::ORIGIN_X) / map::house_outside::TILE_SIZE;
        tile_y = (_current_pos.y().integer() - map::house_outside::ORIGIN_Y + (yumi_sprite::yumi::sprite_height() / 2)) / map::house_outside::TILE_SIZE;
    }
    else
    {
        tile_x = (_current_pos.x().integer() - map::house_inside::ORIGIN_X) / map::house_inside::TILE_SIZE;
        tile_y = (_current_pos.y().integer() - map::house_inside::ORIGIN_Y + (yumi_sprite::yumi::sprite_height() / 2)) / map::house_inside::TILE_SIZE;
    }
    
    // Handle AsprBlinker visibility based on door collision and direction
    bn::fixed_point player_pos = _player.sprite().position();
    bool is_colliding = false;
    int collision_width = yumi_sprite::yumi::collision_width(); // 16
    int collision_height = yumi_sprite::yumi::collision_height(); // 32
    int door_hitbox_size = map::house_outside::TILE_SIZE; // 16 pixels

    if(_current_map == map_type::HOUSE_OUTSIDE)
    {
        // AABB collision for house_outside door, only when facing up
        if(_last_direction == yumi_sprite::direction::UP)
        {
            bn::fixed_point collision_center(
                player_pos.x(),
                player_pos.y() + (yumi_sprite::yumi::collision_height() / 2) // Center at base of sprite
            );
            is_colliding = bn::abs(collision_center.x() - _door_pos_outside.x()) < (collision_width / 2 + door_hitbox_size / 2) &&
                           bn::abs(collision_center.y() - _door_pos_outside.y()) < (collision_height / 2 + door_hitbox_size / 2);
        }
    }
    else if(_current_map == map_type::HOUSE_INSIDE)
    {
        // Tile-based collision for house_inside door, only when facing down
        if(_last_direction == yumi_sprite::direction::DOWN)
        {
            is_colliding = tile_x == 8 && tile_y == 15; // Only collide at (8, 15)
        }
    }

    if(is_colliding)
    {
        // Show AsprBlinker above Yumi's head
        int aspr_x = player_pos.x().integer();
        int aspr_y = player_pos.y().integer() - yumi_sprite::yumi::sprite_height(); // Above Yumi
        _aspr_blinker = aspr_anim::AsprBlinker("dialog_right", aspr_y, 2);
        _aspr_blinker.set_position(aspr_x, aspr_y);
        _aspr_blinker.set_camera(_camera); // Attach to camera
    }
    else
    {
        // Hide AsprBlinker when not colliding or wrong direction
        _aspr_blinker.hide();
    }

    // Handle input for new movement (only when not moving and no lockout)
    if(!_is_moving && _input_lockout <= 0)
    {
        if(bn::keypad::up_held())
        {
            int new_y = tile_y - 1;
            bool can_move = _current_map == map_type::HOUSE_OUTSIDE ?
                _house_outside_map->can_move_to(tile_x, new_y) :
                _house_inside_map->can_move_to(tile_x, new_y);
            if(can_move)
            {
                int origin_x = _current_map == map_type::HOUSE_OUTSIDE ? map::house_outside::ORIGIN_X : map::house_inside::ORIGIN_X;
                int origin_y = _current_map == map_type::HOUSE_OUTSIDE ? map::house_outside::ORIGIN_Y : map::house_inside::ORIGIN_Y;
                int tile_size = _current_map == map_type::HOUSE_OUTSIDE ? map::house_outside::TILE_SIZE : map::house_inside::TILE_SIZE;
                _target_pos = bn::fixed_point(
                    origin_x + tile_x * tile_size,
                    origin_y + new_y * tile_size - (yumi_sprite::yumi::sprite_height() / 2)
                );
                _last_direction = yumi_sprite::direction::UP;
                _player.set_direction(_last_direction); // Set direction at start
                _is_moving = true;
                _input_lockout = INPUT_LOCKOUT_MAX;
            }
            else if(_last_direction != yumi_sprite::direction::UP)
            {
                _last_direction = yumi_sprite::direction::UP;
                _player.set_direction(_last_direction);
            }
        }
        else if(bn::keypad::down_held())
        {
            int new_y = tile_y + 1;
            bool can_move = _current_map == map_type::HOUSE_OUTSIDE ?
                _house_outside_map->can_move_to(tile_x, new_y) :
                _house_inside_map->can_move_to(tile_x, new_y);
            if(can_move)
            {
                int origin_x = _current_map == map_type::HOUSE_OUTSIDE ? map::house_outside::ORIGIN_X : map::house_inside::ORIGIN_X;
                int origin_y = _current_map == map_type::HOUSE_OUTSIDE ? map::house_outside::ORIGIN_Y : map::house_inside::ORIGIN_Y;
                int tile_size = _current_map == map_type::HOUSE_OUTSIDE ? map::house_outside::TILE_SIZE : map::house_inside::TILE_SIZE;
                _target_pos = bn::fixed_point(
                    origin_x + tile_x * tile_size,
                    origin_y + new_y * tile_size - (yumi_sprite::yumi::sprite_height() / 2)
                );
                _last_direction = yumi_sprite::direction::DOWN;
                _player.set_direction(_last_direction); // Set direction at start
                _is_moving = true;
                _input_lockout = INPUT_LOCKOUT_MAX;
            }
            else if(_last_direction != yumi_sprite::direction::DOWN)
            {
                _last_direction = yumi_sprite::direction::DOWN;
                _player.set_direction(_last_direction);
            }
        }
        else if(bn::keypad::left_held())
        {
            int new_x = tile_x - 1;
            bool can_move = _current_map == map_type::HOUSE_OUTSIDE ?
                _house_outside_map->can_move_to(new_x, tile_y) :
                _house_inside_map->can_move_to(new_x, tile_y);
            if(can_move)
            {
                int origin_x = _current_map == map_type::HOUSE_OUTSIDE ? map::house_outside::ORIGIN_X : map::house_inside::ORIGIN_X;
                int origin_y = _current_map == map_type::HOUSE_OUTSIDE ? map::house_outside::ORIGIN_Y : map::house_inside::ORIGIN_Y;
                int tile_size = _current_map == map_type::HOUSE_OUTSIDE ? map::house_outside::TILE_SIZE : map::house_inside::TILE_SIZE;
                _target_pos = bn::fixed_point(
                    origin_x + new_x * tile_size,
                    origin_y + tile_y * tile_size - (yumi_sprite::yumi::sprite_height() / 2)
                );
                _last_direction = yumi_sprite::direction::LEFT;
                _player.set_direction(_last_direction); // Set direction at start
                _is_moving = true;
                _input_lockout = INPUT_LOCKOUT_MAX;
            }
            else if(_last_direction != yumi_sprite::direction::LEFT)
            {
                _last_direction = yumi_sprite::direction::LEFT;
                _player.set_direction(_last_direction);
            }
        }
        else if(bn::keypad::right_held())
        {
            int new_x = tile_x + 1;
            bool can_move = _current_map == map_type::HOUSE_OUTSIDE ?
                _house_outside_map->can_move_to(new_x, tile_y) :
                _house_inside_map->can_move_to(new_x, tile_y);
            if(can_move)
            {
                int origin_x = _current_map == map_type::HOUSE_OUTSIDE ? map::house_outside::ORIGIN_X : map::house_inside::ORIGIN_X;
                int origin_y = _current_map == map_type::HOUSE_OUTSIDE ? map::house_outside::ORIGIN_Y : map::house_inside::ORIGIN_Y;
                int tile_size = _current_map == map_type::HOUSE_OUTSIDE ? map::house_outside::TILE_SIZE : map::house_inside::TILE_SIZE;
                _target_pos = bn::fixed_point(
                    origin_x + new_x * tile_size,
                    origin_y + tile_y * tile_size - (yumi_sprite::yumi::sprite_height() / 2)
                );
                _last_direction = yumi_sprite::direction::RIGHT;
                _player.set_direction(_last_direction); // Set direction at start
                _is_moving = true;
                _input_lockout = INPUT_LOCKOUT_MAX;
            }
            else if(_last_direction != yumi_sprite::direction::RIGHT)
            {
                _last_direction = yumi_sprite::direction::RIGHT;
                _player.set_direction(_last_direction);
            }
        }
        else
        {
            _player.set_direction(_last_direction); // Ensure stationary frame when idle
        }
    }
    
    // Check for door interaction
    if(_is_colliding_with_door() && bn::keypad::a_pressed())
    {
        if(_current_map == map_type::HOUSE_OUTSIDE)
        {
            _switch_to_house_inside();
        }
        else if(_current_map == map_type::HOUSE_INSIDE)
        {
            _switch_to_house_outside();
        }
    }
    
    // Update player position
    if(_is_moving)
    {
        bn::fixed_point delta = _target_pos - _current_pos;
        bn::fixed distance = bn::sqrt(delta.x() * delta.x() + delta.y() * delta.y());
        
        if(distance <= MOVE_SPEED)
        {
            // Reached target
            _current_pos = _target_pos;
            _player.set_position(_current_pos.x().integer(), _current_pos.y().integer());
            _is_moving = false;
        }
        else
        {
            // Move towards target
            bn::fixed_point direction = delta / distance;
            _current_pos += direction * MOVE_SPEED;
            _player.set_position(_current_pos.x().integer(), _current_pos.y().integer());
            _player.update_animation(); // Animate while moving
        }
    }
    
    // Update input lockout
    if(_input_lockout > 0)
    {
        _input_lockout--;
    }
    
    // Update map (text and overlay)
    if(_current_map == map_type::HOUSE_OUTSIDE)
        _house_outside_map->update(_player);
    else
        _house_inside_map->update(_player);
    
    // Pin camera to player, clamped to map boundaries
    bn::fixed min_camera_x, max_camera_x, min_camera_y, max_camera_y;
    if(_current_map == map_type::HOUSE_OUTSIDE)
    {
        min_camera_x = map::house_outside::ORIGIN_X + SCREEN_WIDTH / 2;
        max_camera_x = map::house_outside::ORIGIN_X + (map::house_outside::MAP_WIDTH * map::house_outside::TILE_SIZE) - SCREEN_WIDTH / 2;
        min_camera_y = map::house_outside::ORIGIN_Y + SCREEN_HEIGHT / 2;
        max_camera_y = map::house_outside::ORIGIN_Y + (map::house_outside::MAP_HEIGHT * map::house_outside::TILE_SIZE) - SCREEN_HEIGHT / 2;
    }
    else
    {
        min_camera_x = map::house_inside::ORIGIN_X + SCREEN_WIDTH / 2;
        max_camera_x = map::house_inside::ORIGIN_X + (map::house_inside::MAP_WIDTH * map::house_inside::TILE_SIZE) - SCREEN_WIDTH / 2;
        min_camera_y = map::house_inside::ORIGIN_Y + SCREEN_HEIGHT / 2;
        max_camera_y = map::house_inside::ORIGIN_Y + (map::house_inside::MAP_HEIGHT * map::house_inside::TILE_SIZE) - SCREEN_HEIGHT / 2;
    }
    bn::fixed_point target_camera_pos = _current_pos;
    bn::fixed clamped_camera_x = bn::clamp(target_camera_pos.x(), min_camera_x, max_camera_x);
    bn::fixed clamped_camera_y = bn::clamp(target_camera_pos.y(), min_camera_y, max_camera_y);
    _camera.set_position(bn::fixed_point(clamped_camera_x, clamped_camera_y)); // No camera offset

    // Update AsprBlinker animation
    _aspr_blinker.update();
}

void rpg_core::run()
{
    bn::core::init();
    
    // Initialize text generator with correct font
    bn::sprite_text_generator text_generator(common::variable_8x16_sprite_font);
    
    // Create player at tile (6, 12) with offset using singleton
    int start_tile_x = 6;
    int start_tile_y = 12;
    int start_x = map::house_outside::ORIGIN_X + start_tile_x * map::house_outside::TILE_SIZE;
    int start_y = map::house_outside::ORIGIN_Y + start_tile_y * map::house_outside::TILE_SIZE - (yumi_sprite::yumi::sprite_height() / 2);
    yumi_sprite::yumi& player = yumi_sprite::yumi::get_instance(start_x, start_y, 2); // Use singleton
    
    // Center camera on player
    bn::camera_ptr camera = bn::camera_ptr::create(start_x, start_y);
    player.sprite().set_camera(camera);
    
    // Create RPG core
    rpg_core core(text_generator, player, camera);
    
    while(true)
    {
        core.update();
        bn::core::update();
    }
}