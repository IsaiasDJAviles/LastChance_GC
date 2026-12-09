#include "editor.h"
#include "config.h"
#include "escenario.h"
#include "musica.h"
#include "objetos.h"
#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

/* ------------------
 * Acciones que pueden disparar los botones y los atajos de teclado.
 * ACC_MODO_* deben quedar seguidas (en el orden de ModoEditor).
 * ------------------
*/
enum {
    ACC_NINGUNA = 0,
    ACC_DESHACER, ACC_REHACER, ACC_VACIAR, ACC_CUADRICULA, ACC_GUARDAR,
    ACC_JUGAR, ACC_ACERCAR, ACC_ALEJAR,
    ACC_MODO_CONSTRUIR, ACC_MODO_EDITAR, ACC_MODO_BORRAR, ACC_MODO_VER,
    ACC_ARRASTRAR, ACC_GIRAR_PINCEL,
    ACC_MOVER_IZQ, ACC_MOVER_DER, ACC_MOVER_ARR, ACC_MOVER_ABA,
    ACC_GIRAR_HORARIO, ACC_GIRAR_ANTIHORARIO, ACC_DUPLICAR, ACC_ELIMINAR_SELECCION, ACC_DESELECCIONAR,
    ACC_PASILLOS, ACC_VISTA_PREVIA_MUSICA, ACC_CAMBIAR_PESTANA,
    ACC_ELEGIR_BASE  = 100,   /* ACC_ELEGIR_BASE + tipo de objeto     */
    ACC_PESTANA_BASE = 200    /* ACC_PESTANA_BASE + índice de pestaña */
};

static const char *NOMBRES_MODO[MODO_CANTIDAD] = { "CONSTRUIR", "EDITAR", "BORRAR", "VER" };

/* ------------------
 * Pestañas de la paleta. Los portales van en su propia pestaña para que
 * quede claro que no son bloques: cambian de vehículo y mueven el pasillo.
 * ------------------
*/
typedef struct {
    const char *nombre;
    int         tipos[8];
    int         cantidad;
} PestanaPaleta;

#define NUM_PESTANAS 3

static const PestanaPaleta PESTANAS[NUM_PESTANAS] = {
    { "BLOQUES",  { OBJ_PINCHO, OBJ_SIERRA, OBJ_BLOQUE, OBJ_BLOQUE_DECORADO, OBJ_PLATAFORMA }, 5 },
    { "DECO",     { OBJ_ENGRANAJE, OBJ_ROCAS, OBJ_TECLADO },                                   3 },
    { "PORTALES", { OBJ_PORTAL_CUBO, OBJ_PORTAL_NAVE, OBJ_PORTAL_WAVE },                       3 },
};

/* ------------------
 * UTILIDADES
 * ------------------
*/
static float Acotar(float valor, float minimo, float maximo)
{
    return valor < minimo ? minimo : (valor > maximo ? maximo : valor);
}

/* ------------------
 * Limita un entero al rango [minimo, maximo]
 * ------------------
*/
static int AcotarEntero(int valor, int minimo, int maximo)
{
    return valor < minimo ? minimo : (valor > maximo ? maximo : valor);
}

/* ------------------
 * Ctrl (o Cmd en Mac) está presionado
 * ------------------
*/
static bool CtrlPresionado(void)
{
    return IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL) ||
           IsKeyDown(KEY_LEFT_SUPER)   || IsKeyDown(KEY_RIGHT_SUPER);
}

static bool ShiftPresionado(void) { return IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT); }

/* ------------------
 * Muestra un mensaje breve (toast) en la parte alta de la pantalla
 * ------------------
*/
static void Avisar(Editor *editor, const char *mensaje)
{
    snprintf(editor->aviso, sizeof editor->aviso, "%s", mensaje);
    editor->tiempoAviso = 2.2f;
}

/* ------------------
 * La casilla (cx, cy) está dentro del escenario permitido
 * ------------------
*/
static bool CasillaDentroDelEscenario(int cx, int cy)
{
    return cx >= 0 && cx < ANCHURA_MAXIMA && cy >= 0 && cy < ALTURA_MAXIMA;
}

/* ------------------
 * Todo cambio en la lista pasa por aquí: marca el nivel como modificado y
 * obliga a recalcular los pasillos.
 * ------------------
*/
static void MarcarCambio(Editor *editor)
{
    editor->sucio = true;
    editor->planoDesactualizado = true;
}

/* ------------------
 * Guarda el estado actual en el historial ANTES de un cambio puntual.
 * ------------------
*/
static void Registrar(Editor *editor)
{
    if (!Historial_Registrar(&editor->historial, editor->nivel->objetos))
        Avisar(editor, "Sin memoria: este cambio no se podra deshacer");
    MarcarCambio(editor);
}

/* ------------------
 * Igual, pero un trazo (arrastrar) entero cuenta como un solo paso.
 * ------------------
*/
static void RegistrarTrazo(Editor *editor)
{
    if (!editor->trazoRegistrado) {
        Registrar(editor);
        editor->trazoRegistrado = true;
    }
}

/* ------------------
 * SELECCIÓN
 * Se guarda el ancla (px, py) del objeto, no un puntero: así sobrevive a
 * deshacer/rehacer, que reemplazan todos los nodos por copias.
 * ------------------
*/
static struct nodo *NodoSeleccionado(const Editor *editor)
{
    return editor->haySeleccion ? Nivel_BuscarAnclado(editor->nivel, editor->seleccionPx, editor->seleccionPy) : NULL;
}

/* ------------------
 * Marca el objeto cuya ancla es (px, py) como seleccionado
 * ------------------
*/
static void Seleccionar(Editor *editor, int px, int py)
{
    editor->haySeleccion = true;
    editor->seleccionPx = px;
    editor->seleccionPy = py;
}

static void Deseleccionar(Editor *editor) { editor->haySeleccion = false; }

/* ------------------
 * Quita la selección si el objeto ya no existe (por ejemplo, tras deshacer)
 * ------------------
*/
static void ValidarSeleccion(Editor *editor)
{
    if (editor->haySeleccion && NodoSeleccionado(editor) == NULL) editor->haySeleccion = false;
}

/* ------------------
 * Mueve el objeto seleccionado dx, dy casillas si el nuevo lugar es válido
 * ------------------
*/
static void MoverSeleccion(Editor *editor, int dx, int dy)
{
    struct nodo *nodo = NodoSeleccionado(editor);
    if (!nodo) return;

    ObjetoNivel prueba = nodo->dato;
    prueba.px += dx;
    prueba.py += dy;
    if (!Nivel_PuedeColocar(editor->nivel, &prueba, nodo)) return;

    Registrar(editor);
    nodo->dato = prueba;
    Seleccionar(editor, prueba.px, prueba.py);
}

/* ------------------
 * Gira el objeto seleccionado 90° (sentido: +1 horario, -1 antihorario)
 * ------------------
*/
static void GirarSeleccion(Editor *editor, int sentido)
{
    struct nodo *nodo = NodoSeleccionado(editor);
    if (!nodo) return;

    const DefObjeto *def = Objetos_ObtenerDef(nodo->dato.tipo);
    if (!def || !def->rotable) {
        Avisar(editor, "Este objeto no se puede girar");
        return;
    }
    Registrar(editor);
    nodo->dato.rotacion = (nodo->dato.rotacion + sentido + 4) & 3;
}

