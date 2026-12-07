#ifndef HISTORIAL_H
#define HISTORIAL_H

#include "config.h"
#include "lista.h"
#include <stdbool.h>

/* ------------------
 * DESHACER / REHACER con el patrón Memento sobre la lista simple:
 * antes de cada cambio se guarda una COPIA de la lista de objetos del
 * nivel.
 * ------------------
*/
typedef struct {
    struct nodo *deshacer[HISTORIAL_MAX];
    int cantidadDeshacer;
    struct nodo *rehacer[HISTORIAL_MAX];
    int cantidadRehacer;
} Historial;

void Historial_Iniciar(Historial *historial);
void Historial_Liberar(Historial *historial);   /* libera todas las copias y deja el historial vacío */

/* ------------------
 * Llamar ANTES de modificar la lista. Devuelve false si faltó memoria
 * ------------------
*/
bool Historial_Registrar(Historial *historial, const struct nodo *lista);

/* ------------------
 * Reemplazan *lista por la copia anterior / siguiente y guardan la lista
 * que había en la pila contraria.
 * ------------------
*/
bool Historial_Deshacer(Historial *historial, struct nodo **lista);
bool Historial_Rehacer(Historial *historial, struct nodo **lista);

bool Historial_PuedeDeshacer(const Historial *historial);
bool Historial_PuedeRehacer(const Historial *historial);

#endif /* HISTORIAL_H */
