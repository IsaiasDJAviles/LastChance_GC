#ifndef LISTA_H
#define LISTA_H

#include "objetos.h"
#include <stdbool.h>

/*
 * Mientras se edita un nivel, cada objeto que se coloca vive en un nodo de
 * esta lista. Al guardar, nivel.c la recorre de principio a fin y escribe
 * una línea por nodo en el .txt; al cargar, hace lo contrario.
*/
struct nodo
{
    LevelObject dato;   /* tipo, px, py, rotacion */
    struct nodo *link;  /* siguiente nodo o NULL  */
};

/* Crear un nodo suelto (link = NULL). Devuelve NULL si no hay memoria. */
struct nodo *lista_crear_nodo(LevelObject dato);

/* Agregar al inicio / al final. Devuelven false si no hay memoria. */
bool lista_agregar(struct nodo **head, LevelObject dato);
bool lista_agregar_final(struct nodo **head, LevelObject dato);

/* Eliminar por posición (0 = primer nodo) o por dirección del nodo.
 * Devuelven false si la posición o el nodo no existen. */
bool lista_eliminar(struct nodo **head, int posicion);
bool lista_eliminar_nodo(struct nodo **head, struct nodo *objetivo);

/* Liberar todos los nodos y dejar *head en NULL. */
void lista_liberar(struct nodo **head);

/* Consultas */
int lista_contar(const struct nodo *head);
bool lista_contiene(const struct nodo *head, const LevelObject *o); 
struct nodo *lista_buscar_en_casilla(struct nodo *head, int px, int py);

/* Copia profunda (nodos nuevos). Para deshacer/rehacer: se guarda una copia
 * de la lista antes de cada cambio. Devuelve NULL si la lista está vacía o
 * si faltó memoria (en ese caso no deja nada a medias). */
struct nodo *lista_copiar(const struct nodo *head);

/* Depuración: imprime la lista en la consola. */
void lista_imprimir(const struct nodo *head);

#endif