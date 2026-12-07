#ifndef LISTA_H
#define LISTA_H

#include "objetos.h"
#include <stdbool.h>

/* ------------------
 * Mientras se edita un nivel, cada objeto que se coloca vive en un nodo de
 * esta lista.
 * ------------------
*/
struct nodo
{
    ObjetoNivel dato; 
    struct nodo *link;  
};

struct nodo *lista_crear_nodo(ObjetoNivel dato);

bool lista_agregar(struct nodo **head, ObjetoNivel dato);
bool lista_agregar_final(struct nodo **head, ObjetoNivel dato);

/* ------------------
 * Eliminar por posició
*/
bool lista_eliminar(struct nodo **head, int posicion);
bool lista_eliminar_nodo(struct nodo **head, struct nodo *objetivo);

/* ------------------
 * Liberar todos los nodos y dejar *head en NULL.
 * ------------------
*/
void lista_liberar(struct nodo **head);

/* ------------------
 * Consultas
 * ------------------
*/
int lista_contar(const struct nodo *head);
// lista_contiene hay un duplicado exacto (mismo tipo, casilla y giro)
bool lista_contiene(const struct nodo *head, const ObjetoNivel *objeto);
//lista_buscar_en_casilla: el de más arriba que cubre la casilla (px, py)
struct nodo *lista_buscar_en_casilla(struct nodo *head, int px, int py);
// lista_buscar_anclado    = el que tiene su ancla EXACTAMENTE en (px, py);
 //así la selección del editor sobrevive a deshacer/rehacer
struct nodo *lista_buscar_anclado(struct nodo *head, int px, int py);
// lista_buscar_encimado   = el primero que se encima con "objeto", sin contar a "ignorar"
struct nodo *lista_buscar_encimado(struct nodo *head, const ObjetoNivel *objeto, const struct nodo *ignorar);

/* ------------------
 * Copia profunda (nodos nuevos). Para deshacer/rehacer: se guarda una copia
 * de la lista antes de cada cambio.
 * ------------------
*/
bool lista_copiar(const struct nodo *origen, struct nodo **destino);

/* ------------------
 * Depuración: imprime la lista en la consola.
 * ------------------
*/
void lista_imprimir(const struct nodo *head);

#endif
