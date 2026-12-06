#include "lista.h"
#include <stdio.h>
#include <stdlib.h>

//Crear un nuevo nodo
struct nodo *lista_crear_nodo(LevelObject dato)
{
    //Asignar memoria al nuevo nodo
    struct nodo *nuevo = (struct nodo *)malloc(sizeof(struct nodo));
    if (!nuevo)
        return NULL;

    nuevo->dato = dato;
    nuevo->link = NULL;
    return nuevo;
}

//Agregar al inicio de la lista
bool lista_agregar(struct nodo **head, LevelObject dato)
{
    struct nodo *nuevo = lista_crear_nodo(dato);
    if (!nuevo)
        return false;

    nuevo->link = *head; 
    *head = nuevo; 
    return true;
}

//Agregar al final de la lista
bool lista_agregar_final(struct nodo **head, LevelObject dato)
{
    struct nodo *nuevo = lista_crear_nodo(dato);
    if (!nuevo)
        return false;

    if (*head == NULL)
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

//Eliminar
bool lista_eliminar(struct nodo **head, int posicion)
{
    if (posicion < 0 || *head == NULL)
        return false;

    struct nodo **actual = head;
    for (int i = 0; i < posicion && *actual; i++)
        actual = &(*actual)->link;

    if (*actual == NULL)   //posición fuera de rango
        return false;

    struct nodo *eliminar = *actual;
    *actual = eliminar->link;
    free(eliminar);             
    return true;
}

//Eliminar un nodo conocido (el editor lo obtiene con lista_buscar_en_casilla)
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

//Liberar la memoria
void lista_liberar(struct nodo **head)
{
    struct nodo *actual = *head;
    while (actual)
    {
        struct nodo *siguiente = actual->link;  //guardar antes de liberar
        free(actual);
        actual = siguiente;
    }
    *head = NULL;
}

int lista_contar(const struct nodo *head)
{
    int cantidad = 0;
    for (; head; head = head->link)
        cantidad++;
    return cantidad;
}

bool lista_contiene(const struct nodo *head, const LevelObject *o)
{
    for (; head; head = head->link)
        if (Object_Iguales(&head->dato, o))
            return true;
    return false;
}

/* Si hay varios objetos en la casilla, gana el último de la lista
 * (el que se dibuja encima), que es el que el usuario ve. 
 */
struct nodo *lista_buscar_en_casilla(struct nodo *head, int px, int py)
{
    struct nodo *encontrado = NULL;
    for (; head; head = head->link)
        if (Object_Ocupa(&head->dato, px, py))
            encontrado = head;
    return encontrado;
}

struct nodo *lista_copiar(const struct nodo *head)
{
    struct nodo *copia = NULL;
    struct nodo **cola = &copia;   //dónde va el siguiente nodo copiado

    for (; head; head = head->link)
    {
        *cola = lista_crear_nodo(head->dato);
        if (*cola == NULL)
        {
            lista_liberar(&copia);
            return NULL;
        }
        cola = &(*cola)->link;
    }
    return copia;
}

//Imprimir lista
void lista_imprimir(const struct nodo *head)
{
    int i = 0;
    printf("Lista de objetos (%d):\n", lista_contar(head));
    for (; head; head = head->link, i++)
    {
        const ObjectDef *d = Object_GetDef(head->dato.tipo);
        printf("  %3d  %-16s px=%-5d py=%-3d rot=%d\n", i, d ? d->nombre : "?",
               head->dato.px, head->dato.py, head->dato.rotacion);
    }
}
