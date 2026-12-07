#include "nivel.h"
#include "musica.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

/* ------------------
 * Firma del formato de la primera versión del editor (solo objetos).
 * ------------------
*/
#define NIVEL_FIRMA_V1  "GDLEVEL"

/* ------------------
 * CICLO DE VIDA
 * ------------------
*/
void Nivel_Iniciar(Nivel *nivel, int numero)
{
    nivel->numero  = numero;
    nivel->musica  = PISTA_NINGUNA;
    nivel->objetos = NULL;
}

void Nivel_Vaciar(Nivel *nivel)
{
    lista_liberar(&nivel->objetos);
}

void Nivel_Liberar(Nivel *nivel)
{
    lista_liberar(&nivel->objetos);
}

const char *Nivel_Ruta(int numero)
{
    return TextFormat(RUTA_NIVEL_FMT, numero);
}

/* ------------------
 * EDICIÓN
 * ------------------
*/
bool Nivel_PuedeColocar(const Nivel *nivel, const ObjetoNivel *objeto, const struct nodo *ignorar)
{
    if (!Objetos_Valido(objeto)) return false;
    return lista_buscar_encimado(nivel->objetos, objeto, ignorar) == NULL;
}

bool Nivel_Agregar(Nivel *nivel, ObjetoNivel objeto)
{
    const DefObjeto *def = Objetos_ObtenerDef(objeto.tipo);
    objeto.rotacion &= 3;
    if (def && !def->rotable) objeto.rotacion = 0;   /* los portales no giran */

    if (!Nivel_PuedeColocar(nivel, &objeto, NULL)) return false;
    if (Nivel_Cantidad(nivel) >= MAX_OBJETOS)      return false;

    return lista_agregar_final(&nivel->objetos, objeto);
}

bool Nivel_QuitarEn(Nivel *nivel, int px, int py)
{
    struct nodo *objetivo = lista_buscar_en_casilla(nivel->objetos, px, py);
    return objetivo && lista_eliminar_nodo(&nivel->objetos, objetivo);
}

struct nodo *Nivel_ObjetoEn(Nivel *nivel, int px, int py)
{
    return lista_buscar_en_casilla(nivel->objetos, px, py);
}

struct nodo *Nivel_BuscarAnclado(Nivel *nivel, int px, int py)
{
    return lista_buscar_anclado(nivel->objetos, px, py);
}

int Nivel_Cantidad(const Nivel *nivel)
{
    return lista_contar(nivel->objetos);
}

float Nivel_FinX(const Nivel *nivel)
{
    float fin = 0.0f;
    for (const struct nodo *aux = nivel->objetos; aux; aux = aux->link) {
        Rectangle r = Objetos_Rect(&aux->dato);
        fin = fmaxf(fin, r.x + r.width);
    }
    return fmaxf(fin + 10.0f * CASILLA, 24.0f * CASILLA);
}

/* ------------------
 * ARCHIVO
 * ------------------
*/
bool Nivel_Guardar(const Nivel *nivel)
{
    if (!DirectoryExists(RUTA_NIVELES)) MakeDirectory(RUTA_NIVELES);

    const char *ruta = Nivel_Ruta(nivel->numero);
    FILE *archivo = fopen(ruta, "w");
    if (!archivo) {
        TraceLog(LOG_WARNING, "NIVEL: no se pudo escribir '%s'", ruta);
        return false;
    }

    fprintf(archivo, "%s %d\n", NIVEL_FIRMA, NIVEL_VERSION);
    fprintf(archivo, "MUSICA %d\n", nivel->musica);
    fprintf(archivo, "OBJETOS %d\n", Nivel_Cantidad(nivel));

    /* Recorrido de la lista: una línea por nodo */
    bool correcto = true;
    for (const struct nodo *aux = nivel->objetos; aux && correcto; aux = aux->link)
        correcto = Objetos_Escribir(archivo, &aux->dato);

    if (ferror(archivo))      correcto = false;
    if (fclose(archivo) != 0) correcto = false;
    return correcto;
}

bool Nivel_Cargar(Nivel *nivel, int numero)
{
    FILE *archivo = fopen(Nivel_Ruta(numero), "r");
    if (!archivo) return false;

    char firma[16] = { 0 };
    int version = 0, musica = PISTA_NINGUNA, cantidad = 0;
    bool correcto = false;

    if (fscanf(archivo, "%15s %d", firma, &version) == 2) {
        if (strcmp(firma, NIVEL_FIRMA) == 0 && version == NIVEL_VERSION) {
            correcto = fscanf(archivo, " MUSICA %d", &musica) == 1 &&
                       fscanf(archivo, " OBJETOS %d", &cantidad) == 1;
        } else if (strcmp(firma, NIVEL_FIRMA_V1) == 0) {
            /* Formato viejo: "GDLEVEL 1 <n>" y los objetos, sin música */
            correcto = fscanf(archivo, "%d", &cantidad) == 1;
        }
    }

    if (!correcto || cantidad < 0 || cantidad > MAX_OBJETOS) {
        TraceLog(LOG_WARNING, "NIVEL: '%s' no tiene un formato valido", Nivel_Ruta(numero));
        fclose(archivo);
        return false;
    }

    /* Se arma una lista nueva y solo al final reemplaza a la actual */
    Nivel nuevo;
    Nivel_Iniciar(&nuevo, numero);
    nuevo.musica = Musica_PistaValida(musica) ? musica : PISTA_NINGUNA;

    ObjetoNivel objeto;
    for (int i = 0; i < cantidad && Objetos_Leer(archivo, &objeto); i++)
        Nivel_Agregar(&nuevo, objeto);   /* salta objetos inválidos o encimados */

    fclose(archivo);

    Nivel_Liberar(nivel);
    *nivel = nuevo;
    return true;
}