/* ------------------
 * Copia el objeto seleccionado en el primer hueco libre a su derecha
 * ------------------
*/
static void DuplicarSeleccion(Editor *editor)
{
    struct nodo *nodo = NodoSeleccionado(editor);
    if (!nodo) return;

    ObjetoNivel copia = nodo->dato;
    int ancho, alto;
    Objetos_TamanioCasillas(copia.tipo, &ancho, &alto);

    /* Busca el primer hueco libre hacia la derecha */
    for (int x = nodo->dato.px + ancho; x < nodo->dato.px + ancho + 200; x++) {
        copia.px = x;
        if (!Nivel_PuedeColocar(editor->nivel, &copia, NULL)) continue;

        Registrar(editor);
        if (Nivel_Agregar(editor->nivel, copia)) {
            Seleccionar(editor, copia.px, copia.py);
            Avisar(editor, "Objeto duplicado");
        } else {
            Avisar(editor, "Limite de objetos alcanzado");
        }
        return;
    }
    Avisar(editor, "No hay espacio libre a la derecha");
}

/* ------------------
 * Quita de la lista el objeto seleccionado
 * ------------------
*/
static void EliminarSeleccion(Editor *editor)
{
    struct nodo *nodo = NodoSeleccionado(editor);
    if (!nodo) return;

    Registrar(editor);
    lista_eliminar_nodo(&editor->nivel->objetos, nodo);
    Deseleccionar(editor);
}

/* ------------------
 * CÁMARA DEL EDITOR
 * ------------------
*/
static void ActualizarOffsetCamara(Editor *editor)
{
    editor->camara.offset = (Vector2){ editor->vista.width * 0.5f, editor->vista.height * 0.5f };
}

/* ------------------
 * Mantiene la cámara dentro de los límites del escenario
 * ------------------
*/
static void AcotarCamara(Editor *editor)
{
    float mitadAncho = editor->vista.width  / (2.0f * editor->camara.zoom);
    float mitadAlto  = editor->vista.height / (2.0f * editor->camara.zoom);

    float minX = -4.0f * CASILLA + mitadAncho;
    float maxX = ANCHURA_MAXIMA * CASILLA;
    editor->camara.target.x = Acotar(editor->camara.target.x, minX, maxX);

    float minY = -(ALTURA_MAXIMA + 2) * CASILLA + mitadAlto;
    float maxY = 3.0f * CASILLA - mitadAlto;   /* no bajar más de 3 casillas bajo el suelo */
    if (maxY < minY) maxY = minY;
    editor->camara.target.y = Acotar(editor->camara.target.y, minY, maxY);
}

/* ------------------
 * Cambia el zoom multiplicándolo por "factor" sin mover el punto de pantalla indicado
 * ------------------
*/
static void AcercarEnPunto(Editor *editor, Vector2 puntoPantalla, float factor)
{
    Vector2 antes = GetScreenToWorld2D(puntoPantalla, editor->camara);
    editor->camara.zoom = Acotar(editor->camara.zoom * factor, EDITOR_ZOOM_MIN, EDITOR_ZOOM_MAX);
    Vector2 despues = GetScreenToWorld2D(puntoPantalla, editor->camara);
    editor->camara.target.x += antes.x - despues.x;
    editor->camara.target.y += antes.y - despues.y;
    AcotarCamara(editor);
}

/* ------------------
 * Vuelve a mostrar el inicio del nivel: zoom 100% y el suelo al 80% de la vista
 * ------------------
*/
static void ReiniciarCamara(Editor *editor)
{
    editor->camara.zoom = 1.0f;
    editor->camara.rotation = 0.0f;
    ActualizarOffsetCamara(editor);
    editor->camara.target.x = editor->camara.offset.x - 2.0f * CASILLA;   /* borde izq. en x = -2 casillas */
    editor->camara.target.y = -editor->vista.height * 0.30f;              /* suelo al 80% de la vista      */
    AcotarCamara(editor);
}

/* ------------------
 * Centro del área donde se dibuja el mundo (en pantalla)
 * ------------------
*/
static Vector2 CentroDeLaVista(const Editor *editor)
{
    return (Vector2){ editor->vista.x + editor->vista.width * 0.5f, editor->vista.y + editor->vista.height * 0.5f };
}

/* ------------------
 * LAYOUT DE LA INTERFAZ
 * Se reconstruye cada frame: el tamaño de la ventana, el modo y los
 * botones habilitados siempre están al día.
 * ------------------
*/
static void AgregarBoton(Editor *editor, BotonInterfaz boton)
{
    if (editor->cantidadBotones < EDITOR_MAX_BOTONES) editor->botones[editor->cantidadBotones++] = boton;
}

/* ------------------
 * Crea un botón circular centrado en (cx, cy)
 * ------------------
*/
static BotonInterfaz CrearBotonRedondo(float cx, float cy, float radio, IconoInterfaz icono, int accion, Color color, bool habilitado)
{
    BotonInterfaz boton = { 0 };
    boton.area = (Rectangle){ cx - radio, cy - radio, 2 * radio, 2 * radio };
    boton.forma = FORMA_REDONDO;
    boton.icono = icono;
    boton.accion = accion;
    boton.color = color;
    boton.habilitado = habilitado;
    return boton;
}

static BotonInterfaz CrearBotonRect(Rectangle area, FormaBoton forma, const char *etiqueta, IconoInterfaz icono,
                                    int accion, Color color, bool habilitado, bool activo)
{
    BotonInterfaz boton = { 0 };
    boton.area = area;
    boton.forma = forma;
    boton.etiqueta = etiqueta;
    boton.icono = icono;
    boton.accion = accion;
    boton.color = color;
    boton.habilitado = habilitado;
    boton.activo = activo;
    return boton;
}

