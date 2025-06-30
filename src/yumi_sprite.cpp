#include "yumi_sprite.h"
#include "bn_sprite_items_yumi.h"
#include "bn_core.h"
#include "bn_sprite_tiles_ptr.h"
#include "bn_math.h"

namespace yumi_sprite
{
    namespace
    {
        struct animation_frame
        {
            int frame_index;
            bool flip;
        };

        const animation_frame down_frames[] = {{0, false}, {1, false}, {2, false}};
        const animation_frame up_frames[] = {{3, false}, {4, false}, {5, false}};
        const animation_frame left_frames[] = {{6, false}, {7, false}, {8, false}};
        const animation_frame right_frames[] = {{6, true}, {7, true}, {8, true}};
    }

    yumi& yumi::get_instance(int x, int y, int priority)
    {
        static yumi instance(x, y, priority);
        instance.set_position(x, y);
        instance._sprite.set_bg_priority(priority);
        instance.set_visible(true);
        return instance;
    }

    yumi::yumi(int x, int y, int priority)
        : _sprite(bn::sprite_items::yumi.create_sprite(x, y)),
          _current_direction(direction::DOWN),
          _current_frame(1),
          _frame_counter(0)
    {
        _sprite.set_bg_priority(priority);
        _update_sprite_frame();
    }

    void yumi::move_to(int x, int y, direction dir)
    {
        _current_direction = dir;
        _current_frame = 0;
        _frame_counter = 0;

        bn::fixed_point start_pos = _sprite.position();
        bn::fixed_point end_pos(x, y);
        bn::fixed_point delta = end_pos - start_pos;

        int steps = bn::max(bn::abs(delta.x()), bn::abs(delta.y())).integer();

        if(steps > 0)
        {
            bn::fixed_point step = delta / steps;
            for(int i = 0; i < steps; ++i)
            {
                _sprite.set_position(start_pos + (step * i));
                update_animation();
                bn::core::update();
            }
        }

        _sprite.set_position(end_pos);
        _current_frame = 1;
        _update_sprite_frame();
    }

    void yumi::set_position(int x, int y)
    {
        _sprite.set_position(x, y);
    }

    void yumi::set_direction(direction dir)
    {
        _current_direction = dir;
        _current_frame = 1;
        _frame_counter = 0;
        _update_sprite_frame();
    }

    void yumi::set_visible(bool visible)
    {
        _sprite.set_visible(visible);
    }

    void yumi::update_animation()
    {
        if(_frame_counter % _animation_speed == 0)
        {
            _current_frame = (_current_frame + 1) % _frames_per_direction;
            _update_sprite_frame();
        }
        _frame_counter++;
    }

    void yumi::_update_sprite_frame()
    {
        const animation_frame* frames;
        switch(_current_direction)
        {
            case direction::UP: frames = up_frames; break;
            case direction::DOWN: frames = down_frames; break;
            case direction::LEFT: frames = left_frames; break;
            case direction::RIGHT: frames = right_frames; break;
            default: frames = down_frames; break;
        }

        _sprite.set_tiles(
            bn::sprite_items::yumi.tiles_item().create_tiles(frames[_current_frame].frame_index)
        );
        _sprite.set_horizontal_flip(frames[_current_frame].flip);
    }
}