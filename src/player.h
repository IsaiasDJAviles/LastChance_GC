#ifndef PLAYER_H
#define PLAYER_H

#include "raylib.h"
#include <stdbool.h>

/* Jugador en modo cubo. Aislado del resto del juego para poder añadir
 * otros modos (nave, bola...) más adelante sin tocar la escena. */
typedef struct {
    Vector2 pos;       /* centro, en unidades de mundo */
    float   vy;
    float   rotation;  /* grados */
    bool    onGround;
} Player;

void      Player_Init(Player *p, Vector2 center);
void      Player_Step(Player *p, float dt, bool jumpHeld);
Rectangle Player_Hitbox(const Player *p);
void      Player_Draw(const Player *p);

#endif /* PLAYER_H */