/* ------------------
 * Reconstruye la lista de botones y las áreas de la pantalla según el tamaño de la ventana y el modo
 * ------------------
*/
static void ConstruirLayout(Editor *editor)
{
    const float ancho = (float)GetScreenWidth(), alto = (float)GetScreenHeight();
    const float altoPanel = EDITOR_ALTO_PANEL;
    const bool haySeleccion = NodoSeleccionado(editor) != NULL;

    editor->cantidadBotones = 0;
    editor->panel = (Rectangle){ 0, alto - altoPanel, ancho, altoPanel };
    editor->vista = (Rectangle){ 0, 0, ancho, alto - altoPanel };

    /* --- Menús de la barra superior ------------------------------------ */
    editor->menuNivel.caja  = (Rectangle){ 290.0f, 30.0f, 150.0f, DESPLEGABLE_ALTO };
    editor->menuMusica.caja = (Rectangle){ ancho - 442.0f, 30.0f, DESPLEGABLE_ANCHO, DESPLEGABLE_ALTO };

    /* --- Barra superior ------------------------------------------------- */
    AgregarBoton(editor, CrearBotonRedondo(52,  50, 34, ICONO_DESHACER, ACC_DESHACER, COL_BOTON_VERDE, Historial_PuedeDeshacer(&editor->historial)));
    AgregarBoton(editor, CrearBotonRedondo(132, 50, 34, ICONO_REHACER,  ACC_REHACER,  COL_BOTON_VERDE, Historial_PuedeRehacer(&editor->historial)));
    AgregarBoton(editor, CrearBotonRedondo(226, 50, 34, ICONO_BASURA,   ACC_VACIAR,   COL_BOTON_PIZARRA, editor->nivel->objetos != NULL));
    AgregarBoton(editor, CrearBotonRedondo(ancho - 132, 50, 34, ICONO_CUADRICULA, ACC_CUADRICULA, editor->mostrarCuadricula ? COL_BOTON_VERDE : COL_BOTON_GRIS, true));
    AgregarBoton(editor, CrearBotonRedondo(ancho - 52,  50, 34, ICONO_GUARDAR,    ACC_GUARDAR,    COL_BOTON_VERDE, true));

    /* --- Columna izquierda: jugar y zoom -------------------------------- */
    AgregarBoton(editor, CrearBotonRedondo(62, 178, 48, ICONO_JUGAR,   ACC_JUGAR,   COL_BOTON_VERDE, true));
    AgregarBoton(editor, CrearBotonRedondo(62, 282, 32, ICONO_ACERCAR, ACC_ACERCAR, COL_BOTON_VERDE, editor->camara.zoom < EDITOR_ZOOM_MAX - 0.001f));
    AgregarBoton(editor, CrearBotonRedondo(62, 354, 32, ICONO_ALEJAR,  ACC_ALEJAR,  COL_BOTON_VERDE, editor->camara.zoom > EDITOR_ZOOM_MIN + 0.001f));

    /* --- Panel inferior: modos (izquierda) ------------------------------ */
    const float bw = 128, bh = 74, hueco = 10, margen = 14, ranura = 74;
    const float py = editor->panel.y + (altoPanel - (2 * bh + hueco)) * 0.5f;

    for (int i = 0; i < MODO_CANTIDAD; i++) {
        Rectangle r = { margen + (i % 2) * (bw + hueco), py + (i / 2) * (bh + hueco), bw, bh };
        bool encendido = (int)editor->modo == i;
        AgregarBoton(editor, CrearBotonRect(r, FORMA_RECTANGULO, NOMBRES_MODO[i], ICONO_NINGUNO, ACC_MODO_CONSTRUIR + i,
                                            encendido ? COL_BOTON_CIAN : COL_BOTON_GRIS, true, encendido));
    }

    /* --- Panel inferior: opciones (derecha) ----------------------------- */
    const float rx = ancho - margen - (2 * bw + hueco);
    Rectangle R[4];
    for (int i = 0; i < 4; i++) {
        R[i] = (Rectangle){ rx + (i % 2) * (bw + hueco), py + (i / 2) * (bh + hueco), bw, bh };
    }
    if (editor->modo == MODO_CONSTRUIR) {
        AgregarBoton(editor, CrearBotonRect(R[0], FORMA_RECTANGULO, "ARRASTRAR", ICONO_NINGUNO, ACC_ARRASTRAR,
                                            editor->arrastrar ? COL_BOTON_VERDE : COL_BOTON_GRIS, true, editor->arrastrar));
        AgregarBoton(editor, CrearBotonRect(R[1], FORMA_RECTANGULO, "ROTAR", ICONO_GIRAR_HORARIO, ACC_GIRAR_PINCEL,
                                            COL_BOTON_VERDE, true, false));
    } else if (editor->modo == MODO_EDITAR) {
        AgregarBoton(editor, CrearBotonRect(R[0], FORMA_RECTANGULO, "GIRAR IZQ", ICONO_GIRAR_ANTIHORARIO, ACC_GIRAR_ANTIHORARIO, COL_BOTON_VERDE,  haySeleccion, false));
        AgregarBoton(editor, CrearBotonRect(R[1], FORMA_RECTANGULO, "GIRAR DER", ICONO_GIRAR_HORARIO,     ACC_GIRAR_HORARIO,     COL_BOTON_VERDE,  haySeleccion, false));
        AgregarBoton(editor, CrearBotonRect(R[2], FORMA_RECTANGULO, "DUPLICAR",  ICONO_NINGUNO,           ACC_DUPLICAR,          COL_BOTON_MORADO, haySeleccion, false));
        AgregarBoton(editor, CrearBotonRect(R[3], FORMA_RECTANGULO, "ELIMINAR",  ICONO_BASURA,            ACC_ELIMINAR_SELECCION, COL_BOTON_ROJO,  haySeleccion, false));
    }

    /* --- Panel inferior: zona central ----------------------------------- */
    const float cx0 = margen + 2 * bw + hueco + 30;
    const float cx1 = rx - 30;
    const float cw = cx1 - cx0;
    editor->areaCentral = (Rectangle){ cx0, py, cw, 2 * bh + hueco };
    editor->bordeDerechoPestanas = 0.0f;

    if (editor->modo == MODO_CONSTRUIR) {
        /* Paleta de la pestaña activa; las casillas vacías muestran dónde
         * irán los siguientes objetos. */
        int columnas = (int)((cw + hueco) / (ranura + hueco));
        if (columnas > 6) columnas = 6;
        if (columnas < 1) columnas = 1;
        float total = columnas * ranura + (columnas - 1) * hueco;
        float sx = cx0 + (cw - total) * 0.5f;
        const PestanaPaleta *pestana = &PESTANAS[editor->pestana];

        for (int fila = 0; fila < 2; fila++) {
            for (int col = 0; col < columnas; col++) {
                int indice = fila * columnas + col;
                bool valida = indice < pestana->cantidad;
                int tipo = valida ? pestana->tipos[indice] : -1;
                Rectangle r = { sx + col * (ranura + hueco), py + fila * (ranura + hueco), ranura, ranura };
                AgregarBoton(editor, CrearBotonRect(r, FORMA_RANURA, NULL, ICONO_NINGUNO,
                                                    valida ? ACC_ELEGIR_BASE + tipo : ACC_NINGUNA,
                                                    valida ? COL_RANURA : COL_RANURA_VACIA,
                                                    valida, valida && editor->tipoPincel == tipo));
            }
        }

        /* Pestañas de categoría (como las de GD), justo encima del panel */
        const float anchoPestana = 112.0f;
        for (int i = 0; i < NUM_PESTANAS; i++) {
            Rectangle r = { sx + i * (anchoPestana + 6.0f), editor->panel.y - 46, anchoPestana, 50 };
            editor->pestanas[i] = r;
            bool activa = editor->pestana == i;
            AgregarBoton(editor, CrearBotonRect(r, FORMA_RANURA, PESTANAS[i].nombre, ICONO_NINGUNO, ACC_PESTANA_BASE + i,
                                                activa ? COL_BOTON_PIZARRA : (Color){ 44, 50, 70, 255 }, true, activa));
            editor->bordeDerechoPestanas = r.x + r.width;
        }
    } else if (editor->modo == MODO_EDITAR) {
        const IconoInterfaz iconos[4] = { ICONO_FLECHA_IZQ, ICONO_FLECHA_ARR, ICONO_FLECHA_ABA, ICONO_FLECHA_DER };
        const int acciones[4] = { ACC_MOVER_IZQ, ACC_MOVER_ARR, ACC_MOVER_ABA, ACC_MOVER_DER };
        float total = 4 * ranura + 3 * hueco;
        float sx = cx0 + (cw - total) * 0.5f;
        for (int i = 0; i < 4; i++) {
            Rectangle r = { sx + i * (ranura + hueco), py, ranura, ranura };
            AgregarBoton(editor, CrearBotonRect(r, FORMA_RANURA, NULL, iconos[i], acciones[i], COL_RANURA, haySeleccion, false));
        }
        Rectangle r2 = { sx, py + ranura + hueco, total, ranura };
        AgregarBoton(editor, CrearBotonRect(r2, FORMA_RECTANGULO, "DESELECCIONAR", ICONO_NINGUNO, ACC_DESELECCIONAR, COL_BOTON_TURQUESA, haySeleccion, false));
    }
}

