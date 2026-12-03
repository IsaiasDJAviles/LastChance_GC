#include "player.h"
#include "config.h"
#include <math.h>

void Player_Init(Player *p, Vector2 center)
{
    p->pos = center;
    p->vy = 0.0f;
    p->rotation = 0.0f;
    p->onGround = true;
}

void Player_Step(Player *p, float dt, bool jumpHeld)
{
    p->pos.x += PLAYER_SPEED * dt;

    /* Mantener presionado = saltar en cuanto toque el suelo (como en GD) */
    if (p->onGround && jumpHeld) {
        p->vy = -JUMP_VELOCITY;
        p->onGround = false;
    }

    p->vy += GRAVITY * dt;
    if (p->vy > MAX_FALL_SPEED) p->vy = MAX_FALL_SPEED;
    p->pos.y += p->vy * dt;

    const float half = PLAYER_SIZE * 0.5f;
    if (p->pos.y + half >= 0.0f) { /* suelo en y = 0 */
        p->pos.y = -half;
        p->vy = 0.0f;
        p->onGround = true;
    } else {
        p->onGround = false;
    }

    /* Gira en el aire y se acomoda al múltiplo de 90° más cercano al caer */
    if (!p->onGround) {
        p->rotation += PLAYER_ROT_SPEED * dt;
    } else {
        float target = roundf(p->rotation / 90.0f) * 90.0f;
        p->rotation += (target - p->rotation) * fminf(1.0f, dt * 30.0f);
    }
    if (p->rotation >= 360.0f) p->rotation -= 360.0f;
}

Rectangle Player_Hitbox(const Player *p)
{
    const float s = PLAYER_SIZE * 0.9f;
    return (Rectangle){ p->pos.x - s * 0.5f, p->pos.y - s * 0.5f, s, s };
}

static void Square(Vector2 c, float size, float rot, Color col)
{
    DrawRectanglePro((Rectangle){ c.x, c.y, size, size }, (Vector2){ size * 0.5f, size * 0.5f }, rot, col);
}

void Player_Draw(const Player *p)
{
    const float s = PLAYER_SIZE;
    Square(p->pos, s,         p->rotation, BLACK);
    Square(p->pos, s * 0.86f, p->rotation, COL_PLAYER_MAIN);
    Square(p->pos, s * 0.56f, p->rotation, BLACK);
    Square(p->pos, s * 0.44f, p->rotation, COL_PLAYER_SEC);
    Square(p->pos, s * 0.16f, p->rotation, BLACK);
}
