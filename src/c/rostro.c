#include "rostro.h"
#include "config.h"
#include "iluminacion.h"
#include "raymath.h"
#include "rlgl.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ------------------
 * AJUSTES DEL ROSTRO
 * ------------------
*/
#define ROSTRO_VERTICES_EXTRA     3        /* nuca, centro del ojo izquierdo y del derecho */
#define ROSTRO_EXAGERACION        1.9f     /* las expresiones de la práctica, más marcadas  */
#define ROSTRO_ALCANCE            0.075f   /* qué tan lejos llega cada movimiento           */
#define ROSTRO_PESO_MINIMO        0.04f    /* con menos de esto ya no se sigue propagando   */
#define ROSTRO_PROFUNDIDAD        0.55f    /* qué tan abombada es la cara                   */
#define ROSTRO_VELOCIDAD_TEXTURA  0.05f    /* la textura se desliza, como en la práctica    */
#define ROSTRO_RADIO_PUPILA       0.045f
#define ROSTRO_BRILLO_TEXTURA     115      /* aclara el negro puro, que no refleja la luz   */

/* ------------------
 * Colores que se multiplican a la textura para que se lean las expresiones
 * ------------------
*/
#define COL_ROSTRO_PIEL    (Color){ 255, 255, 255, 255 }
#define COL_ROSTRO_CEJAS   (Color){  40,  15,  45, 255 }
#define COL_ROSTRO_LABIOS  (Color){ 165,  25,  45, 255 }
#define COL_ROSTRO_BOCA    (Color){  15,   2,   8, 255 }   /* línea entre los labios */

/* ------------------
 * GRAFO DE LA MALLA
 * Cada vértice guarda una lista simple con sus vecinos.
 * ------------------
*/
struct nodo_adyacente
{
    int destino;
    struct nodo_adyacente *link;
};

/* ------------------
 * Vértices consecutivos que forman una parte del rostro
 * ------------------
*/
typedef struct {
    int inicio, cantidad;
} SeccionRostro;

typedef struct {
    int cantidadVertices;
    Vector3 *poses[EXPRESION_CANTIDAD];    /* una copia completa de los vértices por expresión */
    struct nodo_adyacente **adyacentes;

    int (*triangulos)[3];
    int cantidadTriangulos;

    SeccionRostro contorno, cejaIzquierda, cejaDerecha, ojoIzquierdo, ojoDerecho;
} GrafoRostro;

/* ------------------
 * Un punto de la cara que se mueve en una expresión (tabla de la Práctica 1)
 * ------------------
*/
typedef struct {
    int id;
    float desplazamientoX, desplazamientoY;
} Movimiento;

/* ------------------
 * Elevación (o hundimiento, si es negativa) con forma de campana de Gauss
 * ------------------
*/
typedef struct {
    float x, y;            /* centro */
    float anchoX, anchoY;
    float altura;
} Relieve;

static const Movimiento MOVIMIENTOS_FELIZ[] = {
    { 138, -0.020f,  0.050f }, { 128,  0.020f,  0.050f },   /* comisuras    */
    { 216,  0.000f,  0.022f }, { 351,  0.000f,  0.022f },   /* pómulos      */
    { 234,  0.000f,  0.018f }, { 370,  0.000f,  0.018f },   /* mejillas     */
    {  63,  0.000f,  0.012f }, {  80,  0.000f,  0.012f },   /* ojos (abajo) */
    { 112,  0.000f,  0.008f }, { 133,  0.000f,  0.015f },   /* labios       */
};

static const Movimiento MOVIMIENTOS_ENOJADO[] = {
    {  44,  0.018f, -0.045f }, {  45,  0.018f, -0.038f },   /* ceja izquierda, punta interna */
    {  47, -0.018f, -0.045f }, {  46, -0.018f, -0.038f },   /* ceja derecha, punta interna   */
    {  38,  0.000f,  0.015f }, {  53,  0.000f,  0.015f },   /* cejas, punta externa          */
    { 112,  0.000f, -0.014f }, { 133,  0.000f,  0.014f },   /* labios apretados              */
    { 138,  0.012f, -0.010f }, { 128, -0.012f, -0.010f },   /* comisuras                     */
};