/* ------------------
 * Índice del último botón bajo el mouse, o -1 si no hay ninguno
 * ------------------
*/
static int BuscarBotonBajoMouse(const Editor *editor, Vector2 mouse)
{
    for (int i = editor->cantidadBotones - 1; i >= 0; i--) {
        if (Interfaz_BotonContiene(&editor->botones[i], mouse)) return i;
    }
    return -1;
}

/* ------------------
 * Recalcula el layout y el botón bajo el mouse
 * ------------------
*/
static void RefrescarInterfaz(Editor *editor)
{
    ConstruirLayout(editor);
    ActualizarOffsetCamara(editor);
    editor->botonSobre = editor->menuUsaMouse ? -1 : BuscarBotonBajoMouse(editor, GetMousePosition());
}

/* ------------------
 * MENÚS: nivel y música
 * ------------------
*/

/* ------------------
 * Textos del menú de nivel: "Nivel 1", "Nivel 2"... (buffers propios, TextFormat los reciclaría)
 * ------------------
*/
static void TextosMenuNivel(char textos[NUM_NIVELES][16], const char *opciones[NUM_NIVELES])
{
    for (int i = 0; i < NUM_NIVELES; i++) {
        snprintf(textos[i], 16, "Nivel %d", i + 1);
        opciones[i] = textos[i];
    }
}

/* ------------------
 * Textos del menú de música: "Sin musica" y luego cada pista
 * ------------------
*/
static void TextosMenuMusica(const char *opciones[PISTA_CANTIDAD + 1])
{
    for (int pista = PISTA_NINGUNA; pista < PISTA_CANTIDAD; pista++)
        opciones[pista + 1] = Musica_Nombre(pista);
}

/* ------------------
 * Elige la pista del nivel actual en el reproductor (sin sonar) y sincroniza el menú
 * ------------------
*/
static void SincronizarMusica(Editor *editor)
{
    Musica_Detener();
    if (!Musica_Seleccionar(editor->nivel->musica)) {
        Avisar(editor, "No se pudo cargar esa pista (revisa la carpeta music/)");
        editor->nivel->musica = PISTA_NINGUNA;
    }
    editor->menuMusica.seleccion = editor->nivel->musica + 1;
}

/* ------------------
 * Cambia de nivel guardando antes el actual si tiene cambios
 * ------------------
*/
static void CambiarNivel(Editor *editor, int numero)
{
    if (numero == editor->nivel->numero) return;

    if (editor->sucio && !Editor_Guardar(editor)) {
        editor->menuNivel.seleccion = editor->nivel->numero - 1;   /* no se pudo guardar: se queda aquí */
        return;
    }

    Historial_Liberar(&editor->historial);
    Historial_Iniciar(&editor->historial);

    if (!Nivel_Cargar(editor->nivel, numero)) {
        Nivel_Vaciar(editor->nivel);                 /* nivel nuevo, todavía sin archivo */
        editor->nivel->numero = numero;
        editor->nivel->musica = PISTA_NINGUNA;
    }
    Deseleccionar(editor);
    editor->sucio = false;
    editor->planoDesactualizado = true;
    editor->menuNivel.seleccion = numero - 1;
    SincronizarMusica(editor);
    ReiniciarCamara(editor);
    Avisar(editor, TextFormat("Nivel %d", numero));
}

/* ------------------
 * Atiende los dos menús desplegables y aplica los cambios de nivel o de música
 * ------------------
*/
static void ActualizarMenus(Editor *editor)
{
    char textos[NUM_NIVELES][16];
    const char *opcionesNivel[NUM_NIVELES];
    TextosMenuNivel(textos, opcionesNivel);

    /* Si uno está abierto el otro se cierra: solo hay una lista a la vez */
    if (editor->menuNivel.abierto)  editor->menuMusica.abierto = false;

    bool cambioNivel  = Desplegable_Actualizar(&editor->menuNivel, NUM_NIVELES);
    bool cambioMusica = Desplegable_Actualizar(&editor->menuMusica, PISTA_CANTIDAD + 1);
    editor->menuUsaMouse = editor->menuNivel.usoMouse || editor->menuMusica.usoMouse;

    if (cambioNivel) CambiarNivel(editor, editor->menuNivel.seleccion + 1);

    if (cambioMusica) {
        editor->nivel->musica = editor->menuMusica.seleccion - 1;
        editor->sucio = true;
        if (Musica_Seleccionar(editor->nivel->musica)) {
            Musica_Reproducir();   /* vista previa al elegir */
        } else {
            Avisar(editor, "No se pudo cargar esa pista (revisa la carpeta music/)");
            editor->nivel->musica = PISTA_NINGUNA;
            editor->menuMusica.seleccion = 0;
        }
    }
}

/* ------------------
 * ACCIONES
 * ------------------
*/
static void CambiarModo(Editor *editor, ModoEditor modo)
{
    if (modo != MODO_EDITAR) Deseleccionar(editor);
    editor->modo = modo;
    editor->trazoActivo = false;
}

/* ------------------
 * Pestaña de la paleta donde está el tipo de objeto
 * ------------------
*/
static int PestanaDelTipo(int tipo)
{
    for (int p = 0; p < NUM_PESTANAS; p++)
        for (int i = 0; i < PESTANAS[p].cantidad; i++)
            if (PESTANAS[p].tipos[i] == tipo) return p;
    return 0;
}

/* ------------------
 * Cambia de pestaña y deja como pincel el primer objeto de esa pestaña
 * ------------------
*/
static void CambiarPestana(Editor *editor, int pestana)
{
    editor->pestana = (pestana % NUM_PESTANAS + NUM_PESTANAS) % NUM_PESTANAS;
    if (PestanaDelTipo(editor->tipoPincel) != editor->pestana)
        editor->tipoPincel = PESTANAS[editor->pestana].tipos[0];
    editor->rotacionPincel = 0;
}

bool Editor_Guardar(Editor *editor)
{
    if (Nivel_Guardar(editor->nivel)) {
        editor->sucio = false;
        Avisar(editor, TextFormat("Nivel %d guardado", editor->nivel->numero));
        return true;
    }
    Avisar(editor, "Error: no se pudo guardar el nivel");
    return false;
}

