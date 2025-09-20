#include "Datatypes.h"

void update_player_position(const Vector2D* direction, Vector2D* position,
    double frame_time, const int map[MAP_HEIGHT][MAP_WIDTH], const int* state);

void rotate_player_position(Vector2D* direction, Vector2D* plane, float angle);