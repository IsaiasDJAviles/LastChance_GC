#include "guion.h"
#include "raymath.h"
#include <stdlib.h>

/* ---------------------------
 * COLA DE VIÑETAS Y LISTA DE CUADROS
 * ---------------------------
 */

/* ------------------
 * Agrega una viñeta al final de la cola
 * ------------------
*/
static void Encolar(ColaVinetas *cola, EscenarioVineta escenario, Hablante hablante, float duracion, const char *texto)
{
    struct nodo_vineta *nuevo = (struct nodo_vineta *)malloc(sizeof(struct nodo_vineta));
    if (!nuevo) return;

    nuevo->dato = (Vineta){ escenario, hablante, duracion, texto, NULL };
    nuevo->link = NULL;

    if (cola->final) cola->final->link = nuevo;
    else             cola->frente = nuevo;
    cola->final = nuevo;
    cola->cantidad++;
}

/* ------------------
 * Agrega un cuadro clave al final de la lista de la ÚLTIMA viñeta encolada
 * ------------------
*/
static void AgregarCuadro(ColaVinetas *cola, CuadroClave cuadro)
{
    if (!cola->final) return;

    struct nodo_cuadro *nuevo = (struct nodo_cuadro *)malloc(sizeof(struct nodo_cuadro));
    if (!nuevo) return;
    nuevo->dato = cuadro;
    nuevo->link = NULL;

    struct nodo_cuadro **aux = &cola->final->dato.cuadros;
    while (*aux) aux = &(*aux)->link;
    *aux = nuevo;
}

void Guion_Desencolar(ColaVinetas *cola)
{
    struct nodo_vineta *primero = cola->frente;
    if (!primero) return;

    struct nodo_cuadro *aux = primero->dato.cuadros;
    while (aux) {
        struct nodo_cuadro *siguiente = aux->link;
        free(aux);
        aux = siguiente;
    }

    cola->frente = primero->link;
    if (!cola->frente) cola->final = NULL;
    cola->cantidad--;
    free(primero);
}

void Guion_Vaciar(ColaVinetas *cola)
{
    while (cola->frente) Guion_Desencolar(cola);
}

float Guion_Duracion(const ColaVinetas *cola)
{
    float suma = 0.0f;
    for (const struct nodo_vineta *aux = cola->frente; aux; aux = aux->link) suma += aux->dato.duracion;
    return suma;
}

CuadroClave Guion_Interpolar(const Vineta *vineta, float tiempo,
                             ExpresionRostro *expresionDesde, ExpresionRostro *expresionHasta, float *avance)
{
    CuadroClave resultado = { 0 };
    *expresionDesde = *expresionHasta = EXPRESION_NEUTRO;
    *avance = 0.0f;
    if (!vineta->cuadros) return resultado;

    /* Busca el par de cuadros que rodea al tiempo pedido */
    const struct nodo_cuadro *actual = vineta->cuadros;
    while (actual->link && actual->link->dato.tiempo <= tiempo) actual = actual->link;

    const CuadroClave *a = &actual->dato;
    const CuadroClave *b = actual->link ? &actual->link->dato : a;

    float t = (b->tiempo > a->tiempo) ? (tiempo - a->tiempo) / (b->tiempo - a->tiempo) : 0.0f;
    t = Clamp(t, 0.0f, 1.0f);
    t = t * t * (3.0f - 2.0f * t);   /* arranca y frena suave */

    resultado.tiempo = tiempo;
    resultado.posicionCamara = Vector3Lerp(a->posicionCamara, b->posicionCamara, t);
    resultado.objetivoCamara = Vector3Lerp(a->objetivoCamara, b->objetivoCamara, t);
    resultado.campoVision    = Lerp(a->campoVision, b->campoVision, t);
    resultado.posicionHeroe  = Vector3Lerp(a->posicionHeroe, b->posicionHeroe, t);
    resultado.expresion      = a->expresion;

    *expresionDesde = a->expresion;
    *expresionHasta = b->expresion;
    *avance = t;
    return resultado;
}