static const Movimiento MOVIMIENTOS_TRISTE[] = {
    { 138,  0.012f, -0.045f }, { 128, -0.012f, -0.045f },   /* comisuras caídas     */
    {  44,  0.000f,  0.032f }, {  45,  0.000f,  0.028f },   /* cejas, punta interna */
    {  47,  0.000f,  0.032f }, {  46,  0.000f,  0.028f },
    {  38,  0.000f, -0.014f }, {  53,  0.000f, -0.014f },   /* cejas, punta externa */
    { 133,  0.000f,  0.012f },                              /* labio inferior       */
};

/* ------------------
 * La práctica solo tenía X y Y: esta tabla le da la profundidad a cada zona
 * ------------------
*/
static const Relieve RELIEVES[] = {
    {  0.026f, -0.050f, 0.085f, 0.085f,  0.27f },   /* punta de la nariz */
    {  0.020f,  0.170f, 0.060f, 0.170f,  0.15f },   /* dorso de la nariz */
    { -0.150f, -0.085f, 0.055f, 0.050f,  0.09f },   /* aletas            */
    {  0.200f, -0.085f, 0.055f, 0.050f,  0.09f },
    { -0.540f,  0.110f, 0.150f, 0.120f,  0.09f },   /* pómulos           */
    {  0.560f,  0.140f, 0.150f, 0.120f,  0.09f },
    { -0.380f,  0.560f, 0.210f, 0.060f,  0.08f },   /* cejas             */
    {  0.400f,  0.590f, 0.210f, 0.060f,  0.08f },
    { -0.320f,  0.350f, 0.160f, 0.075f, -0.10f },   /* cuencas           */
    {  0.350f,  0.375f, 0.160f, 0.075f, -0.10f },
    {  0.015f, -0.400f, 0.170f, 0.080f,  0.10f },   /* labios            */
    {  0.018f, -0.580f, 0.150f, 0.045f, -0.05f },   /* surco del mentón  */
    {  0.018f, -0.760f, 0.150f, 0.100f,  0.12f },   /* mentón            */
    { -0.520f, -0.480f, 0.110f, 0.150f,  0.06f },   /* mandíbula         */
    {  0.540f, -0.480f, 0.110f, 0.150f,  0.06f },
};

#define CANTIDAD_DE(arreglo)  ((int)(sizeof(arreglo) / sizeof((arreglo)[0])))

static GrafoRostro grafo;
static Mesh mallaPiel, mallaOjos, mallaPupila;
static Texture2D texturaPiel;
static bool rostroCargado = false;

/* ---------------------------
 * GRAFO
 * ---------------------------
 */

/* ------------------
 * Agrega destino a la lista de vecinos de origen, si todavía no está
 * ------------------
*/
static void AgregarVecino(int origen, int destino)
{
    for (const struct nodo_adyacente *aux = grafo.adyacentes[origen]; aux; aux = aux->link)
        if (aux->destino == destino) return;

    struct nodo_adyacente *nuevo = (struct nodo_adyacente *)malloc(sizeof(struct nodo_adyacente));
    if (!nuevo) return;
    nuevo->destino = destino;
    nuevo->link = grafo.adyacentes[origen];
    grafo.adyacentes[origen] = nuevo;
}

/* ------------------
 * Arista no dirigida: cada vértice queda en la lista del otro
 * ------------------
*/
static void AgregarArista(int a, int b)
{
    if (a == b || a < 0 || b < 0 || a >= grafo.cantidadVertices || b >= grafo.cantidadVertices) return;
    AgregarVecino(a, b);
    AgregarVecino(b, a);
}

/* ------------------
 * Libera el grafo completo y lo deja en ceros
 * ------------------
*/
static void LiberarGrafo(void)
{
    if (grafo.adyacentes) {
        for (int i = 0; i < grafo.cantidadVertices; i++) {
            struct nodo_adyacente *aux = grafo.adyacentes[i];
            while (aux) {
                struct nodo_adyacente *siguiente = aux->link;
                free(aux);
                aux = siguiente;
            }
        }
    }
    free(grafo.adyacentes);
    free(grafo.triangulos);
    for (int e = 0; e < EXPRESION_CANTIDAD; e++) free(grafo.poses[e]);
    memset(&grafo, 0, sizeof grafo);
}

