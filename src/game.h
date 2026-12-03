#ifndef GAME_H
#define GAME_H

#include "raylib.h"
#include "level.h"
#include "player.h"
#include <stdbool.h>

#define GAME_MAX_PARTICLES 40

typedef struct {
    Vector2 pos, vel;
    float   life, maxLife, size;
    Color   color;
} Particle;

typedef enum {
    GAME_PLAYING,
    GAME_DEAD,
    GAME_COMPLETE
} GameStatus;

/* Escena de prueba: juega el nivel tal como está en el editor. */
typedef struct {
    const Level *level;  /* solo lectura: jugar nunca modifica el nivel */
    Player       player;
    Camera2D     cam;
    GameStatus   status;

    float accumulator;   /* para el paso fijo de física */
    float stateTimer;
    float endX;
    float bestProgress;
    int   attempts;

    bool jumpLocked;     /* evita saltar con el mismo clic que inició el juego */
    bool showHitboxes;
    bool exitRequested;  /* la escena principal lo consume */

    Particle particles[GAME_MAX_PARTICLES];
} Game;

void Game_Start(Game *g, const Level *level);
void Game_Update(Game *g, float dt);
void Game_Draw(const Game *g);

#endif /* GAME_H */