/* ------------------
 * ANIMACIÓN 1 (antes del nivel 1): el cubo, sus programas y el programa malicioso
 * ------------------
*/
static void GuionCuriosidad(ColaVinetas *cola)
{
    Encolar(cola, ESCENARIO_ESCRITORIO, HABLA_NARRADOR, 6.5f,
            "Dentro de una computadora vivía un cubo muy curioso.");
    AgregarCuadro(cola, (CuadroClave){ 0.0f, { -6.0f, 4.2f, 9.5f }, { 0.0f, 1.4f, -1.0f }, 45.0f, { 0.0f, 0.5f, 1.0f }, EXPRESION_NEUTRO });
    AgregarCuadro(cola, (CuadroClave){ 6.5f, {  2.5f, 1.8f, 6.0f }, { 0.0f, 1.0f,  0.0f }, 45.0f, { 0.0f, 0.5f, 1.0f }, EXPRESION_NEUTRO });

    Encolar(cola, ESCENARIO_ESCRITORIO, HABLA_NARRADOR, 8.5f,
            "Todos los días recorría sus programas:\nescribía, movía los ajustes, ponía música y veía películas.");
    AgregarCuadro(cola, (CuadroClave){ 0.0f, {  1.0f, 2.6f, 8.5f }, {  1.5f, 1.4f, -1.0f }, 45.0f, {  0.0f, 0.5f, 1.0f }, EXPRESION_NEUTRO });
    AgregarCuadro(cola, (CuadroClave){ 8.5f, { 18.0f, 2.6f, 8.5f }, { 18.5f, 1.4f, -1.0f }, 45.0f, { 18.5f, 0.5f, 1.0f }, EXPRESION_NEUTRO });

    Encolar(cola, ESCENARIO_ESCRITORIO, HABLA_NARRADOR, 6.0f,
            "Hasta que una noche encontró uno que nunca había visto.");
    AgregarCuadro(cola, (CuadroClave){ 0.0f, { 22.0f, 1.6f, 8.0f }, { 27.0f, 1.8f, -3.0f }, 50.0f, { 23.0f, 0.5f, 1.0f }, EXPRESION_NEUTRO });
    AgregarCuadro(cola, (CuadroClave){ 6.0f, { 26.5f, 1.6f, 5.5f }, { 28.0f, 1.8f, -3.0f }, 42.0f, { 26.0f, 0.5f, 0.6f }, EXPRESION_NEUTRO });

    Encolar(cola, ESCENARIO_ESCRITORIO, HABLA_CUBO, 7.5f,
            "Qué raro... no tiene nombre y no dice qué hace.\n¿Y si solo echo un vistazo?");
    AgregarCuadro(cola, (CuadroClave){ 0.0f, { 25.0f, 1.3f, 6.2f }, { 26.8f, 1.4f, 0.0f }, 45.0f, { 26.0f, 0.5f, 0.6f }, EXPRESION_NEUTRO });
    AgregarCuadro(cola, (CuadroClave){ 7.5f, { 26.2f, 1.2f, 5.2f }, { 27.0f, 1.3f, 0.0f }, 45.0f, { 26.0f, 0.5f, 0.6f }, EXPRESION_NEUTRO });

    Encolar(cola, ESCENARIO_ESCRITORIO, HABLA_NARRADOR, 5.0f,
            "La curiosidad pudo más... y entró.");
    AgregarCuadro(cola, (CuadroClave){ 0.0f, { 28.0f, 2.2f, 6.0f }, { 28.0f, 1.6f, -3.0f }, 45.0f, { 26.0f, 0.5f,  0.6f }, EXPRESION_NEUTRO });
    AgregarCuadro(cola, (CuadroClave){ 3.0f, { 28.0f, 1.9f, 3.0f }, { 28.0f, 1.7f, -3.0f }, 45.0f, { 28.0f, 1.5f, -3.8f }, EXPRESION_NEUTRO });
    AgregarCuadro(cola, (CuadroClave){ 5.0f, { 28.0f, 1.7f, -1.2f }, { 28.0f, 1.7f, -3.0f }, 45.0f, { 28.0f, 1.5f, -3.8f }, EXPRESION_NEUTRO });

    Encolar(cola, ESCENARIO_LABERINTO, HABLA_NARRADOR, 8.0f,
            "La puerta se cerró detrás de él.\nEl programa era una trampa: un laberinto lleno de peligros.");
    AgregarCuadro(cola, (CuadroClave){ 0.0f, { -7.0f, 13.0f, 9.0f }, { 0.0f, 0.0f, 0.0f }, 45.0f, { 0.0f, 0.5f, 0.0f }, EXPRESION_NEUTRO });
    AgregarCuadro(cola, (CuadroClave){ 8.0f, {  5.0f,  9.0f, 8.5f }, { 0.0f, 0.0f, 0.0f }, 45.0f, { 0.0f, 0.5f, 0.0f }, EXPRESION_NEUTRO });

    Encolar(cola, ESCENARIO_LABERINTO, HABLA_CUBO, 6.5f,
            "Ya no hay vuelta atrás.\nSi quiero salir, tengo que superarlo.");
    AgregarCuadro(cola, (CuadroClave){ 0.0f, { 1.8f, 2.4f, 4.4f }, { 0.0f, 0.6f, 0.0f }, 45.0f, { 0.0f, 0.5f, 0.0f }, EXPRESION_NEUTRO });
    AgregarCuadro(cola, (CuadroClave){ 6.5f, { 0.4f, 1.5f, 3.6f }, { 0.0f, 0.6f, 0.0f }, 42.0f, { 0.0f, 0.5f, 0.0f }, EXPRESION_NEUTRO });
}

