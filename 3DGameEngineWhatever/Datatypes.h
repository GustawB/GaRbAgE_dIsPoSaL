struct Vector2D {
    double x;
    double y;
} typedef Vector2D;

struct Wall {
    Vector2D A;
    Vector2D B;
    int color;
    int neighbour; 
} typedef Wall;

struct Sector {
    int num_walls;
    Wall* walls;
} typedef Sector;

static inline Vector2D perp_clockwise(const Vector2D* vec)
{
    Vector2D res;
    res.x = vec->y;
    res.y = -vec->x;
    return res;
}

static inline void div_vec_by_vec(Vector2D* a, const Vector2D* b)
{
    a->x /= b->x;
    a->x /= b->x;
}

static inline Vector2D div_vec_by_vec_c(const Vector2D* a, const Vector2D* b)
{
    Vector2D res;
    res.x = a->x / b->x;
    res.y = a->x / b->x;
    return res;
}

static inline void div_vec_by_double(Vector2D* a, double b)
{
    a->x /= b;
    a->y /= b;
}

static inline Vector2D div_vec_by_double_c(const Vector2D* a, double b)
{
    Vector2D res;
    res.x = a->x / b;
    res.y = a->y / b;
    return res;
}

static inline void mult_vec_by_vec(Vector2D* a, const Vector2D* b)
{
    a->x *= b->x;
    a->y *= b->y;
}

static inline Vector2D mult_vec_by_vec_c(const Vector2D* a, const Vector2D* b)
{
    Vector2D res;
    res.x = a->x * b->x;
    res.y = a->y * b->y;
    return res;
}

static inline void mult_vec_by_double(Vector2D* a, double b)
{
    a->x *= b;
    a->y *= b;
}

static inline Vector2D mult_vec_by_double_c(const Vector2D* a, double b)
{
    Vector2D res;
    res.x = a->x * b;
    res.y = a->y * b;
    return res;
}

static inline void add_vec_to_vec(Vector2D* a, const Vector2D* b)
{
    a->x += b->x;
    a->y += b->y;
}

static inline Vector2D add_vec_to_vec_c(const Vector2D* a, const Vector2D* b)
{
    Vector2D res;
    res.x = a->x + b->x;
    res.y = a->y + b->y;
    return res;
}

static inline void add_vec_to_double(Vector2D* a, double b)
{
    a->x += b;
    a->y += b;
}

static inline Vector2D add_vec_to_double_c(const Vector2D* a, double b)
{
    Vector2D res;
    res.x = a->x + b;
    res.y = a->y + b;
    return res;
}

static inline void sub_vec_from_vec(Vector2D* a, const Vector2D* b)
{
    a->x -= b->x;
    a->y -= b->y;
}

static inline Vector2D sub_vec_from_vec_c(const Vector2D* a, const Vector2D* b)
{
    Vector2D res;
    res.x = a->x - b->x;
    res.y = a->y - b->y;
    return res;
}

static inline void sub_double_from_vec(Vector2D* a, double b)
{
    a->x -= b;
    a->y -= b;
}

static inline Vector2D sub_double_from_vec_c(const Vector2D* a, double b)
{
    Vector2D res;
    res.x = a->x - b;
    res.y = a->y - b;
    return res;
}