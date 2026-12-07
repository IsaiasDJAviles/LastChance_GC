#include "lista.h"
#include <stdio.h>
#include <stdlib.h>

/* ------------------
 * Crear un nuevo nodo
 * ------------------
*/
struct nodo *lista_crear_nodo(ObjetoNivel dato)
{
    /* Asignar memoria al nuevo nodo */
    struct nodo *nuevo = (struct nodo *)malloc(sizeof(struct nodo));
    if (!nuevo)
        return NULL;

    nuevo->dato = dato;
    nuevo->link = NULL;
    return nuevo;
}

/* ------------------
 * Agregar al inicio de la lista
 * ------------------
*/
bool lista_agregar(struct nodo **head, ObjetoNivel dato)
{
    struct nodo *nuevo = lista_crear_nodo(dato);
    if (!nuevo)
        return false;

    nuevo->link = *head; 
    *head = nuevo; 
    return true;
}

/* ------------------
 * Agregar al final de la lista
 * ------------------
*/
bool lista_agregar_final(struct nodo **head, ObjetoNivel dato)
{
    struct nodo *nuevo = lista_crear_nodo(dato);
    if (!nuevo)
        return false;

    if (*head == NULL)     /* lista vacía: el nuevo es el primero */
    {
        *head = nuevo;
        return true;
    }

    struct nodo *ultimo = *head;
    while (ultimo->link != NULL)
        ultimo = ultimo->link;

    ultimo->link = nuevo;
    return true;
}

/* ------------------
 * Eliminar por posición (0 = primero)
 * ------------------
*/
bool lista_eliminar(struct nodo **head, int posicion)
{
    if (posicion < 0 || *head == NULL)
        return false;

    struct nodo **actual = head;
    for (int i = 0; i < posicion && *actual; i++)
        actual = &(*actual)->link;

    if (*actual == NULL) 
        return false;

    struct nodo *eliminar = *actual;
    *actual = eliminar->link;
    free(eliminar); 
    return true;
}

/* ------------------
 * Eliminar un nodo conocido (el editor lo obtiene con lista_buscar_en_casilla)
 * ------------------
*/
bool lista_eliminar_nodo(struct nodo **head, struct nodo *objetivo)
{
    struct nodo **actual = head;
    while (*actual && *actual != objetivo)
        actual = &(*actual)->link;

    if (*actual == NULL)
        return false;

    *actual = objetivo->link;
    free(objetivo);
    return true;
}

/* ------------------
 * Liberar la memoria
 * ------------------
*/
void lista_liberar(struct nodo **head)
{
    struct nodo *actual = *head;
    while (actual)
    {
        struct nodo *siguiente = actual->link;  /* guardar antes de liberar */
        free(actual);
        actual = siguiente;
    }
    *head = NULL;
}

/* ------------------
 * Contar los nodos de la lista
 * ------------------
*/
int lista_contar(const struct nodo *head)
{
    int cantidad = 0;
    for (; head; head = head->link)
        cantidad++;
    return cantidad;
}

/* ------------------
 * Saber si ya hay un duplicado exacto (mismo tipo, casilla y giro) en la lista
 * ------------------
*/
bool lista_contiene(const struct nodo *head, const ObjetoNivel *objeto)
{
    for (; head; head = head->link)
        if (Objetos_Iguales(&head->dato, objeto))
            return true;
    return false;
}

/* ------------------
 * Si hay varios objetos en la casilla, gana el último de la lista
 * (el que se dibuja encima), que es el que el usuario ve.
 * ------------------
*/
struct nodo *lista_buscar_en_casilla(struct nodo *head, int px, int py)
{
    struct nodo *encontrado = NULL;
    for (; head; head = head->link)
        if (Objetos_Ocupa(&head->dato, px, py))
            encontrado = head;
    return encontrado;
}

/* ------------------
 * Buscar el nodo cuya ancla (esquina inferior izquierda) es exactamente (px, py)
 * ------------------
*/
struct nodo *lista_buscar_anclado(struct nodo *head, int px, int py)
{
    for (; head; head = head->link)
        if (head->dato.px == px && head->dato.py == py)
            return head;
    return NULL;
}

/* ------------------
 * Buscar un nodo (distinto de "ignorar") que se encime con el objeto dado
 * ------------------
*/
struct nodo *lista_buscar_encimado(struct nodo *head, const ObjetoNivel *objeto, const struct nodo *ignorar)
{
    for (; head; head = head->link)
        if (head != ignorar && Objetos_SeEncima(&head->dato, objeto))
            return head;
    return NULL;
}

/* ------------------
 * Copiar la lista completa (nodos nuevos); lista vacía = copia NULL válida. false si falta memoria
 * ------------------
*/
bool lista_copiar(const struct nodo *origen, struct nodo **destino)
{
    struct nodo *copia = NULL;
    struct nodo **cola = &copia;   /* dónde va el siguiente nodo copiado */

    for (; origen; origen = origen->link)
    {
        *cola = lista_crear_nodo(origen->dato);
        if (*cola == NULL)
        {
            lista_liberar(&copia);
            *destino = NULL;
            return false;
        }
        cola = &(*cola)->link;
    }
    *destino = copia;
    return true;
}

/* ------------------
 * Imprimir lista
 * ------------------
*/
void lista_imprimir(const struct nodo *head)
{
    int i = 0;
    printf("Lista de objetos (%d):\n", lista_contar(head));
    for (; head; head = head->link, i++)
    {
        const DefObjeto *def = Objetos_ObtenerDef(head->dato.tipo);
        printf("  %3d  %-16s px=%-5d py=%-3d rot=%d\n", i, def ? def->nombre : "?",
               head->dato.px, head->dato.py, head->dato.rotacion);
    }
}
