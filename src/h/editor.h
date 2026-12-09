#ifndef EDITOR_H
#define EDITOR_H

#include "raylib.h"
#include "desplegable.h"
#include "historial.h"
#include "interfaz.h"
#include "nivel.h"
#include "pasillo.h"
#include <stdbool.h>

typedef enum {
    MODO_CONSTRUIR = 0, 
    MODO_EDITAR,   
    MODO_BORRAR,
    MODO_VER,
    MODO_CANTIDAD
} ModoEditor;

#define EDITOR_MAX_BOTONES  64

/* ------------------
 * EDITOR DE NIVELES.
 * ------------------
*/
typedef struct {
    Nivel     *nivel;
    Historial  historial;
    Camera2D   camara;

    /* Herramienta */
    ModoEditor modo;
    int  pestana;       
    int  tipoPincel;       
    int  rotacionPincel;
    bool arrastrar; 
    bool mostrarCuadricula;
    bool mostrarPasillos; 

    bool haySeleccion;
    int  seleccionPx, seleccionPy;

    /* Trazo actual con el clic izquierdo */
    bool trazoActivo;
    bool trazoRegistrado;     
    bool trazoMoviendo;       
    int  ultimaCasillaX, ultimaCasillaY;
    int  agarreDx, agarreDy;   
    bool desplazando; 

    /* Casilla bajo el mouse y ancla donde caería el objeto del pincel */
    bool ratonEnMundo;
    bool casillaValida;
    int  casillaX, casillaY;
    int  anclaPincelX, anclaPincelY;

    /* Interfaz */
    BotonInterfaz botones[EDITOR_MAX_BOTONES];
    int cantidadBotones;
    int botonSobre;
    Rectangle vista, panel, areaCentral;
    Rectangle pestanas[4];       /* botones de pestaña (para alinear el texto de ayuda) */
    float bordeDerechoPestanas;

    Desplegable menuNivel;
    Desplegable menuMusica;
    bool menuUsaMouse;        /* un menú abierto o bajo el mouse: no tocar el mundo */

    char aviso[96];
    float tiempoAviso;

    /* Pasillos de nave/wave (se recalculan cuando cambia la lista) */
    PlanoPasillos plano;
    bool planoDesactualizado;

    bool sucio;                 /* hay cambios sin guardar       */
    bool jugarSolicitado;       /* la escena principal lo consume */
    bool salidaSolicitada;      /* ESC sin selección: volver al menú (lo consume main) */
} Editor;

/* ------------------
 * Editor_Iniciar acomoda la cámara y los menús al nivel recibido.
 * Editor_Liberar libera el historial (no toca el nivel).
 * Editor_Guardar escribe niveles/nivelN.txt; devuelve false si falló.
 * ------------------
*/
void Editor_Iniciar(Editor *editor, Nivel *nivel);
void Editor_Liberar(Editor *editor);
bool Editor_Guardar(Editor *editor);

void Editor_Actualizar(Editor *editor, float tiempoTranscurrido);
void Editor_Dibujar(const Editor *editor);

#endif /* EDITOR_H */
