#include "historial.h"
#include <string.h>

/* ------------------
 * Mete una copia en una pila. Si está llena, descarta la más antigua
 * (la del fondo, posición 0) y recorre las demás.
 * ------------------
*/
static void ApilarCopia(struct nodo **pila, int *cantidad, struct nodo *copia)
{
    if (*cantidad == HISTORIAL_MAX) {
        lista_liberar(&pila[0]);
        memmove(pila, pila + 1, sizeof(struct nodo *) * (HISTORIAL_MAX - 1));
        (*cantidad)--;
    }
    pila[(*cantidad)++] = copia;
}

/* ------------------
 * Libera todas las copias de una pila y la deja vacía
 * ------------------
*/
static void VaciarPila(struct nodo **pila, int *cantidad)
{
    for (int i = 0; i < *cantidad; i++) lista_liberar(&pila[i]);
    *cantidad = 0;
}

void Historial_Iniciar(Historial *historial)
{
    memset(historial, 0, sizeof *historial);
}

void Historial_Liberar(Historial *historial)
{
    VaciarPila(historial->deshacer, &historial->cantidadDeshacer);
    VaciarPila(historial->rehacer,  &historial->cantidadRehacer);
}

bool Historial_Registrar(Historial *historial, const struct nodo *lista)
{
    struct nodo *copia;
    if (!lista_copiar(lista, &copia)) return false;

    ApilarCopia(historial->deshacer, &historial->cantidadDeshacer, copia);
    VaciarPila(historial->rehacer, &historial->cantidadRehacer);   /* un cambio nuevo invalida el rehacer */
    return true;
}

bool Historial_Deshacer(Historial *historial, struct nodo **lista)
{
    if (historial->cantidadDeshacer == 0) return false;

    struct nodo *actual;
    if (!lista_copiar(*lista, &actual)) return false;

    struct nodo *anterior = historial->deshacer[--historial->cantidadDeshacer];
    lista_liberar(lista);
    *lista = anterior;                 /* la copia pasa a ser la lista viva */

    ApilarCopia(historial->rehacer, &historial->cantidadRehacer, actual);
    return true;
}

bool Historial_Rehacer(Historial *historial, struct nodo **lista)
{
    if (historial->cantidadRehacer == 0) return false;

    struct nodo *actual;
    if (!lista_copiar(*lista, &actual)) return false;

    struct nodo *siguiente = historial->rehacer[--historial->cantidadRehacer];
    lista_liberar(lista);
    *lista = siguiente;

    ApilarCopia(historial->deshacer, &historial->cantidadDeshacer, actual);
    return true;
}

bool Historial_PuedeDeshacer(const Historial *historial) { return historial->cantidadDeshacer > 0; }
bool Historial_PuedeRehacer(const Historial *historial)  { return historial->cantidadRehacer  > 0; }
