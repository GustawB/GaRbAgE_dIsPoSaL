#define SDL_MAIN_USE_CALLBACKS 1 

#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>

#include "Constants.h"
#include "PlayerMovement.h"
#include "Errors.h"

#define abs(x) ((x)<0 ? -(x) : (x))
#define M_PI 3.14159265358979323846

static SDL_Window *window = NULL;
static SDL_Renderer *renderer = NULL;
static SDL_Texture *texture = NULL;
static int key_state[4] = { false, false, false, false };

// NOTE: fast because branching is avoided.
int sign(int x) {
    return (x > 0) - (x < 0);
}

int current_sector = 0;
Wall walls[6] = {
            {
                {0, 0},
                {10, 0},
                0xFFFFFFFF,
                -1
            },
            {
                {10, 0},
                {15, -5},
                0x00FF00FF,
                1
            },
            {
                {15, -5},
                {10, -10},
                0x0000FFFF,
                -1
            },
            {
                {10, -10},
                {0, -10},
                0xFFF000FF,
                -1
            },
            {
                {0, -10},
                {-5, -5},
                0xFF0000FF,
                -1
            },
            {
                {-5, -5},
                {0, 0},
                0xFF0000FF,
                -1
            },
        };

Wall new_room[3] = {
            {
                {10, 0},
                {20, -1},
                0xFF0000FF,
                -1
            },
            {
                {20, -1},
                {15, -5},
                0xF0FF0FFF,
                -1
            },
            {
                {10, 0},
                {15, -5},
                0xFFFFFFFF,
                -1
            },
        };

Sector world_map[2] = {
    {
        .num_walls = 6,
        .walls = walls,
    },
    {
        .num_walls = 3,
        .walls = new_room,
    }
};

/*
Wall walls[3] = {
    {
        {-5, 0},
        {15, 0},
        0xFF0000FF,
        -1
    },
    {
        {15, 0},
        {5, -15},
        0x00FF00FF,
        -1
    },
    {
        {5, -15},
        {-5, 0},
        0x0000FFFF,
        -1
    }
};

Sector world_map[1] = {
    {
        .num_walls = 3,
        .walls = walls,
    }
};*/

Vector2D pos = {5, -1};    //x and y start position
Vector2D dir = {1, 0};     //initial direction vector
Vector2D plane = {0, 0.66}; //the 2d raycaster version of camera plane

double time = 0; //time of current frame
double oldTime = 0; //time of previous frame
double frameTime = 0.0;
double FPS = 0.0;

SDL_AppResult SDL_AppInit(void **appstate, int argc, char *argv[])
{
    SDL_SetAppMetadata("Raycaster", "0.0", "com.example.raycaster");

    if (!SDL_Init(SDL_INIT_VIDEO)) {
        SDL_Log("Couldn't initialize SDL: %s", SDL_GetError());
        return SDL_APP_FAILURE;
    }

    if (!SDL_CreateWindowAndRenderer("Raycaster", SCREEN_WIDTH, SCREEN_HEIGHT, 0, &window, &renderer)) {
        SDL_Log("Couldn't create window and renderer: %s", SDL_GetError());
        return SDL_APP_FAILURE;
    }

    texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_STREAMING, SCREEN_WIDTH, SCREEN_HEIGHT);
    if (!texture) {
        SDL_Log("Couldn't create texture: %s", SDL_GetError());
        return SDL_APP_FAILURE;
    }

    if (!SDL_SetWindowRelativeMouseMode(window, true)) {
        SDL_Log("Couldn't set relative mouse mode: %s", SDL_GetError());
        return SDL_APP_FAILURE;
    }

    return SDL_APP_CONTINUE;
}

