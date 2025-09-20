#define SCREEN_WIDTH 1440
#define SCREEN_HEIGHT 900
#define MAP_WIDTH 24
#define MAP_HEIGHT 24

#define IDX_W 0
#define IDX_A 1
#define IDX_S 2
#define IDX_D 3

// NOTE: this way, every translation unit gets a copy of the constant.
// Alternative: extern; in the future see, how these are used across the project.
static const double PLAYER_MOVEMENT_SPEED = 5.0;
static const double PLAYER_ROTATION_SPEED = 0.0007;