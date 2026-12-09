#ifndef MUSICA_H
#define MUSICA_H

#include "raylib.h"
#include "config.h"
#include <stdbool.h>


/* Pistas disponibles (carpeta music/). El número es el que se guarda en el
 * .txt del nivel.*/
typedef enum {
    PISTA_NINGUNA = -1,
    PISTA_ULTIMATE,
    PISTA_INFILTRATION,
    PISTA_THERMODYNAMIX,

    PISTA_CANTIDAD
} PistaId;

/* Ciclo de vida: Musica_Init DESPUÉS de InitWindow; Musica_Cerrar ANTES de CloseWindow. */
void Musica_Iniciar(void);
void Musica_Cerrar(void);

/* ------------------
 * Catálogo (para el menú desplegable).
 * Musica_Nombre(PISTA_NINGUNA) devuelve "Sin musica".
 * ------------------
*/
bool Musica_PistaValida(int pista);
const char *Musica_Nombre(int pista); 

/* Elegir la pista del nivel. Carga el mp3 (descarga el anterior).
 * Devuelve false si el archivo no existe; en ese caso queda sin música. */
bool Musica_Seleccionar(int pista);
int  Musica_Actual(void);

/* Control de reproducción */
void Musica_Reproducir(void);  
void Musica_Pausar(void);      
void Musica_Reanudar(void);     
void Musica_Reiniciar(void);    
void Musica_Detener(void);      
void Musica_Actualizar(void); 

bool  Musica_Sonando(void);
float Musica_Segundos(void);    /* tiempo reproducido de la pista actual   */

#endif
