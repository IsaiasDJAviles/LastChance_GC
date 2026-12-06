#ifndef NIVEL_H
#define NIVEL_H

#include "config.h"
#include "objetos.h"
#include "lista.h"
#include <stdbool.h>

/*
 guarda, busca, agrega, quita, carga y guarda
 */
typedef struct {
    int numero;
    int musica; 
    struct nodo *objetos; 
} Nivel;

/* Nivel vacío, sin música. Llamar una vez antes de usarlo. */
void Nivel_Iniciar(Nivel *n, int numero);
void Nivel_Vaciar(Nivel *n);
void Nivel_Liberar(Nivel *n); 

/* Ruta del archivo del nivel: "niveles/nivelN.txt".
 * Usa TextFormat de raylib: copia el texto si lo necesitas guardar. */
const char *Nivel_Ruta(int numero);

/* Edición. Nivel_Agregar rechaza objetos fuera del escenario, duplicados
 * exactos y más de MAX_OBJETOS. 
 Nivel_QuitarEn borra el objeto de más
 * arriba que cubra la casilla (sirve para objetos 2x2). 
*/
bool Nivel_Agregar(Nivel *n, LevelObject o);
bool Nivel_QuitarEn(Nivel *n, int px, int py);
struct nodo *Nivel_ObjetoEn(Nivel *n, int px, int py);
int Nivel_Cantidad(const Nivel *n);

/* X (en unidades de mundo) donde termina el nivel: 10 casillas después del
 * último objeto, y nunca menos de 24 casillas. 
 */
float Nivel_FinX(const Nivel *n);

/* Archivo. Nivel_Cargar no toca el nivel actual si el archivo no existe o
 * está dañado (lee primero en una lista aparte). 
 */
bool Nivel_Guardar(const Nivel *n);
bool Nivel_Cargar(Nivel *n, int numero);

#endif