SDL_AppResult SDL_AppEvent(void *appstate, SDL_Event *event)
{
    //frameTime = (time - oldTime) / 1000.0; //frameTime is the time this frame has taken, in seconds
    //speed modifiers
    double moveSpeed = frameTime * 5.0; //the constant value is in squares/second
    double rotSpeed = frameTime * 3.0; //the constant value is in radians/second

    if (event->type == SDL_EVENT_QUIT) {
        return SDL_APP_SUCCESS;
    } 
    else if (event->type == SDL_EVENT_KEY_DOWN ) {
        if(event->key.key == SDLK_W) key_state[IDX_W] = true;
        else if(event->key.key == SDLK_A) key_state[IDX_A] = true;
        else if(event->key.key == SDLK_S) key_state[IDX_S] = true;
        else if(event->key.key == SDLK_D) key_state[IDX_D] = true;
    }
    else if (event->type == SDL_EVENT_KEY_UP)
    {
        if(event->key.key == SDLK_W) key_state[IDX_W] = false;
        else if(event->key.key == SDLK_A) key_state[IDX_A] = false;
        else if(event->key.key == SDLK_S) key_state[IDX_S] = false;
        else if(event->key.key == SDLK_D) key_state[IDX_D] = false;
    }
    else if (event->type == SDL_EVENT_MOUSE_MOTION)
    {
        //rotate camera
        rotate_player_position(&dir, &plane, event->motion.xrel);
    }

    return SDL_APP_CONTINUE;
}