/* ------------------
 * Profundidad de un punto del rostro: domo general + tabla RELIEVES
 * ------------------
*/
static float ProfundidadEn(float x, float y)
{
    const float borde = 1.0f - 0.95f * (x * x) / (0.76f * 0.76f) - 0.90f * (y * y) / (0.91f * 0.91f);
    float z = ROSTRO_PROFUNDIDAD * sqrtf(fmaxf(borde, 0.0f));

    for (int i = 0; i < CANTIDAD_DE(RELIEVES); i++) {
        const float dx = (x - RELIEVES[i].x) / RELIEVES[i].anchoX;
        const float dy = (y - RELIEVES[i].y) / RELIEVES[i].anchoY;
        z += RELIEVES[i].altura * expf(-0.5f * (dx * dx + dy * dy));
    }
    return z;
}

/* ---------------------------
 * ARCHIVO rostro_malla.txt
 * ---------------------------
 */

/* ------------------
 * Reserva la memoria que depende de la cantidad de vértices
 * ------------------
*/
static bool ReservarVertices(int cantidad)
{
    if (cantidad <= 0 || grafo.cantidadVertices != 0) return false;
    grafo.cantidadVertices = cantidad;
    grafo.adyacentes = (struct nodo_adyacente **)calloc((size_t)cantidad, sizeof *grafo.adyacentes);
    if (!grafo.adyacentes) return false;
    for (int e = 0; e < EXPRESION_CANTIDAD; e++) {
        grafo.poses[e] = (Vector3 *)calloc((size_t)cantidad, sizeof(Vector3));
        if (!grafo.poses[e]) return false;
    }
    return true;
}

/* ------------------
 * Lee los encabezados [VERTICES], [SECCION], [ARISTAS] y [TRIANGULOS].
 * Devuelve false si el encabezado está dañado.
 * ------------------
*/
static bool LeerEncabezado(const char *linea, char *bloque, int verticesLeidos)
{
    char nombre[32];
    int cantidad = 0;

    if (sscanf(linea, "[VERTICES] %d", &cantidad) == 1) {
        *bloque = 'V';
        return ReservarVertices(cantidad);
    }
    if (sscanf(linea, "[SECCION] %31s %d", nombre, &cantidad) == 2) {
        const SeccionRostro seccion = { verticesLeidos, cantidad };
        if (strcmp(nombre, "Contorno") == 0) grafo.contorno = seccion;
        if (strcmp(nombre, "CejaIzq") == 0)  grafo.cejaIzquierda = seccion;
        if (strcmp(nombre, "CejaDer") == 0)  grafo.cejaDerecha = seccion;
        if (strcmp(nombre, "OjoIzq") == 0)   grafo.ojoIzquierdo = seccion;
        if (strcmp(nombre, "OjoDer") == 0)   grafo.ojoDerecho = seccion;
        return true;
    }
    if (strncmp(linea, "[ARISTAS]", 9) == 0) {
        *bloque = 'A';
        return true;
    }
    if (sscanf(linea, "[TRIANGULOS] %d", &cantidad) == 1 && cantidad > 0 && !grafo.triangulos) {
        *bloque = 'T';
        grafo.triangulos = malloc((size_t)cantidad * sizeof *grafo.triangulos);
        return grafo.triangulos != NULL;
    }
    return false;
}

/* ------------------
 * Guarda un triángulo con sus vértices en sentido antihorario (visto de
 * frente) y mete sus tres lados al grafo
 * ------------------
*/
static bool GuardarTriangulo(int a, int b, int c, int indice)
{
    const int n = grafo.cantidadVertices;
    if (a < 0 || b < 0 || c < 0 || a >= n || b >= n || c >= n) return false;

    const Vector3 *p = grafo.poses[EXPRESION_NEUTRO];
    const float cruz = (p[b].x - p[a].x) * (p[c].y - p[a].y) - (p[b].y - p[a].y) * (p[c].x - p[a].x);
    grafo.triangulos[indice][0] = a;
    grafo.triangulos[indice][1] = (cruz >= 0.0f) ? b : c;
    grafo.triangulos[indice][2] = (cruz >= 0.0f) ? c : b;

    AgregarArista(a, b);
    AgregarArista(b, c);
    AgregarArista(c, a);
    return true;
}