/* ------------------
 * Ejecuta una acción (de un botón o de un atajo de teclado)
 * ------------------
*/
static void HacerAccion(Editor *editor, int accion)
{
    switch (accion) {
    case ACC_DESHACER:
        if (Historial_Deshacer(&editor->historial, &editor->nivel->objetos)) { MarcarCambio(editor); ValidarSeleccion(editor); }
        break;
    case ACC_REHACER:
        if (Historial_Rehacer(&editor->historial, &editor->nivel->objetos)) { MarcarCambio(editor); ValidarSeleccion(editor); }
        break;
    case ACC_VACIAR:
        if (editor->nivel->objetos != NULL) {
            Registrar(editor);
            Nivel_Vaciar(editor->nivel);
            Deseleccionar(editor);
            Avisar(editor, "Nivel vaciado (Ctrl+Z para deshacer)");
        }
        break;
    case ACC_CUADRICULA:   editor->mostrarCuadricula = !editor->mostrarCuadricula; break;
    case ACC_PASILLOS:
        editor->mostrarPasillos = !editor->mostrarPasillos;
        Avisar(editor, editor->mostrarPasillos ? "Pasillos de nave/wave: visibles" : "Pasillos de nave/wave: ocultos");
        break;
    case ACC_GUARDAR:      Editor_Guardar(editor); break;
    case ACC_JUGAR:        editor->jugarSolicitado = true; editor->trazoActivo = false; break;
    case ACC_ACERCAR:      AcercarEnPunto(editor, CentroDeLaVista(editor), 1.25f); break;
    case ACC_ALEJAR:       AcercarEnPunto(editor, CentroDeLaVista(editor), 1.0f / 1.25f); break;
    case ACC_MODO_CONSTRUIR: CambiarModo(editor, MODO_CONSTRUIR); break;
    case ACC_MODO_EDITAR:    CambiarModo(editor, MODO_EDITAR); break;
    case ACC_MODO_BORRAR:    CambiarModo(editor, MODO_BORRAR); break;
    case ACC_MODO_VER:       CambiarModo(editor, MODO_VER); break;
    case ACC_ARRASTRAR:    editor->arrastrar = !editor->arrastrar; break;
    case ACC_GIRAR_PINCEL: {
        const DefObjeto *def = Objetos_ObtenerDef(editor->tipoPincel);
        if (def && def->rotable) editor->rotacionPincel = (editor->rotacionPincel + 1) & 3;
    } break;
    case ACC_MOVER_IZQ:    MoverSeleccion(editor, -1, 0); break;
    case ACC_MOVER_DER:    MoverSeleccion(editor,  1, 0); break;
    case ACC_MOVER_ARR:    MoverSeleccion(editor,  0, 1); break;
    case ACC_MOVER_ABA:    MoverSeleccion(editor,  0, -1); break;
    case ACC_GIRAR_HORARIO:     GirarSeleccion(editor,  1); break;
    case ACC_GIRAR_ANTIHORARIO: GirarSeleccion(editor, -1); break;
    case ACC_DUPLICAR:          DuplicarSeleccion(editor); break;
    case ACC_ELIMINAR_SELECCION: EliminarSeleccion(editor); break;
    case ACC_DESELECCIONAR:     Deseleccionar(editor); break;
    case ACC_CAMBIAR_PESTANA:   CambiarPestana(editor, editor->pestana + 1); break;
    case ACC_VISTA_PREVIA_MUSICA:
        if (editor->nivel->musica == PISTA_NINGUNA)  Avisar(editor, "El nivel no tiene musica: elige una en el menu");
        else if (Musica_Sonando())                   Musica_Detener();
        else                                         Musica_Reproducir();
        break;
    default:
        if (accion >= ACC_PESTANA_BASE && accion < ACC_PESTANA_BASE + NUM_PESTANAS) {
            CambiarPestana(editor, accion - ACC_PESTANA_BASE);
        } else if (accion >= ACC_ELEGIR_BASE && accion < ACC_PESTANA_BASE && Objetos_TipoValido(accion - ACC_ELEGIR_BASE)) {
            editor->tipoPincel = accion - ACC_ELEGIR_BASE;
            editor->rotacionPincel = 0;
            editor->pestana = PestanaDelTipo(editor->tipoPincel);
            CambiarModo(editor, MODO_CONSTRUIR);
        }
        break;
    }
}

/* ------------------
 * ENTRADA
 * ------------------
*/
static void ManejarAtajos(Editor *editor)
{
    const bool ctrl = CtrlPresionado(), shift = ShiftPresionado();
    const bool editandoSeleccion = editor->modo == MODO_EDITAR && NodoSeleccionado(editor) != NULL;

    if (ctrl) {
        if (IsKeyPressed(KEY_Z)) HacerAccion(editor, shift ? ACC_REHACER : ACC_DESHACER);
        if (IsKeyPressed(KEY_Y)) HacerAccion(editor, ACC_REHACER);
        if (IsKeyPressed(KEY_S)) HacerAccion(editor, ACC_GUARDAR);
        if (IsKeyPressed(KEY_D)) HacerAccion(editor, ACC_DUPLICAR);
        return;
    }

    if (IsKeyPressed(KEY_ONE))   HacerAccion(editor, ACC_MODO_CONSTRUIR);
    if (IsKeyPressed(KEY_TWO))   HacerAccion(editor, ACC_MODO_EDITAR);
    if (IsKeyPressed(KEY_THREE)) HacerAccion(editor, ACC_MODO_BORRAR);
    if (IsKeyPressed(KEY_FOUR))  HacerAccion(editor, ACC_MODO_VER);
    if (IsKeyPressed(KEY_G))     HacerAccion(editor, ACC_CUADRICULA);
    if (IsKeyPressed(KEY_C))     HacerAccion(editor, ACC_PASILLOS);
    if (IsKeyPressed(KEY_M))     HacerAccion(editor, ACC_VISTA_PREVIA_MUSICA);
    if (IsKeyPressed(KEY_TAB) && editor->modo == MODO_CONSTRUIR) HacerAccion(editor, ACC_CAMBIAR_PESTANA);
    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER) || IsKeyPressed(KEY_F5)) HacerAccion(editor, ACC_JUGAR);

    if (IsKeyPressed(KEY_R)) {
        if (editandoSeleccion)                    HacerAccion(editor, shift ? ACC_GIRAR_ANTIHORARIO : ACC_GIRAR_HORARIO);
        else if (editor->modo == MODO_CONSTRUIR) {
            const DefObjeto *def = Objetos_ObtenerDef(editor->tipoPincel);
            if (def && def->rotable) editor->rotacionPincel = (editor->rotacionPincel + (shift ? 3 : 1)) & 3;
        }
    }
    if (editandoSeleccion) {
        if (IsKeyPressed(KEY_LEFT))  HacerAccion(editor, ACC_MOVER_IZQ);
        if (IsKeyPressed(KEY_RIGHT)) HacerAccion(editor, ACC_MOVER_DER);
        if (IsKeyPressed(KEY_UP))    HacerAccion(editor, ACC_MOVER_ARR);
        if (IsKeyPressed(KEY_DOWN))  HacerAccion(editor, ACC_MOVER_ABA);
        if (IsKeyPressed(KEY_DELETE) || IsKeyPressed(KEY_BACKSPACE)) HacerAccion(editor, ACC_ELIMINAR_SELECCION);
    }
    /* ESC: primero cierra un menú abierto, luego quita la selección y, si no
     * había nada que cancelar, pide volver al menú principal */
    if (IsKeyPressed(KEY_ESCAPE)) {
        if (editor->menuNivel.abierto || editor->menuMusica.abierto) {
            editor->menuNivel.abierto = false;
            editor->menuMusica.abierto = false;
        } else if (editor->haySeleccion) {
            Deseleccionar(editor);
        } else {
            editor->trazoActivo = false;
            editor->salidaSolicitada = true;
        }
    }
}

