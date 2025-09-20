#include "stdio.h"
#include <stdlib.h>
#include <SDL3/SDL.h>

inline void ASSERT_INT(int err_code, const char* err_table, int line, const char* file)
{
    if (err_code != 0)
    {
        printf("%d encountered in FILE: %s; LINE: %i", err_table[err_code],
            file, line);
        exit(1);
    }
}

inline void ASSERT_PTR(void* ptr, int line, const char* file)
{
    if (ptr == NULL)
    {
        printf("NULL pointer encountered in FILE: %s; LINE: %i", file, line);
        exit(1);
    }
}

inline void ASSERT_BOOL(bool condition, int line, const char* file)
{
    if (!condition)
    {
        printf("Error: %s in FILE: %s; LINE: %i", SDL_GetError(), file, line);
        exit(1);
    }
}