/* ------------------
 * Lee el archivo completo y llena el grafo con la pose neutra
 * ------------------
*/
static bool LeerMalla(const char *ruta)
{
    FILE *archivo = fopen(ruta, "r");
    if (!archivo) return false;

    char linea[256], bloque = 0;
    int verticesLeidos = 0, totalTriangulos = 0;
    bool correcto = true;

    while (correcto && fgets(linea, sizeof linea, archivo)) {
        const char *contenido = linea + strspn(linea, " \t\r\n");
        int id, a, b, c;
        float x, y;

        if (*contenido == '\0' || *contenido == '#') continue;

        if (*contenido == '[') {
            correcto = LeerEncabezado(contenido, &bloque, verticesLeidos);
            if (bloque == 'T' && correcto) sscanf(contenido, "[TRIANGULOS] %d", &totalTriangulos);
        } else if (bloque == 'V') {
            correcto = sscanf(contenido, "%d %f %f", &id, &x, &y) == 3 &&
                       id == verticesLeidos && id < grafo.cantidadVertices;
            if (correcto) grafo.poses[EXPRESION_NEUTRO][verticesLeidos++] = (Vector3){ x, y, ProfundidadEn(x, y) };
        } else if (bloque == 'A') {
            correcto = sscanf(contenido, "%d %d", &a, &b) == 2;
            if (correcto) AgregarArista(a, b);
        } else if (bloque == 'T') {
            correcto = grafo.cantidadTriangulos < totalTriangulos &&
                       sscanf(contenido, "%d %d %d", &a, &b, &c) == 3 &&
                       GuardarTriangulo(a, b, c, grafo.cantidadTriangulos);
            if (correcto) grafo.cantidadTriangulos++;
        }
    }
    fclose(archivo);

    return correcto && verticesLeidos > 0 && verticesLeidos == grafo.cantidadVertices &&
           grafo.cantidadTriangulos > 0 && grafo.cantidadTriangulos == totalTriangulos &&
           grafo.contorno.cantidad > 2 && grafo.ojoIzquierdo.cantidad > 2 && grafo.ojoDerecho.cantidad > 2;
}

/* ---------------------------
 * EXPRESIONES
 * ---------------------------
 */

/* ------------------
 * Recorre el grafo desde el vértice que se mueve (origen) hacia sus vecinos,
 * y los vecinos de sus vecinos. En la práctica solo el primer vecino
 * acompañaba, a la mitad; aquí el movimiento se va apagando con la distancia
 * y la piel se estira sin picos.
 * ------------------
*/
static void PropagarMovimiento(Vector3 *pose, bool *visitados, int origen, int vertice, float dx, float dy)
{
    const Vector3 a = grafo.poses[EXPRESION_NEUTRO][origen], b = grafo.poses[EXPRESION_NEUTRO][vertice];
    const float lejosX = (b.x - a.x) / ROSTRO_ALCANCE, lejosY = (b.y - a.y) / ROSTRO_ALCANCE;
    const float peso = expf(-0.5f * (lejosX * lejosX + lejosY * lejosY));

    if (visitados[vertice] || peso < ROSTRO_PESO_MINIMO) return;
    visitados[vertice] = true;
    pose[vertice].x += dx * peso;
    pose[vertice].y += dy * peso;

    for (const struct nodo_adyacente *aux = grafo.adyacentes[vertice]; aux; aux = aux->link)
        PropagarMovimiento(pose, visitados, origen, aux->destino, dx, dy);
}

/* ------------------
 * Construye una expresión a partir de la pose neutra y su tabla de movimientos
 * ------------------
*/
static void ConstruirExpresion(ExpresionRostro expresion, const Movimiento *movimientos, int cantidad)
{
    Vector3 *pose = grafo.poses[expresion];
    memcpy(pose, grafo.poses[EXPRESION_NEUTRO], (size_t)grafo.cantidadVertices * sizeof *pose);

    bool *visitados = (bool *)malloc((size_t)grafo.cantidadVertices * sizeof(bool));
    if (!visitados) return;

    for (int i = 0; i < cantidad; i++) {
        const int id = movimientos[i].id;
        if (id >= grafo.cantidadVertices) continue;

        memset(visitados, 0, (size_t)grafo.cantidadVertices * sizeof(bool));
        PropagarMovimiento(pose, visitados, id, id, movimientos[i].desplazamientoX * ROSTRO_EXAGERACION,
                           movimientos[i].desplazamientoY * ROSTRO_EXAGERACION);
    }
    free(visitados);
}

/* ---------------------------
 * MALLAS DE RAYLIB
 * ---------------------------
 */