/* ------------------
 * Mueve la cámara con el mouse (arrastre y rueda) y el teclado (WASD y flechas)
 * ------------------
*/
static void ActualizarCamaraEditor(Editor *editor, float tiempoTranscurrido, Vector2 mouse)
{
    const bool enVista = CheckCollisionPointRec(mouse, editor->vista) && editor->botonSobre < 0 && !editor->menuUsaMouse;
    const bool ctrl = CtrlPresionado(), shift = ShiftPresionado();

    /* Arrastre con clic derecho/medio (o izquierdo en modo VER) */
    if ((IsMouseButtonPressed(MOUSE_BUTTON_RIGHT) || IsMouseButtonPressed(MOUSE_BUTTON_MIDDLE)) && enVista) {
        editor->desplazando = true;
    }
    if (!IsMouseButtonDown(MOUSE_BUTTON_RIGHT) && !IsMouseButtonDown(MOUSE_BUTTON_MIDDLE)) editor->desplazando = false;

    if (editor->desplazando || (editor->modo == MODO_VER && editor->trazoActivo)) {
        Vector2 delta = GetMouseDelta();
        editor->camara.target.x -= delta.x / editor->camara.zoom;
        editor->camara.target.y -= delta.y / editor->camara.zoom;
    }

    /* Rueda: desplazar horizontal; Shift = vertical; Ctrl = zoom al cursor */
    float rueda = GetMouseWheelMove();
    if (rueda != 0.0f && CheckCollisionPointRec(mouse, editor->vista) && !editor->menuUsaMouse) {
        if (ctrl)       AcercarEnPunto(editor, mouse, rueda > 0 ? 1.1f : 1.0f / 1.1f);
        else if (shift) editor->camara.target.y -= rueda * 2.0f * CASILLA / editor->camara.zoom;
        else            editor->camara.target.x -= rueda * 3.0f * CASILLA / editor->camara.zoom;
    }

    /* Teclado: WASD siempre; flechas solo si no se está moviendo una selección */
    if (!ctrl) {
        const bool flechas = !(editor->modo == MODO_EDITAR && NodoSeleccionado(editor) != NULL);
        float dx = 0, dy = 0;
        if (IsKeyDown(KEY_D) || (flechas && IsKeyDown(KEY_RIGHT))) dx += 1;
        if (IsKeyDown(KEY_A) || (flechas && IsKeyDown(KEY_LEFT)))  dx -= 1;
        if (IsKeyDown(KEY_S) || (flechas && IsKeyDown(KEY_DOWN)))  dy += 1;
        if (IsKeyDown(KEY_W) || (flechas && IsKeyDown(KEY_UP)))    dy -= 1;
        float rapidez = 900.0f / editor->camara.zoom * (shift ? 2.2f : 1.0f);
        editor->camara.target.x += dx * rapidez * tiempoTranscurrido;
        editor->camara.target.y += dy * rapidez * tiempoTranscurrido;
    }

    AcotarCamara(editor);
}

/* ------------------
 * Ancla (esquina inferior izquierda) donde caería el objeto del pincel con
 * el cursor en (cx, cy), ajustada para que el objeto no se salga del escenario.
 * ------------------
*/
static void CalcularAnclaPincel(Editor *editor)
{
    int px, py, ancho, alto;
    Objetos_AnclarEnCursor(editor->tipoPincel, editor->casillaX, editor->casillaY, &px, &py);
    Objetos_TamanioCasillas(editor->tipoPincel, &ancho, &alto);
    editor->anclaPincelX = AcotarEntero(px, 0, ANCHURA_MAXIMA - ancho);
    editor->anclaPincelY = AcotarEntero(py, 0, ALTURA_MAXIMA - alto);
}

/* ------------------
 * Calcula la casilla bajo el cursor y dónde se anclaría el objeto del pincel
 * ------------------
*/
static void ActualizarCasillaBajoCursor(Editor *editor, Vector2 mouse)
{
    editor->ratonEnMundo = editor->botonSobre < 0 && !editor->menuUsaMouse && CheckCollisionPointRec(mouse, editor->vista);
    Vector2 mundo = GetScreenToWorld2D(mouse, editor->camara);
    editor->casillaX = (int)floorf(mundo.x / CASILLA);
    editor->casillaY = (int)floorf(-mundo.y / CASILLA);
    editor->casillaValida = editor->ratonEnMundo && CasillaDentroDelEscenario(editor->casillaX, editor->casillaY);
    CalcularAnclaPincel(editor);
}

/* ------------------
 * Clics y arrastres sobre el mundo: colocar, borrar, seleccionar y mover objetos
 * ------------------
*/
static void ActualizarEntradaMundo(Editor *editor)
{
    /* Inicio del trazo */
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && editor->ratonEnMundo) {
        editor->trazoActivo = true;
        editor->trazoRegistrado = false;
        editor->trazoMoviendo = false;
        editor->ultimaCasillaX = INT_MIN;
        editor->ultimaCasillaY = INT_MIN;

        if (editor->modo == MODO_EDITAR) {
            struct nodo *nodo = editor->casillaValida ? Nivel_ObjetoEn(editor->nivel, editor->casillaX, editor->casillaY) : NULL;
            if (nodo) {
                Seleccionar(editor, nodo->dato.px, nodo->dato.py);
                editor->trazoMoviendo = true;
                editor->agarreDx = nodo->dato.px - editor->casillaX;
                editor->agarreDy = nodo->dato.py - editor->casillaY;
            } else {
                Deseleccionar(editor);
            }
        }
    }
    if (!IsMouseButtonDown(MOUSE_BUTTON_LEFT)) editor->trazoActivo = false;
    if (!editor->trazoActivo || !editor->casillaValida) return;

    /* Solo actuamos al entrar en una casilla nueva */
    if (editor->casillaX == editor->ultimaCasillaX && editor->casillaY == editor->ultimaCasillaY) return;
    const bool primera = (editor->ultimaCasillaX == INT_MIN);
    const int cx = editor->casillaX, cy = editor->casillaY;

    switch (editor->modo) {
    case MODO_CONSTRUIR: {
        if (!primera && !editor->arrastrar) break;

        ObjetoNivel objeto = { editor->tipoPincel, editor->anclaPincelX, editor->anclaPincelY, editor->rotacionPincel };
        if (!Nivel_PuedeColocar(editor->nivel, &objeto, NULL)) break;   /* encima de otro objeto */

        if (Nivel_Cantidad(editor->nivel) >= MAX_OBJETOS) {
            Avisar(editor, "Limite de objetos alcanzado");
            break;
        }
        RegistrarTrazo(editor);
        Nivel_Agregar(editor->nivel, objeto);
    } break;

    case MODO_BORRAR: {
        if (!primera && !editor->arrastrar) break;
        struct nodo *nodo = Nivel_ObjetoEn(editor->nivel, cx, cy);
        if (nodo) {
            RegistrarTrazo(editor);
            lista_eliminar_nodo(&editor->nivel->objetos, nodo);
        }
    } break;

    case MODO_EDITAR: {
        struct nodo *nodo = NodoSeleccionado(editor);
        if (primera || !editor->trazoMoviendo || !nodo) break;

        ObjetoNivel prueba = nodo->dato;
        prueba.px = cx + editor->agarreDx;
        prueba.py = cy + editor->agarreDy;
        if ((prueba.px != nodo->dato.px || prueba.py != nodo->dato.py) &&
            Nivel_PuedeColocar(editor->nivel, &prueba, nodo)) {
            RegistrarTrazo(editor);
            nodo->dato = prueba;
            Seleccionar(editor, prueba.px, prueba.py);
        }
    } break;

    default:
        break;
    }

    editor->ultimaCasillaX = cx;
    editor->ultimaCasillaY = cy;
}

/* ------------------
 * API
 * ------------------
*/
void Editor_Iniciar(Editor *editor, Nivel *nivel)
{
    memset(editor, 0, sizeof *editor);
    editor->nivel = nivel;
    Historial_Iniciar(&editor->historial);
    editor->modo = MODO_CONSTRUIR;
    editor->tipoPincel = OBJ_PINCHO;
    editor->pestana = PestanaDelTipo(OBJ_PINCHO);
    editor->arrastrar = true;
    editor->mostrarCuadricula = true;
    editor->mostrarPasillos = true;
    editor->botonSobre = -1;
    editor->planoDesactualizado = true;

    editor->menuNivel  = Desplegable_Crear(290.0f, 30.0f, 150.0f, nivel->numero - 1);
    editor->menuMusica = Desplegable_Crear(0.0f, 30.0f, DESPLEGABLE_ANCHO, nivel->musica + 1);

    ConstruirLayout(editor);
    SincronizarMusica(editor);
    ReiniciarCamara(editor);
}

