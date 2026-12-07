#ifndef NIVEL_H
#define NIVEL_H

#include "config.h"
#include "objetos.h"
#include "lista.h"
#include <stdbool.h>


typedef struct {
    int numero;   
    int musica;  
    struct nodo *objetos; 
} Nivel;

/* ------------------
 * Nivel vacío, sin música. Llamar una vez antes de usarlo.
 *  Nivel_Vaciar  = borra los objetos, conserva número y música.
 *  Nivel_Liberar = libera la lista (al cerrar).
 * ------------------
*/
void Nivel_Iniciar(Nivel *nivel, int numero);
void Nivel_Vaciar(Nivel *nivel);
void Nivel_Liberar(Nivel *nivel);

/* ------------------
 * Ruta del archivo del nivel: "niveles/nivelN.txt".
 * Usa TextFormat de raylib: copia el texto si lo necesitas guardar.
 * ------------------
*/
const char *Nivel_Ruta(int numero);

/* ------------------
 * Edición.
 *  Nivel_PuedeColocar: el objeto es válido (dentro del escenario) y su área
 *    no se encima con ningún otro; "ignorar" es el nodo que se está moviendo
 *    (o NULL) y no cuenta como obstáculo.
 *  Nivel_Agregar: usa Nivel_PuedeColocar, normaliza la rotación (los
 *    portales no giran) y rechaza pasar de MAX_OBJETOS.
 *  Nivel_QuitarEn: borra el objeto de más arriba que cubra la casilla
 *    (sirve para objetos 2x2 y portales 1x3).
 *  Nivel_BuscarAnclado: el objeto cuya ancla está justo en (px, py).
 * ------------------
*/
bool Nivel_PuedeColocar(const Nivel *nivel, const ObjetoNivel *objeto, const struct nodo *ignorar);
bool Nivel_Agregar(Nivel *nivel, ObjetoNivel objeto);
bool Nivel_QuitarEn(Nivel *nivel, int px, int py);
struct nodo *Nivel_ObjetoEn(Nivel *nivel, int px, int py);
struct nodo *Nivel_BuscarAnclado(Nivel *nivel, int px, int py);
int  Nivel_Cantidad(const Nivel *nivel);

/* ------------------
 * Donde termina el nivel
 * ------------------
*/
float Nivel_FinX(const Nivel *nivel);

/* ------------------
 * Archivo. Nivel_Guardar crea la carpeta niveles/ si no existe.
 * Nivel_Cargar no toca el nivel actual si el archivo no existe o está
 * dañado (lee primero en una lista aparte).
 * ------------------
*/
bool Nivel_Guardar(const Nivel *nivel);
bool Nivel_Cargar(Nivel *nivel, int numero);

#endif