/* ------------------
 * Reserva una malla con todos los vértices del rostro. Las coordenadas de
 * textura envuelven el rectángulo del rostro neutro (calcular_uv).
 * ------------------
*/
static Mesh CrearMalla(int cantidadTriangulos)
{
    const int total = grafo.cantidadVertices + ROSTRO_VERTICES_EXTRA;
    Mesh malla = { 0 };
    malla.vertexCount = total;
    malla.triangleCount = cantidadTriangulos;
    malla.vertices  = (float *)MemAlloc((unsigned int)(total * 3) * sizeof(float));
    malla.normals   = (float *)MemAlloc((unsigned int)(total * 3) * sizeof(float));
    malla.texcoords = (float *)MemAlloc((unsigned int)(total * 2) * sizeof(float));
    malla.indices   = (unsigned short *)MemAlloc((unsigned int)(cantidadTriangulos * 3) * sizeof(unsigned short));

    for (int i = 0; i < grafo.cantidadVertices; i++) {
        const Vector3 punto = grafo.poses[EXPRESION_NEUTRO][i];
        malla.texcoords[i * 2 + 0] = (punto.x + 0.75f) / 1.5f;
        malla.texcoords[i * 2 + 1] = (punto.y + 0.90f) / 1.8f;
    }
    return malla;
}

/* ------------------
 * Color de un vértice de la piel: cejas, labios, línea de la boca o piel
 * ------------------
*/
static Color ColorDeVertice(int i)
{
    const SeccionRostro izquierda = grafo.cejaIzquierda, derecha = grafo.cejaDerecha;
    if ((i >= izquierda.inicio && i < izquierda.inicio + izquierda.cantidad) ||
        (i >= derecha.inicio && i < derecha.inicio + derecha.cantidad)) return COL_ROSTRO_CEJAS;

    const Vector3 punto = grafo.poses[EXPRESION_NEUTRO][i];
    const float x = (punto.x - 0.011f) / 0.255f, y = (punto.y + 0.402f) / 0.102f;   /* elipse de la boca */
    if (x * x + y * y > 1.0f) return COL_ROSTRO_PIEL;
    return (fabsf(y) < 0.14f) ? COL_ROSTRO_BOCA : COL_ROSTRO_LABIOS;
}

/* ------------------
 * Pinta los vértices de la piel según la zona
 * ------------------
*/
static void PintarPiel(Mesh *malla)
{
    malla->colors = (unsigned char *)MemAlloc((unsigned int)(malla->vertexCount * 4));
    for (int i = 0; i < malla->vertexCount; i++) {
        const Color color = (i < grafo.cantidadVertices) ? ColorDeVertice(i) : COL_ROSTRO_PIEL;
        malla->colors[i * 4 + 0] = color.r;
        malla->colors[i * 4 + 1] = color.g;
        malla->colors[i * 4 + 2] = color.b;
        malla->colors[i * 4 + 3] = color.a;
    }
}

/* ------------------
 * Escribe los tres índices del siguiente triángulo
 * ------------------
*/
static void PonerTriangulo(Mesh *malla, int *cursor, int a, int b, int c)
{
    malla->indices[(*cursor)++] = (unsigned short)a;
    malla->indices[(*cursor)++] = (unsigned short)b;
    malla->indices[(*cursor)++] = (unsigned short)c;
}

/* ------------------
 * Abanico: une cada lado de una sección cerrada con un vértice central.
 * Las secciones del archivo van en sentido horario.
 * ------------------
*/
static void PonerAbanico(Mesh *malla, int *cursor, SeccionRostro seccion, int centro, bool haciaAtras)
{
    for (int i = 0; i < seccion.cantidad; i++) {
        const int a = seccion.inicio + i;
        const int b = seccion.inicio + (i + 1) % seccion.cantidad;
        if (haciaAtras) PonerTriangulo(malla, cursor, a, b, centro);
        else            PonerTriangulo(malla, cursor, b, a, centro);
    }
}