void Editor_Liberar(Editor *editor)
{
    Historial_Liberar(&editor->historial);
}

void Editor_Actualizar(Editor *editor, float tiempoTranscurrido)
{
    RefrescarInterfaz(editor);
    const Vector2 mouse = GetMousePosition();

    ActualizarMenus(editor);
    RefrescarInterfaz(editor);   /* el layout depende del botón bajo el mouse y de los menús */

    ManejarAtajos(editor);

    if (editor->botonSobre >= 0 && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        const BotonInterfaz *boton = &editor->botones[editor->botonSobre];
        if (boton->habilitado) HacerAccion(editor, boton->accion);
    }

    ActualizarCamaraEditor(editor, tiempoTranscurrido, mouse);
    ActualizarCasillaBajoCursor(editor, mouse);
    if (!editor->menuUsaMouse) ActualizarEntradaMundo(editor);
    ValidarSeleccion(editor);

    if (editor->planoDesactualizado) {
        Pasillo_ConstruirPlano(editor->nivel->objetos, &editor->plano);
        editor->planoDesactualizado = false;
    }
    if (editor->tiempoAviso > 0.0f) editor->tiempoAviso -= tiempoTranscurrido;

    RefrescarInterfaz(editor);   /* que el dibujo refleje los cambios de este frame */
}

/* ------------------
 * DIBUJO
 * ------------------
*/
static void DibujarInicioYFin(const Editor *editor, Rectangle vista)
{
    const float px = 1.0f / editor->camara.zoom;   /* 1 píxel de pantalla en unidades de mundo */

    /* Inicio: línea y silueta del jugador (siempre empieza como cubo) */
    DrawLineEx((Vector2){ 0, vista.y }, (Vector2){ 0, 0 }, 3 * px, (Color){ 255, 160, 40, 200 });
    Rectangle inicio = { 0, -TAMANIO_JUGADOR, TAMANIO_JUGADOR, TAMANIO_JUGADOR };
    DrawRectangleRec(inicio, (Color){ 125, 255, 0, 50 });
    DrawRectangleLinesEx(inicio, 3 * px, (Color){ 125, 255, 0, 200 });
    DrawText("INICIO", 6, (int)(-TAMANIO_JUGADOR - 26), 20, (Color){ 255, 255, 255, 200 });

    /* Meta: línea discontinua */
    float finX = Nivel_FinX(editor->nivel);
    if (finX >= vista.x && finX <= vista.x + vista.width) {
        for (float y = 0; y > vista.y; y -= 28.0f) {
            DrawLineEx((Vector2){ finX, y }, (Vector2){ finX, y - 14.0f }, 3 * px, (Color){ 255, 255, 255, 170 });
        }
        DrawText("FIN", (int)(finX + 8), (int)(-TAMANIO_JUGADOR - 26), 20, (Color){ 255, 255, 255, 200 });
    }
}

/* ------------------
 * Dibuja el mundo: suelo, cuadrícula, pasillos, objetos, selección y vista previa del pincel
 * ------------------
*/
static void DibujarMundo(const Editor *editor)
{
    BeginMode2D(editor->camara);

    Rectangle vista = Escenario_MundoVisible(editor->camara);
    Escenario_DibujarSuelo(vista, 0.0f);
    if (editor->mostrarCuadricula) Escenario_DibujarCuadricula(vista);
    if (editor->mostrarPasillos)   Escenario_DibujarPasillos(&editor->plano, vista, Nivel_FinX(editor->nivel), editor->camara.zoom);
    DibujarInicioYFin(editor, vista);

    const struct nodo *seleccionado = NodoSeleccionado(editor);
    const struct nodo *bajoCursor = editor->casillaValida ? Nivel_ObjetoEn(editor->nivel, editor->casillaX, editor->casillaY) : NULL;

    for (const struct nodo *aux = editor->nivel->objetos; aux; aux = aux->link) {
        if (!CheckCollisionRecs(Objetos_Rect(&aux->dato), vista)) continue;

        EstiloDibujo estilo = ESTILO_NORMAL;
        if (aux == seleccionado)                                          estilo = ESTILO_SELECCIONADO;
        else if (aux == bajoCursor && editor->modo == MODO_BORRAR)        estilo = ESTILO_PELIGRO;
        Objetos_Dibujar(&aux->dato, estilo);
    }

    /* Vista previa del objeto a colocar: roja si no cabe (se encima o se sale) */
    if (editor->casillaValida && editor->modo == MODO_CONSTRUIR) {
        ObjetoNivel fantasma = { editor->tipoPincel, editor->anclaPincelX, editor->anclaPincelY, editor->rotacionPincel };
        bool cabe = Nivel_PuedeColocar(editor->nivel, &fantasma, NULL);
        Objetos_DibujarEnRect(fantasma.tipo, fantasma.rotacion, Objetos_Rect(&fantasma), cabe ? ESTILO_FANTASMA : ESTILO_PELIGRO);
        DrawRectangleLinesEx(Objetos_Rect(&fantasma), 2.0f / editor->camara.zoom,
                             cabe ? (Color){ 255, 255, 255, 140 } : (Color){ 255, 90, 90, 200 });
    } else if (editor->casillaValida && editor->modo != MODO_VER) {
        DrawRectangleLinesEx(Objetos_RectCasilla(editor->casillaX, editor->casillaY), 2.0f / editor->camara.zoom,
                             (Color){ 255, 255, 255, 140 });
    }
    if (seleccionado) {
        DrawRectangleLinesEx(Objetos_Rect(&seleccionado->dato), 3.0f / editor->camara.zoom, (Color){ 140, 255, 140, 255 });
    }

    EndMode2D();
}

/* ------------------
 * Fondo del panel inferior y sus separadores
 * ------------------
*/
static void DibujarPanel(const Editor *editor)
{
    DrawRectangleRec(editor->panel, COL_PANEL);
    DrawRectangle(0, (int)editor->panel.y, (int)editor->panel.width, 3, COL_PANEL_BORDE);

    /* separadores verticales entre secciones */
    float izq = editor->areaCentral.x - 15, der = editor->areaCentral.x + editor->areaCentral.width + 15;
    DrawRectangle((int)izq, (int)editor->panel.y + 14, 2, (int)editor->panel.height - 28, (Color){ 50, 56, 76, 255 });
    DrawRectangle((int)der, (int)editor->panel.y + 14, 2, (int)editor->panel.height - 28, (Color){ 50, 56, 76, 255 });
}

/* ------------------
 * Dibuja todos los botones (y el objeto de cada casilla de la paleta)
 * ------------------
*/
static void DibujarBotones(const Editor *editor)
{
    const bool presionado = IsMouseButtonDown(MOUSE_BUTTON_LEFT);
    for (int i = 0; i < editor->cantidadBotones; i++) {
        const BotonInterfaz *boton = &editor->botones[i];
        bool sobre = (i == editor->botonSobre) && boton->habilitado;
        Interfaz_DibujarBoton(boton, sobre, sobre && presionado);

        /* Las casillas de la paleta muestran el objeto que representan */
        if (boton->accion >= ACC_ELEGIR_BASE && boton->accion < ACC_PESTANA_BASE) {
            float margen = boton->area.height * 0.12f;
            Rectangle r = { boton->area.x + margen, boton->area.y + margen,
                            boton->area.width - 2 * margen, boton->area.height - 2 * margen };
            if (sobre && presionado) r.y += 3;
            Objetos_DibujarIcono(boton->accion - ACC_ELEGIR_BASE, r);
        }
    }
}

