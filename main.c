// Balls and their admirers — C + raylib
// Build: cc -O2 main.c -o balls -lraylib -lm -lpthread -ldl

#include "raylib.h"
#include <math.h>
#include <stdlib.h>
#include <stdint.h>
#include <time.h>

#define WIDTH        800
#define HEIGHT       600
#define TITLE        "Balls and their admirers"
#define BALL_COUNT   120
#define FPS          60

#define VMAX         120.0f      // px/s (speed cap)
#define ACCEL        140.0f      // px/s^2 (how strong we follow)
#define FRICTION     0.96f       // velocity damping per frame
#define RADIUS_MIN   6.0f
#define RADIUS_MAX   14.0f

typedef struct Ball {
    Vector2 pos;
    Vector2 vel;
    float radius;
    Color color;
    struct Ball *follows; // leader this ball follows
} Ball;

static Color PALETTE[] = {
    LIGHTGRAY, GRAY, DARKGRAY, YELLOW, GOLD, ORANGE, PINK, RED, MAROON,
    GREEN, LIME, DARKGREEN, SKYBLUE, BLUE, DARKBLUE, PURPLE, VIOLET,
    DARKPURPLE, BEIGE, BROWN, DARKBROWN
};
static const int PALETTE_N = sizeof(PALETTE)/sizeof(PALETTE[0]);

static float frand(float a, float b) { return a + (b - a) * (float)rand()/(float)RAND_MAX; }

static Vector2 vlimit(Vector2 v, float max) {
    float s = sqrtf(v.x*v.x + v.y*v.y);
    if (s > max && s > 0.0f) {
        float k = max / s;
        v.x *= k; v.y *= k;
    }
    return v;
}

static void init_balls(Ball *b, int n) {
    for (int i = 0; i < n; ++i) {
        b[i].radius = frand(RADIUS_MIN, RADIUS_MAX);
        b[i].pos = (Vector2){ frand(b[i].radius, WIDTH  - b[i].radius),
                              frand(b[i].radius, HEIGHT - b[i].radius) };
        b[i].vel = (Vector2){ frand(-VMAX*0.25f, VMAX*0.25f),
                              frand(-VMAX*0.25f, VMAX*0.25f) };
        b[i].color = PALETTE[rand() % PALETTE_N];
        // point to a random other ball as leader
        int j;
        do { j = rand() % n; } while (j == i);
        b[i].follows = &b[j];
    }
}

static void update_follow_velocity(Ball *p, float dt) {
    Ball *q = p->follows;
    Vector2 to = (Vector2){ q->pos.x - p->pos.x, q->pos.y - p->pos.y };

    // Wrap-around awareness so followers choose shortest path across edges
    if (to.x > WIDTH*0.5f)  to.x -= WIDTH;   else if (to.x < -WIDTH*0.5f)  to.x += WIDTH;
    if (to.y > HEIGHT*0.5f) to.y -= HEIGHT;  else if (to.y < -HEIGHT*0.5f) to.y += HEIGHT;

    // Seek (acceleration toward leader)
    float d = sqrtf(to.x*to.x + to.y*to.y) + 1e-5f;
    Vector2 dir = (Vector2){ to.x/d, to.y/d };
    p->vel.x += dir.x * ACCEL * dt;
    p->vel.y += dir.y * ACCEL * dt;

    // tiny noise so groups eventually merge
    p->vel.x += frand(-10.0f, 10.0f) * dt;
    p->vel.y += frand(-10.0f, 10.0f) * dt;

    // friction and speed cap
    p->vel.x *= FRICTION;
    p->vel.y *= FRICTION;
    p->vel = vlimit(p->vel, VMAX);
}

static void integrate(Ball *p, float dt) {
    p->pos.x += p->vel.x * dt;
    p->pos.y += p->vel.y * dt;

    // Toroidal wrap
    if (p->pos.x < -p->radius)         p->pos.x += WIDTH + 2.0f*p->radius;
    if (p->pos.x > WIDTH + p->radius)  p->pos.x -= WIDTH + 2.0f*p->radius;
    if (p->pos.y < -p->radius)         p->pos.y += HEIGHT + 2.0f*p->radius;
    if (p->pos.y > HEIGHT + p->radius) p->pos.y -= HEIGHT + 2.0f*p->radius;
}

int main(void) {
    srand((unsigned)time(NULL));
    InitWindow(WIDTH, HEIGHT, TITLE);
    SetTargetFPS(FPS);

    Ball balls[BALL_COUNT];
    init_balls(balls, BALL_COUNT);

    while (!WindowShouldClose()) {
        float dt = GetFrameTime();

        // Occasionally reshuffle leaders to keep things dynamic
        if ((GetRandomValue(0, 1000) == 0)) {
            for (int i = 0; i < BALL_COUNT; ++i) {
                int j; do { j = rand()%BALL_COUNT; } while (j == i);
                balls[i].follows = &balls[j];
            }
        }

        for (int i = 0; i < BALL_COUNT; ++i) update_follow_velocity(&balls[i], dt);
        for (int i = 0; i < BALL_COUNT; ++i) integrate(&balls[i], dt);

        BeginDrawing();
        ClearBackground(RAYWHITE);

        for (int i = 0; i < BALL_COUNT; ++i) {
            DrawCircleV(balls[i].pos, balls[i].radius, balls[i].color);

            // optional: small line to the leader (toggle with L key)
            if (IsKeyDown(KEY_L)) {
                Vector2 a = balls[i].pos;
                Vector2 b = balls[i].follows->pos;
                // draw shortest-wrap line
                Vector2 d = b;
                if (fabsf(b.x - a.x) > WIDTH*0.5f)  d.x += (b.x > a.x ? -WIDTH : WIDTH);
                if (fabsf(b.y - a.y) > HEIGHT*0.5f) d.y += (b.y > a.y ? -HEIGHT : HEIGHT);
                DrawLineEx(a, d, 1.0f, Fade(BLACK, 0.25f));
            }
        }

        DrawText("L: toggle links", 12, 12, 18, DARKGRAY);
        EndDrawing();
    }

    CloseWindow();
    return 0;
}
