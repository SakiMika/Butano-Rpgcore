#ifndef RPGCORE_H
#define RPGCORE_H
#include "bn_sprite_ptr.h"
#include "bn_camera_ptr.h"
#include "bn_fixed_point.h"
#include "bn_optional.h"
#include "yumi_sprite.h"
#include "map.h"
#include "aspr_anim.h"

class rpg_core
{
public:
    rpg_core(bn::sprite_text_generator& text_generator, yumi_sprite::yumi& player, bn::camera_ptr& camera);
    
    void update();
    static void run(); // New function to handle game initialization and loop
    
private:
    enum class map_type { HOUSE_OUTSIDE, HOUSE_INSIDE }; // Tracks current map

    bn::sprite_text_generator& _text_generator; // Store text generator for both maps
    bn::optional<map::house_outside> _house_outside_map;
    bn::optional<map::house_inside> _house_inside_map;
    yumi_sprite::yumi& _player;
    bn::camera_ptr& _camera;
    map_type _current_map; // Current map type
    bn::fixed_point _door_pos_outside; // Position of obj_doorhos in house_outside
    bn::fixed_point _door_pos_inside; // Position of obj_door in house_inside
    aspr_anim::AsprBlinker _aspr_blinker; // Aspr sprite above Yumi when colliding with door
    
    bn::fixed_point _current_pos;
    bn::fixed_point _target_pos;
    static constexpr bn::fixed MOVE_SPEED = 1.0; // Slower movement, 16 frames per tile
    bool _is_moving;
    yumi_sprite::direction _last_direction;
    int _input_lockout;
    
    static constexpr int INPUT_LOCKOUT_MAX = 4; // Frames to lock input after reaching tile
    
    // Screen dimensions (GBA resolution)
    static constexpr int SCREEN_WIDTH = 240;
    static constexpr int SCREEN_HEIGHT = 160;

    bool _is_colliding_with_door() const; // Check collision with door
    void _switch_to_house_inside(); // Switch to house_inside map
    void _switch_to_house_outside(); // Switch to house_outside map
};
#endif