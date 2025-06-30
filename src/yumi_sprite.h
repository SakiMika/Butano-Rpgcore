#ifndef YUMI_SPRITE_H
#define YUMI_SPRITE_H

#include "bn_sprite_ptr.h"
#include "bn_fixed_point.h"

namespace yumi_sprite
{
    enum class direction { UP, DOWN, LEFT, RIGHT };
    
    class yumi
    {
    public:
        static yumi& get_instance(int x = 0, int y = 0, int priority = 1);
        
        void move_to(int x, int y, direction dir);
        void set_position(int x, int y);
        void set_direction(direction dir);
        void update_animation();
        void set_visible(bool visible);
        
        bn::sprite_ptr& sprite() { return _sprite; }
        const bn::sprite_ptr& sprite() const { return _sprite; }
        static constexpr int sprite_height() { return _sprite_height; }
        static constexpr int sprite_width() { return _sprite_width; }
        static constexpr int collision_width() { return _collision_width; }
        static constexpr int collision_height() { return _collision_height; }
        
    private:
        yumi(int x, int y, int priority);
        
        bn::sprite_ptr _sprite;
        direction _current_direction;
        int _current_frame;
        int _frame_counter;
        static constexpr int _animation_speed = 6; // ~200ms per frame for walking feel
        static constexpr int _frames_per_direction = 3;
        static constexpr int _sprite_width = 32; // Updated to 32x32 sprite
        static constexpr int _sprite_height = 32;
        static constexpr int _collision_width = 16; // 16x32 collision box
        static constexpr int _collision_height = 32;
        
        void _update_sprite_frame();
    };
}

#endif