/* ------------------
 * ANIMACIÓN 2 (antes del nivel 2): los portales y cómo se maneja el wave
 * ------------------
*/
static void GuionWave(ColaVinetas *cola)
{
    Encolar(cola, ESCENARIO_PORTALES, HABLA_NARRADOR, 6.5f,
            "Al avanzar, el cubo se dio cuenta de algo:\nel laberinto estaba lleno de portales.");
    AgregarCuadro(cola, (CuadroClave){ 0.0f, {  3.0f, 3.8f, 14.5f }, { -0.5f, 1.2f, 0.0f }, 45.0f, { -9.0f, 0.5f, 0.0f }, EXPRESION_NEUTRO });
    AgregarCuadro(cola, (CuadroClave){ 6.5f, { -2.0f, 2.8f, 12.5f }, { -0.5f, 1.4f, 0.0f }, 45.0f, { -3.5f, 0.5f, 0.0f }, EXPRESION_NEUTRO });

    Encolar(cola, ESCENARIO_PORTALES, HABLA_CUBO, 7.0f,
            "Cada uno me transforma.\nEste ya lo conozco: me convierte en nave.");
    AgregarCuadro(cola, (CuadroClave){ 0.0f, { -3.0f, 2.0f, 7.0f }, { -1.5f, 1.3f, 0.0f }, 45.0f, { -3.5f, 0.5f, 0.0f }, EXPRESION_NEUTRO });
    AgregarCuadro(cola, (CuadroClave){ 3.0f, {  0.0f, 2.0f, 6.5f }, {  0.5f, 1.4f, 0.0f }, 45.0f, {  0.0f, 1.3f, 0.0f }, EXPRESION_NEUTRO });
    AgregarCuadro(cola, (CuadroClave){ 7.0f, {  2.5f, 2.0f, 6.5f }, {  3.0f, 1.5f, 0.0f }, 45.0f, {  3.0f, 1.7f, 0.0f }, EXPRESION_NEUTRO });

    Encolar(cola, ESCENARIO_PORTALES, HABLA_CUBO, 5.0f,
            "¿Y ese de allá? Ese no lo había visto nunca.");
    AgregarCuadro(cola, (CuadroClave){ 0.0f, { 3.5f, 1.8f, 7.0f }, { 5.5f, 1.5f, 0.0f }, 45.0f, { 3.0f, 1.7f, 0.0f }, EXPRESION_NEUTRO });
    AgregarCuadro(cola, (CuadroClave){ 5.0f, { 4.5f, 1.8f, 6.0f }, { 6.0f, 1.5f, 0.0f }, 45.0f, { 4.5f, 1.5f, 0.0f }, EXPRESION_NEUTRO });

    Encolar(cola, ESCENARIO_PORTALES, HABLA_CUBO, 5.5f,
            "¡¿Qué me pasó?! ¡Ahora soy... un wave!");
    AgregarCuadro(cola, (CuadroClave){ 0.0f, {  6.0f, 2.0f, 6.0f }, {  7.0f, 1.5f, 0.0f }, 45.0f, {  4.5f, 1.5f, 0.0f }, EXPRESION_NEUTRO });
    AgregarCuadro(cola, (CuadroClave){ 2.0f, {  8.5f, 1.8f, 5.0f }, {  8.5f, 1.5f, 0.0f }, 45.0f, {  9.5f, 1.5f, 0.0f }, EXPRESION_NEUTRO });
    AgregarCuadro(cola, (CuadroClave){ 5.5f, { 10.0f, 1.6f, 3.2f }, { 10.0f, 1.5f, 0.0f }, 45.0f, { 10.0f, 1.5f, 0.0f }, EXPRESION_NEUTRO });

    Encolar(cola, ESCENARIO_WAVE, HABLA_CUBO, 6.0f,
            "A ver... un clic y cambio de dirección. ¡Eso es todo!");
    AgregarCuadro(cola, (CuadroClave){ 0.0f, { -1.0f, 3.0f,  9.5f }, { -0.5f, 2.4f, 0.0f }, 45.0f, { 0.0f, 0.0f, 0.0f }, EXPRESION_NEUTRO });
    AgregarCuadro(cola, (CuadroClave){ 6.0f, {  0.5f, 2.8f, 10.5f }, { -0.5f, 2.4f, 0.0f }, 45.0f, { 0.0f, 0.0f, 0.0f }, EXPRESION_NEUTRO });

    Encolar(cola, ESCENARIO_WAVE, HABLA_CUBO, 7.5f,
            "Mientras lo dejo presionado, subo en diagonal.\nCuando lo suelto, bajo.");
    AgregarCuadro(cola, (CuadroClave){ 0.0f, { 5.0f, 3.2f, 9.0f }, { -0.5f, 2.4f, 0.0f }, 45.0f, { 0.0f, 0.0f, 0.0f }, EXPRESION_NEUTRO });
    AgregarCuadro(cola, (CuadroClave){ 7.5f, { 3.5f, 2.8f, 9.5f }, { -0.5f, 2.4f, 0.0f }, 45.0f, { 0.0f, 0.0f, 0.0f }, EXPRESION_NEUTRO });

    Encolar(cola, ESCENARIO_WAVE, HABLA_CUBO, 4.5f,
            "Solo tengo que no chocar con nada. ¡Vamos!");
    AgregarCuadro(cola, (CuadroClave){ 0.0f, { 0.5f, 2.6f, 10.0f }, { 0.0f, 2.4f, 0.0f }, 45.0f, { 0.0f, 0.0f, 0.0f }, EXPRESION_NEUTRO });
    AgregarCuadro(cola, (CuadroClave){ 4.5f, { 0.5f, 2.5f,  7.5f }, { 0.0f, 2.4f, 0.0f }, 45.0f, { 0.0f, 0.0f, 0.0f }, EXPRESION_NEUTRO });
}

