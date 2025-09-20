#include "Datatypes.h"
#include "Constants.h"
#include <SDL3/SDL.h>
#include <math.h>

void update_player_position(const Vector2D* direction, Vector2D* position,
    double frame_time, const int map[MAP_HEIGHT][MAP_WIDTH], const int* state)
{
    Vector2D update = { 0, 0 };
    Vector2D perp_update = perp_clockwise(direction);
    mult_vec_by_double(&perp_update, -PLAYER_MOVEMENT_SPEED * frame_time);
    Vector2D movement = mult_vec_by_double_c(direction, 
        PLAYER_MOVEMENT_SPEED * frame_time);
    
    int fb_state = 0;
    if (state[IDX_W])
    {
        SDL_Log("W");
        add_vec_to_vec(&update, &movement);
        fb_state += 1;
    }
    if (state[IDX_S])
    {
        SDL_Log("S");
        sub_vec_from_vec(&update, &movement);
        fb_state -= 1;
    }
    int lr_state = 0;
    if (state[IDX_D])
    {
        SDL_Log("D");
        sub_vec_from_vec(&update, &perp_update);
        lr_state += 1;
    }
    if(state[IDX_A])
    {
        SDL_Log("A");
        add_vec_to_vec(&update, &perp_update);
        lr_state -= 1;
    }
    SDL_Log("FB: %d, LR: %d", fb_state, lr_state);
    if (fb_state != 0 && lr_state != 0)
    {
        div_vec_by_double(&update, 2);
    }

    // Simple collision detection.
    if(map[(int)(position->x + update.x)][(int)(position->y)] == 0) 
        position->x += update.x;
    if(map[(int)(position->x)][(int)(position->y + update.y)] == 0) 
        position->y += update.y;
}

void rotate_player_position(Vector2D* direction, Vector2D* plane, float mouse_movement)
{
    double rotation_angle = -PLAYER_ROTATION_SPEED * mouse_movement;
    double old_dir_x = direction->x;
    direction->x = direction->x * cos(rotation_angle) - direction->y * sin(rotation_angle);
    direction->y = old_dir_x * sin(rotation_angle) + direction->y * cos(rotation_angle);
    double old_plane_x = plane->x;
    plane->x = plane->x * cos(rotation_angle) - plane->y * sin(rotation_angle);
    plane->y = old_plane_x * sin(rotation_angle) + plane->y * cos(rotation_angle);
}