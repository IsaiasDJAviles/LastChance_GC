#include "nivel.h"
#include "musica.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

/* Firma del formato de la primera versión del editor (solo objetos). */
#define NIVEL_FIRMA_V1  "GDLEVEL"

/* ---------------------------
 * CICLO DE VIDA
 * ---------------------------
 */
void Nivel_Iniciar(Nivel *n, int numero)
{
    n->numero  = numero;
    n->musica  = PISTA_NINGUNA;
    n->objetos = NULL;
}

void Nivel_Vaciar(Nivel *n)
{
    lista_liberar(&n->objetos);
}

void Nivel_Liberar(Nivel *n)
{
    lista_liberar(&n->objetos);
}

const char *Nivel_Ruta(int numero)
{
    return TextFormat(RUTA_NIVEL_FMT, numero);
}

/* ---------------------------
 * EDICIÓN
 * ---------------------------
 */
bool Nivel_Agregar(Nivel *n, LevelObject o)
{
    o.rotacion &= 3;
    if (!Object_Valido(&o))
        return false;
    if (lista_contiene(n->objetos, &o))        
        return false;
    if (Nivel_Cantidad(n) >= MAX_OBJETOS)      
        return false;

    return lista_agregar_final(&n->objetos, o);
}

bool Nivel_QuitarEn(Nivel *n, int px, int py)
{
    struct nodo *objetivo = lista_buscar_en_casilla(n->objetos, px, py);
    return objetivo && lista_eliminar_nodo(&n->objetos, objetivo);
}

struct nodo *Nivel_ObjetoEn(Nivel *n, int px, int py)
{
    return lista_buscar_en_casilla(n->objetos, px, py);
}

int Nivel_Cantidad(const Nivel *n)
{
    return lista_contar(n->objetos);
}

float Nivel_FinX(const Nivel *n)
{
    float fin = 0.0f;
    for (const struct nodo *aux = n->objetos; aux; aux = aux->link) {
        Rectangle r = Object_Rect(&aux->dato);
        fin = fmaxf(fin, r.x + r.width);
    }
    return fmaxf(fin + 10.0f * CASILLA, 24.0f * CASILLA);
}

/* ---------------------------
 * ARCHIVO
 * ---------------------------
 */
bool Nivel_Guardar(const Nivel *n)
{
    const char *ruta = Nivel_Ruta(n->numero);
    FILE *archivo = fopen(ruta, "w");
    if (!archivo) {
        TraceLog(LOG_WARNING, "NIVEL: no se pudo escribir '%s' (¿existe la carpeta %s?)", ruta, RUTA_NIVELES);
        return false;
    }

    fprintf(archivo, "%s %d\n", NIVEL_FIRMA, NIVEL_VERSION);
    fprintf(archivo, "MUSICA %d\n", n->musica);
    fprintf(archivo, "OBJETOS %d\n", Nivel_Cantidad(n));

    /* Recorrido de la lista: una línea por nodo */
    bool ok = true;
    for (const struct nodo *aux = n->objetos; aux && ok; aux = aux->link)
        ok = Object_Escribir(archivo, &aux->dato);

    if (ferror(archivo))     ok = false;
    if (fclose(archivo) != 0) ok = false;
    return ok;
}

bool Nivel_Cargar(Nivel *n, int numero)
{
    FILE *archivo = fopen(Nivel_Ruta(numero), "r");
    if (!archivo) return false;

    char firma[16] = { 0 };
    int version = 0, musica = PISTA_NINGUNA, cantidad = 0;
    bool ok = false;

    if (fscanf(archivo, "%15s %d", firma, &version) == 2) {
        if (strcmp(firma, NIVEL_FIRMA) == 0 && version == NIVEL_VERSION) {
            ok = fscanf(archivo, " MUSICA %d", &musica) == 1 &&
                 fscanf(archivo, " OBJETOS %d", &cantidad) == 1;
        } else if (strcmp(firma, NIVEL_FIRMA_V1) == 0) {
            /* Formato viejo: "GDLEVEL 1 <n>" y los objetos, sin música */
            ok = fscanf(archivo, "%d", &cantidad) == 1;
        }
    }

    if (!ok || cantidad < 0 || cantidad > MAX_OBJETOS) {
        TraceLog(LOG_WARNING, "NIVEL: '%s' no tiene un formato valido", Nivel_Ruta(numero));
        fclose(archivo);
        return false;
    }

    /* Se arma una lista nueva y solo al final reemplaza a la actual */
    Nivel nuevo;
    Nivel_Iniciar(&nuevo, numero);
    nuevo.musica = Musica_PistaValida(musica) ? musica : PISTA_NINGUNA;

    LevelObject o;
    for (int i = 0; i < cantidad && Object_Leer(archivo, &o); i++)
        Nivel_Agregar(&nuevo, o);   /* salta objetos inválidos o repetidos */

    fclose(archivo);

    Nivel_Liberar(n);
    *n = nuevo;
    return true;
}