/* ------------------
 * ANIMACIÓN 3 (antes del nivel 3): el villano lanza el último reto
 * ------------------
*/
static void GuionVillano(ColaVinetas *cola)
{
    Encolar(cola, ESCENARIO_GUARIDA, HABLA_NARRADOR, 6.5f,
            "En el fondo del laberinto, alguien lo estaba esperando.");
    AgregarCuadro(cola, (CuadroClave){ 0.0f, { 4.5f, 1.6f, 10.5f }, { 0.0f, 2.4f, -3.0f }, 45.0f, { 0.0f, 0.5f, 6.5f }, EXPRESION_NEUTRO });
    AgregarCuadro(cola, (CuadroClave){ 6.5f, { 2.0f, 1.8f,  8.5f }, { 0.0f, 2.8f, -4.0f }, 45.0f, { 0.0f, 0.5f, 3.0f }, EXPRESION_NEUTRO });

    Encolar(cola, ESCENARIO_GUARIDA, HABLA_VILLANO, 6.5f,
            "Vaya, vaya... nadie había llegado tan lejos.");
    AgregarCuadro(cola, (CuadroClave){ 0.0f, { -5.5f, 2.6f, 2.0f }, { 0.0f, 3.1f, -4.5f }, 45.0f, { 0.0f, 0.5f, 3.0f }, EXPRESION_NEUTRO });
    AgregarCuadro(cola, (CuadroClave){ 2.5f, { -3.0f, 3.0f, 2.8f }, { 0.0f, 3.1f, -4.5f }, 45.0f, { 0.0f, 0.5f, 3.0f }, EXPRESION_FELIZ });
    AgregarCuadro(cola, (CuadroClave){ 6.5f, {  2.5f, 3.2f, 2.8f }, { 0.0f, 3.1f, -4.5f }, 45.0f, { 0.0f, 0.5f, 3.0f }, EXPRESION_FELIZ });

    Encolar(cola, ESCENARIO_GUARIDA, HABLA_VILLANO, 7.5f,
            "Yo soy el programa que abriste.\nEste laberinto es mío... y ahora tú también.");
    AgregarCuadro(cola, (CuadroClave){ 0.0f, { 1.2f, 2.6f, 2.0f }, { 0.0f, 3.1f, -4.5f }, 45.0f, { 0.0f, 0.5f, 4.5f }, EXPRESION_NEUTRO });
    AgregarCuadro(cola, (CuadroClave){ 3.0f, { 0.6f, 2.7f, 1.8f }, { 0.0f, 3.1f, -4.5f }, 45.0f, { 0.0f, 0.5f, 4.5f }, EXPRESION_ENOJADO });
    AgregarCuadro(cola, (CuadroClave){ 7.5f, { 0.0f, 2.9f, 1.2f }, { 0.0f, 3.2f, -4.5f }, 45.0f, { 0.0f, 0.5f, 4.5f }, EXPRESION_ENOJADO });

    Encolar(cola, ESCENARIO_GUARIDA, HABLA_CUBO, 4.5f,
            "¡Déjame salir de aquí!");
    AgregarCuadro(cola, (CuadroClave){ 0.0f, { 2.6f, 1.2f, 8.0f }, { 0.2f, 1.6f, 0.0f }, 48.0f, { 0.0f, 0.5f, 3.0f }, EXPRESION_ENOJADO });
    AgregarCuadro(cola, (CuadroClave){ 4.5f, { 2.0f, 1.0f, 7.4f }, { 0.2f, 1.5f, 0.0f }, 46.0f, { 0.0f, 0.5f, 3.0f }, EXPRESION_ENOJADO });

    Encolar(cola, ESCENARIO_GUARIDA, HABLA_VILLANO, 6.5f,
            "Ay, pobrecito... ¿extrañas tus ventanas y tu música?");
    AgregarCuadro(cola, (CuadroClave){ 0.0f, { 4.0f, 3.4f, 1.4f }, { 0.0f, 3.1f, -4.5f }, 45.0f, { 0.0f, 0.5f, 3.0f }, EXPRESION_NEUTRO });
    AgregarCuadro(cola, (CuadroClave){ 2.0f, { 3.4f, 3.3f, 1.4f }, { 0.0f, 3.1f, -4.5f }, 45.0f, { 0.0f, 0.5f, 3.0f }, EXPRESION_TRISTE });
    AgregarCuadro(cola, (CuadroClave){ 6.5f, { 2.4f, 3.0f, 1.4f }, { 0.0f, 3.1f, -4.5f }, 42.0f, { 0.0f, 0.5f, 3.0f }, EXPRESION_TRISTE });

    Encolar(cola, ESCENARIO_GUARIDA, HABLA_VILLANO, 8.0f,
            "Te propongo un reto: supera mi último nivel.\nSi lo logras, serás libre.");
    AgregarCuadro(cola, (CuadroClave){ 0.0f, { 0.0f, 1.2f, 8.0f }, { 0.0f, 2.8f, -4.5f }, 45.0f, { 0.0f, 0.5f, 3.0f }, EXPRESION_TRISTE });
    AgregarCuadro(cola, (CuadroClave){ 3.0f, { 0.0f, 1.4f, 5.6f }, { 0.0f, 3.0f, -4.5f }, 45.0f, { 0.0f, 0.5f, 1.8f }, EXPRESION_ENOJADO });
    AgregarCuadro(cola, (CuadroClave){ 8.0f, { 0.0f, 2.8f, 0.6f }, { 0.0f, 3.1f, -4.5f }, 45.0f, { 0.0f, 0.5f, 1.8f }, EXPRESION_FELIZ });

    Encolar(cola, ESCENARIO_GUARIDA, HABLA_CUBO, 5.0f,
            "Acepto. Voy a salir de aquí.");
    AgregarCuadro(cola, (CuadroClave){ 0.0f, { -2.6f, 1.2f, 8.0f }, { -0.2f, 1.6f, 0.0f }, 48.0f, { 0.0f, 0.5f, 3.0f }, EXPRESION_FELIZ });
    AgregarCuadro(cola, (CuadroClave){ 5.0f, { -1.8f, 1.0f, 7.0f }, { -0.2f, 1.4f, 0.0f }, 46.0f, { 0.0f, 0.5f, 3.0f }, EXPRESION_FELIZ });
}

bool Guion_Cargar(ColaVinetas *cola, int numeroNivel)
{
    Guion_Vaciar(cola);
    switch (numeroNivel) {
    case 1:  GuionCuriosidad(cola); break;
    case 2:  GuionWave(cola);       break;
    case 3:  GuionVillano(cola);    break;
    default: break;
    }
    return cola->cantidad > 0;
}