/* ------------------
 * Mensaje del centro del panel en los modos que no usan paleta
 * ------------------
*/
static void DibujarPistaCentral(const Editor *editor)
{
    const char *titulo = NULL, *texto = NULL;
    if (editor->modo == MODO_BORRAR) {
        titulo = "MODO BORRAR";
        texto  = "Haz clic o arrastra sobre los objetos para quitarlos";
    } else if (editor->modo == MODO_VER) {
        titulo = "MODO VER";
        texto  = "Arrastra con el clic izquierdo para recorrer el nivel";
    }
    if (!titulo) return;

    Vector2 c = { editor->areaCentral.x + editor->areaCentral.width * 0.5f, editor->areaCentral.y + editor->areaCentral.height * 0.5f };
    Interfaz_DibujarTextoCentrado(titulo, (Vector2){ c.x, c.y - 18 }, 28, WHITE, COL_TEXTO_CONTORNO);
    int tamanio = Interfaz_AjustarTamanioTexto(texto, editor->areaCentral.width - 10, 18, 10);
    Interfaz_DibujarTextoCentrado(texto, (Vector2){ c.x, c.y + 18 }, tamanio, (Color){ 190, 200, 220, 255 }, COL_TEXTO_CONTORNO);
}

/* ------------------
 * Textos de la barra superior y la ayuda contextual
 * ------------------
*/
static void DibujarInformacion(const Editor *editor)
{
    const float ancho = (float)GetScreenWidth();

    /* Los textos de las etiquetas de los menús */
    Interfaz_DibujarTextoContorno("NIVEL",  editor->menuNivel.caja.x,  8, 14, (Color){ 210, 225, 255, 255 }, COL_TEXTO_CONTORNO);
    Interfaz_DibujarTextoContorno("MUSICA  (M: probar)", editor->menuMusica.caja.x, 8, 14, (Color){ 210, 225, 255, 255 }, COL_TEXTO_CONTORNO);

    /* Información entre los dos menús; se encoge si no cabe */
    float izq = editor->menuNivel.caja.x + editor->menuNivel.caja.width + 20.0f;
    float der = editor->menuMusica.caja.x - 20.0f;
    float centroX = (izq + der) * 0.5f;

    const char *info = TextFormat("%s  |  %d obj%s  |  %d%%", NOMBRES_MODO[editor->modo], Nivel_Cantidad(editor->nivel),
                                  editor->sucio ? " *" : "", (int)(editor->camara.zoom * 100.0f + 0.5f));
    int tamanioInfo = Interfaz_AjustarTamanioTexto(info, der - izq, 20, 12);
    Interfaz_DibujarTextoCentrado(info, (Vector2){ centroX, 36 }, tamanioInfo, WHITE, COL_TEXTO_CONTORNO);

    if (editor->casillaValida) {
        Interfaz_DibujarTextoCentrado(TextFormat("Casilla (%d, %d)", editor->casillaX, editor->casillaY),
                                      (Vector2){ centroX, 62 }, 16, (Color){ 210, 225, 255, 255 }, COL_TEXTO_CONTORNO);
    }

    /* Ayuda contextual, alineada a la derecha justo encima del panel (a la derecha de las pestañas) */
    const char *ayuda;
    switch (editor->modo) {
    case MODO_CONSTRUIR:
        ayuda = (editor->pestana == NUM_PESTANAS - 1)
              ? "Portales: la nave y el wave crean un pasillo de 10 casillas (C: verlo)  |  Tab: pestaña"
              : "Clic/arrastrar: colocar  |  R: rotar  |  Tab: pestana  |  Clic der.: mover camara  |  Ctrl+Rueda: zoom";
        break;
    case MODO_EDITAR:  ayuda = "Clic: seleccionar  |  Arrastrar o flechas: mover  |  R: rotar  |  Supr: eliminar"; break;
    case MODO_BORRAR:  ayuda = "Clic/arrastrar: borrar  |  Clic der.: mover camara  |  Ctrl+Rueda: zoom"; break;
    default:           ayuda = "Arrastrar: mover camara  |  Rueda: desplazar  |  Ctrl+Rueda: zoom"; break;
    }
    const char *ayuda2 = "Ctrl+Z / Ctrl+Y: deshacer / rehacer  |  Ctrl+S: guardar  |  Enter: jugar  |  1-4: modos  |  C: pasillos  |  Esc: menu";

    float izquierdaAyuda = (editor->modo == MODO_CONSTRUIR ? editor->bordeDerechoPestanas : 0.0f) + 16.0f;
    float anchoAyuda = ancho - 16.0f - izquierdaAyuda;
    int t1 = Interfaz_AjustarTamanioTexto(ayuda,  anchoAyuda, 14, 10);
    int t2 = Interfaz_AjustarTamanioTexto(ayuda2, anchoAyuda, 14, 10);
    float y = editor->panel.y - 44;
    Interfaz_DibujarTextoContorno(ayuda,  ancho - 16 - MeasureText(ayuda,  t1), y,      t1, (Color){ 230, 240, 255, 255 }, COL_TEXTO_CONTORNO);
    Interfaz_DibujarTextoContorno(ayuda2, ancho - 16 - MeasureText(ayuda2, t2), y + 20, t2, (Color){ 190, 205, 235, 255 }, COL_TEXTO_CONTORNO);
}

/* ------------------
 * Dibuja el mensaje breve (toast) con desvanecimiento
 * ------------------
*/
static void DibujarAviso(const Editor *editor)
{
    if (editor->tiempoAviso <= 0.0f) return;
    float alfa = Acotar(editor->tiempoAviso / 0.4f, 0.0f, 1.0f);
    const int tamanio = 22;
    int ancho = MeasureText(editor->aviso, tamanio);
    float cx = GetScreenWidth() * 0.5f, y = 100;
    Rectangle fondo = { cx - ancho * 0.5f - 18, y - 10, ancho + 36.0f, tamanio + 20.0f };
    DrawRectangleRounded(fondo, 0.5f, 8, Fade(BLACK, 0.6f * alfa));
    Interfaz_DibujarTextoContorno(editor->aviso, cx - ancho * 0.5f, y, tamanio, Fade(WHITE, alfa), Fade(COL_TEXTO_CONTORNO, alfa));
}

void Editor_Dibujar(const Editor *editor)
{
    Escenario_DibujarFondo(editor->camara);
    DibujarMundo(editor);
    DibujarPanel(editor);
    DibujarBotones(editor);
    DibujarPistaCentral(editor);
    DibujarInformacion(editor);
    DibujarAviso(editor);

    /* Los menús van al final: su lista queda encima de todo lo demás */
    char textos[NUM_NIVELES][16];
    const char *opcionesNivel[NUM_NIVELES];
    const char *opcionesMusica[PISTA_CANTIDAD + 1];
    TextosMenuNivel(textos, opcionesNivel);
    TextosMenuMusica(opcionesMusica);
    Desplegable_Dibujar(&editor->menuNivel,  opcionesNivel,  NUM_NIVELES);
    Desplegable_Dibujar(&editor->menuMusica, opcionesMusica, PISTA_CANTIDAD + 1);
}