/* ------------------
 * Construye la piel (cara + tapa trasera, para que la malla sea cerrada) y
 * los ojos (el hueco que dejó la triangulación)
 * ------------------
*/
static void CrearMallas(void)
{
    const int nuca = grafo.cantidadVertices;
    int cursor = 0;

    mallaPiel = CrearMalla(grafo.cantidadTriangulos + grafo.contorno.cantidad);
    for (int i = 0; i < grafo.cantidadTriangulos; i++)
        PonerTriangulo(&mallaPiel, &cursor, grafo.triangulos[i][0], grafo.triangulos[i][1], grafo.triangulos[i][2]);
    PonerAbanico(&mallaPiel, &cursor, grafo.contorno, nuca, true);
    PintarPiel(&mallaPiel);

    cursor = 0;
    mallaOjos = CrearMalla(grafo.ojoIzquierdo.cantidad + grafo.ojoDerecho.cantidad);
    PonerAbanico(&mallaOjos, &cursor, grafo.ojoIzquierdo, nuca + 1, false);
    PonerAbanico(&mallaOjos, &cursor, grafo.ojoDerecho,   nuca + 2, false);

    UploadMesh(&mallaPiel, true);   /* true = dinámica: cambia en cada frame */
    UploadMesh(&mallaOjos, true);
    mallaPupila = GenMeshSphere(ROSTRO_RADIO_PUPILA, 12, 16);
}

/* ------------------
 * Vértice i de una malla como Vector3
 * ------------------
*/
static Vector3 LeerVector(const float *datos, int i)
{
    return (Vector3){ datos[i * 3 + 0], datos[i * 3 + 1], datos[i * 3 + 2] };
}

static void EscribirVector(float *datos, int i, Vector3 valor)
{
    datos[i * 3 + 0] = valor.x;
    datos[i * 3 + 1] = valor.y;
    datos[i * 3 + 2] = valor.z;
}

/* ------------------
 * Normales: producto cruz de dos lados de cada faceta, normalizado. Cada
 * vértice promedia las facetas que lo tocan (sombreado suave).
 * ------------------
*/
static void RecalcularNormales(Mesh *malla)
{
    memset(malla->normals, 0, (size_t)malla->vertexCount * 3 * sizeof(float));

    for (int t = 0; t < malla->triangleCount; t++) {
        const int a = malla->indices[t * 3 + 0], b = malla->indices[t * 3 + 1], c = malla->indices[t * 3 + 2];
        const Vector3 pa = LeerVector(malla->vertices, a);
        const Vector3 ladoAB = Vector3Subtract(LeerVector(malla->vertices, b), pa);
        const Vector3 ladoAC = Vector3Subtract(LeerVector(malla->vertices, c), pa);
        const Vector3 normalFaceta = Vector3Normalize(Vector3CrossProduct(ladoAB, ladoAC));

        EscribirVector(malla->normals, a, Vector3Add(LeerVector(malla->normals, a), normalFaceta));
        EscribirVector(malla->normals, b, Vector3Add(LeerVector(malla->normals, b), normalFaceta));
        EscribirVector(malla->normals, c, Vector3Add(LeerVector(malla->normals, c), normalFaceta));
    }
    for (int i = 0; i < malla->vertexCount; i++)
        EscribirVector(malla->normals, i, Vector3Normalize(LeerVector(malla->normals, i)));
}

/* ------------------
 * Manda a la tarjeta de video los vértices y normales que cambiaron
 * (0 y 2 son los búferes de posición y normal de raylib)
 * ------------------
*/
static void ActualizarMalla(Mesh *malla)
{
    const int bytes = malla->vertexCount * 3 * (int)sizeof(float);
    RecalcularNormales(malla);
    UpdateMeshBuffer(*malla, 0, malla->vertices, bytes, 0);
    UpdateMeshBuffer(*malla, 2, malla->normals, bytes, 0);
}

/* ------------------
 * Centro de un ojo: promedio de su contorno
 * ------------------
*/
static Vector3 CentroDeSeccion(const float *vertices, SeccionRostro seccion)
{
    Vector3 suma = { 0 };
    for (int i = 0; i < seccion.cantidad; i++)
        suma = Vector3Add(suma, LeerVector(vertices, seccion.inicio + i));
    return Vector3Scale(suma, 1.0f / (float)seccion.cantidad);
}

/* ---------------------------
 * FUNCIONES PÚBLICAS
 * ---------------------------
 */