SDL_AppResult SDL_AppIterate(void *appstate)
{
    // Log key states
    //SDL_Log("W: %d, A: %d, S: %d, D: %d", key_state[IDX_W], key_state[IDX_A], key_state[IDX_S], key_state[IDX_D]);
    //timing for input and FPS counter
    oldTime = time;
    time = SDL_GetTicks();

    SDL_Surface* surface;
    uint32_t* pixels;
    int pitch;
    if (SDL_LockTexture(texture, NULL, (void**)&pixels, &pitch))
    {
        int row_len = pitch/sizeof(uint32_t);

        // Clean up pixel buffer.
        memset(pixels, 0, SCREEN_HEIGHT * pitch);
        
        for(int x = 0; x < SCREEN_WIDTH; ++x)
        {
            //calculate ray position and direction
            double cameraX = 2 * ((double)x / SCREEN_WIDTH) - 1; //x-coordinate in camera space
            int curr_color = 0;

            double rayDirX = dir.x + plane.x * cameraX;
            double rayDirY = dir.y + plane.y * cameraX;
            
            // Convert ray direction to straight equation.
            double dir_a = 0;
            if (rayDirX != 0) {dir_a = rayDirY / rayDirX;}
            double dir_b = pos.y - dir_a * pos.x;
            //SDL_Log("Dir_a: %f, Dir_b: %f", dir_a, dir_b);
            double total_dist = 0;

            int alg_curr_sect = current_sector;
            Wall* prev_wall = NULL;
            while(alg_curr_sect != -1)
            {
                if (alg_curr_sect != 0) {
                    SDL_Log("total_dist: %f", total_dist);
                }
                int best_wall = -1;
                double current_min_dist = INT64_MAX;
                // Find the closest wall in the current sector;
                for (int i = 0; i < world_map[alg_curr_sect].num_walls; ++i)
                {
                    // Find the equation of the straight line that represents the wall.
                    double change_x = world_map[alg_curr_sect].walls[i].B.x - world_map[alg_curr_sect].walls[i].A.x;
                    double change_y = world_map[alg_curr_sect].walls[i].B.y - world_map[alg_curr_sect].walls[i].A.y;
                    double a = 0;
                    if (change_x != 0) {a = change_y / change_x;}
                    double b = world_map[alg_curr_sect].walls[i].A.y - a * world_map[alg_curr_sect].walls[i].A.x;

                    // Find the intersection of the line with the ray.
                    double intersection_x =  0;
                    if ((dir_a - a) != 0) { intersection_x = (b - dir_b) / (dir_a - a); }
                    double intersection_y = a * intersection_x + b;
                    //SDL_Log("i: %i, Intersection_x: %f, Intersection_y: %f", i,  intersection_x, intersection_y);
                    // check if intersection is not nan
                    if (intersection_x != intersection_x || intersection_y != intersection_y)
                    {
                        continue;
                    }
                    else
                    {
                        double minX = fmin(world_map[alg_curr_sect].walls[i].A.x, world_map[alg_curr_sect].walls[i].B.x);
                        double maxX = fmax(world_map[alg_curr_sect].walls[i].A.x, world_map[alg_curr_sect].walls[i].B.x);
                        double minY = fmin(world_map[alg_curr_sect].walls[i].A.y, world_map[alg_curr_sect].walls[i].B.y);
                        double maxY = fmax(world_map[alg_curr_sect].walls[i].A.y, world_map[alg_curr_sect].walls[i].B.y);
                        Vector2D ref_point = {(world_map[alg_curr_sect].walls[i].B.x + world_map[alg_curr_sect].walls[i].A.x) /2,
                                                (world_map[alg_curr_sect].walls[i].B.y + world_map[alg_curr_sect].walls[i].A.y) /2};
                        Vector2D ref_dir = {ref_point.x - pos.x, ref_point.y - pos.y};
                        double dot_product = ref_dir.x * rayDirX + ref_dir.y * rayDirY;

                        if(dot_product > 0)
                        {   
                            if (intersection_x >= minX && intersection_x <= maxX &&
                                intersection_y >= minY && intersection_y <= maxY)

                            {
                                // Compute distance
                                double distance = sqrt(pow(intersection_x - pos.x, 2) + pow(intersection_y - pos.y, 2));

                                // Compute angle corrections
                                double player_angle = atan2(dir.y, dir.x);
                                double ray_angle = atan2(rayDirY, rayDirX);
                                double angle_after_player = ray_angle - player_angle;
                                while (angle_after_player < -M_PI) angle_after_player += 2 * M_PI;
                                while (angle_after_player > M_PI) angle_after_player -= 2 * M_PI;

                                // Apply fish-eye correction first
                                //
                                double corrected_distance = distance * cos(angle_after_player);
                                if(alg_curr_sect != 0 && prev_wall != NULL) {
                                    SDL_Log("i: %i, distance: %f, corrected_distance: %f", i, distance, corrected_distance);
                                }

                                if (corrected_distance < current_min_dist && (prev_wall == NULL ||
                                    prev_wall->A.x != world_map[alg_curr_sect].walls[i].A.x ||
                                    prev_wall->A.y != world_map[alg_curr_sect].walls[i].A.y ||
                                    prev_wall->B.x != world_map[alg_curr_sect].walls[i].B.x ||
                                    prev_wall->B.y != world_map[alg_curr_sect].walls[i].B.y)) {
                                    current_min_dist = corrected_distance;
                                    curr_color = world_map[alg_curr_sect].walls[i].color;
                                    best_wall = i;
                                }

                            }
                        }
                        else
                        {
                            SDL_Log("dot_product: %f", dot_product);
                        }
                    }
                }
                if(alg_curr_sect != 0) {
                    SDL_Log("best_wall: %i, current_min_dist: %f", best_wall, current_min_dist);
                }
                if(best_wall == -1) 
                {
                    alg_curr_sect = -1;
                    break;
                }
                prev_wall = &world_map[alg_curr_sect].walls[best_wall];
                alg_curr_sect = world_map[alg_curr_sect].walls[best_wall].neighbour;
                total_dist = current_min_dist;
            }

            // Calculate the height of the wall.
            int line_height = (int)(SCREEN_HEIGHT / total_dist);
            int drawStart = -line_height / 2 + SCREEN_HEIGHT / 2;
            if(drawStart < 0)
                drawStart = 0;
            int drawEnd = line_height / 2 + SCREEN_HEIGHT / 2;
            if(drawEnd >= SCREEN_HEIGHT)
                drawEnd = SCREEN_HEIGHT - 1;

            //draw the pixels of the stripe as a vertical line
            for (int k = drawStart; k < drawEnd; ++k)
            {
                pixels[k*row_len + x] = curr_color;
            }
        }
        SDL_UnlockTexture(texture);
    }
    else
    {
        SDL_Log("Failed to lock texture: %s", SDL_GetError());
        return SDL_APP_FAILURE;
    }

    frameTime = (time - oldTime) / 1000.0; //frameTime is the time this frame has taken, in seconds
    //Update player pos
    //update_player_position(&dir, &pos, frameTime, world_map, key_state);
    FPS = 60.0 / frameTime;
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, SDL_ALPHA_OPAQUE);
    SDL_RenderClear(renderer);
    SDL_RenderTexture(renderer, texture, NULL, NULL);
    SDL_SetRenderDrawColor(renderer, 255, 255, 255, SDL_ALPHA_OPAQUE);
    char* text = malloc(20*sizeof(char));
    sprintf(text, "%f FPS", FPS);
    SDL_RenderDebugText(renderer, 272, 100, text);
    SDL_RenderPresent(renderer);
    free(text);

    return SDL_APP_CONTINUE;
}

void SDL_AppQuit(void *appstate, SDL_AppResult result)
{
    SDL_DestroyTexture(texture);
    // Window and renderer will apparently be cleaned-up
    // by the SDL itself.
}