#ifndef INTERFAZ_H
#define INTERFAZ_H

#include "raylib.h"
#include <stdbool.h>

/* ------------------
 * INTERFAZ. Primitivas
 * ------------------
*/

typedef enum {
    ICONO_NINGUNO = 0,
    ICONO_DESHACER, ICONO_REHACER, ICONO_BASURA, ICONO_CUADRICULA, ICONO_GUARDAR,
    ICONO_JUGAR, ICONO_ACERCAR, ICONO_ALEJAR,
    ICONO_FLECHA_IZQ, ICONO_FLECHA_DER, ICONO_FLECHA_ARR, ICONO_FLECHA_ABA,
    ICONO_GIRAR_HORARIO, ICONO_GIRAR_ANTIHORARIO
} IconoInterfaz;

typedef enum {
    FORMA_REDONDO,      /* botón circular (barra superior / lateral)          */
    FORMA_RECTANGULO,   /* botón rectangular con texto (CONSTRUIR, EDITAR...) */
    FORMA_RANURA        /* casilla de la paleta de objetos                    */
} FormaBoton;

typedef struct {
    Rectangle area;
    FormaBoton forma;
    IconoInterfaz icono;
    const char *etiqueta;
    Color color;
    int accion;      /* identificador definido por la escena */
    bool habilitado;
    bool activo;      /* seleccionado / interruptor encendido */
} BotonInterfaz;

bool Interfaz_BotonContiene(const BotonInterfaz *boton, Vector2 punto);
void Interfaz_DibujarBoton(const BotonInterfaz *boton, bool sobreElBoton, bool presionado);
void Interfaz_DibujarIcono(IconoInterfaz icono, Vector2 centro, float tamanio, Color relleno, Color contorno);

int  Interfaz_AjustarTamanioTexto(const char *texto, float anchoMaximo, int tamanioMaximo, int tamanioMinimo);
void Interfaz_DibujarTextoContorno(const char *texto, float x, float y, int tamanio, Color color, Color contorno);
void Interfaz_DibujarTextoCentrado(const char *texto, Vector2 centro, int tamanio, Color color, Color contorno);

#endif /* INTERFAZ_H */