bool Rostro_Cargar(void)
{
    if (rostroCargado) return true;

    if (!LeerMalla(ROSTRO_MALLA)) {
        TraceLog(LOG_WARNING, "ROSTRO: falta o esta danado '%s'; el villano se dibuja sin rostro", ROSTRO_MALLA);
        LiberarGrafo();
        return false;
    }

    ConstruirExpresion(EXPRESION_FELIZ,   MOVIMIENTOS_FELIZ,   CANTIDAD_DE(MOVIMIENTOS_FELIZ));
    ConstruirExpresion(EXPRESION_ENOJADO, MOVIMIENTOS_ENOJADO, CANTIDAD_DE(MOVIMIENTOS_ENOJADO));
    ConstruirExpresion(EXPRESION_TRISTE,  MOVIMIENTOS_TRISTE,  CANTIDAD_DE(MOVIMIENTOS_TRISTE));

    CrearMallas();
    rostroCargado = true;
    Rostro_Expresar(EXPRESION_NEUTRO, EXPRESION_NEUTRO, 0.0f);

    if (FileExists(ROSTRO_TEXTURA)) {
        Image imagen = LoadImage(ROSTRO_TEXTURA);
        ImageFlipVertical(&imagen);             /* v = 0 es la parte de abajo del rostro */
        ImageColorBrightness(&imagen, ROSTRO_BRILLO_TEXTURA);
        texturaPiel = LoadTextureFromImage(imagen);
        UnloadImage(imagen);
        GenTextureMipmaps(&texturaPiel);
        SetTextureFilter(texturaPiel, TEXTURE_FILTER_TRILINEAR);
        SetTextureWrap(texturaPiel, TEXTURE_WRAP_REPEAT);
    } else {
        TraceLog(LOG_WARNING, "ROSTRO: no se encontro '%s'", ROSTRO_TEXTURA);
    }
    TraceLog(LOG_INFO, "ROSTRO: %d vertices, %d triangulos", grafo.cantidadVertices, grafo.cantidadTriangulos);
    return true;
}

void Rostro_Liberar(void)
{
    if (!rostroCargado) return;
    UnloadMesh(mallaPiel);
    UnloadMesh(mallaOjos);
    UnloadMesh(mallaPupila);
    if (texturaPiel.id != 0) UnloadTexture(texturaPiel);
    texturaPiel = (Texture2D){ 0 };
    LiberarGrafo();
    rostroCargado = false;
}

bool Rostro_Disponible(void)
{
    return rostroCargado;
}

void Rostro_Expresar(ExpresionRostro desde, ExpresionRostro hasta, float avance)
{
    if (!rostroCargado) return;

    const int nuca = grafo.cantidadVertices;
    float *vertices = mallaPiel.vertices;

    for (int i = 0; i < grafo.cantidadVertices; i++)
        EscribirVector(vertices, i, Vector3Lerp(grafo.poses[desde][i], grafo.poses[hasta][i], avance));

    EscribirVector(vertices, nuca,     (Vector3){ 0.0f, 0.0f, -ROSTRO_PROFUNDIDAD });
    EscribirVector(vertices, nuca + 1, CentroDeSeccion(vertices, grafo.ojoIzquierdo));
    EscribirVector(vertices, nuca + 2, CentroDeSeccion(vertices, grafo.ojoDerecho));

    /* Los ojos comparten los mismos vértices con otros triángulos */
    memcpy(mallaOjos.vertices, vertices, (size_t)mallaPiel.vertexCount * 3 * sizeof(float));

    ActualizarMalla(&mallaPiel);
    ActualizarMalla(&mallaOjos);
}

void Rostro_Dibujar(float tiempo, Color colorPiel, Color colorOjos)
{
    if (!rostroCargado) return;

    const Texture2D sinTextura = { 0 };
    const Vector2 unaVez = { 1.0f, 1.0f }, quieta = { 0.0f, 0.0f };
    const Vector2 deslizada = { fmodf(tiempo * ROSTRO_VELOCIDAD_TEXTURA, 1.0f), 0.0f };

    Iluminacion_DibujarMalla(mallaPiel, texturaPiel, colorPiel, MATERIAL_PIEL, unaVez, deslizada);
    Iluminacion_DibujarMalla(mallaOjos, sinTextura, (Color){ 18, 4, 10, 255 }, MATERIAL_PIEL, unaVez, quieta);

    for (int ojo = 1; ojo <= 2; ojo++) {
        const Vector3 centro = LeerVector(mallaPiel.vertices, grafo.cantidadVertices + ojo);
        rlPushMatrix();
        rlTranslatef(centro.x, centro.y, centro.z);
        Iluminacion_DibujarMalla(mallaPupila, sinTextura, colorOjos, MATERIAL_PANTALLA, unaVez, quieta);
        rlPopMatrix();
    }
}
