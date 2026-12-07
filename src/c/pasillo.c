#include "pasillo.h"
#include <math.h>

/* ------------------
 * Y del mundo donde se "estaciona" el techo cuando no hay pasillo:
 * muy arriba del suelo, fuera de la pantalla.
 * ------------------
*/
static float TechoRetirado(float pisoY)
{
    return pisoY - (float)(ALTURA_PASILLO + PASILLO_MARGEN_SALIDA) * CASILLA;
}

/* ------------------
 * Acerca "valor" a "objetivo" sin pasarse, a lo más "paso" pixeles.
 * ------------------
*/
static float Acercar(float valor, float objetivo, float paso)
{
    if (valor < objetivo) return fminf(valor + paso, objetivo);
    return fmaxf(valor - paso, objetivo);
}

int Pasillo_PisoDePortal(const ObjetoNivel *portal)
{
    if (Objetos_VehiculoDePortal(portal) != VEHICULO_NAVE &&
        Objetos_VehiculoDePortal(portal) != VEHICULO_WAVE)
        return 0;

    int ancho, alto;
    Objetos_TamanioCasillas(portal->tipo, &ancho, &alto);

    /* Centro del portal en casillas, menos la mitad del pasillo; el +0.5
     * redondea hacia la casilla más cercana en vez de truncar. */
    float centro = (float)portal->py + (float)alto * 0.5f;
    int piso = (int)floorf(centro - (float)ALTURA_PASILLO * 0.5f + 0.5f);

    int maximo = ALTURA_MAXIMA - ALTURA_PASILLO;
    if (piso < 0)      piso = 0;
    if (piso > maximo) piso = maximo;
    return piso;
}

/* ------------------
 * PLANO (editor)
 * ------------------
*/
static float CentroX(const ObjetoNivel *portal)
{
    Rectangle r = Objetos_Rect(portal);
    return r.x + r.width * 0.5f;
}

void Pasillo_ConstruirPlano(const struct nodo *lista, PlanoPasillos *plano)
{
    const ObjetoNivel *portales[PASILLO_MAX_TRAMOS];
    int cantidad = 0;

    /* 1) Reunir los portales en el orden de la lista y ordenarlos por x
     *    (inserción estable: a igual x se conserva el orden de la lista). */
    for (const struct nodo *aux = lista; aux && cantidad < PASILLO_MAX_TRAMOS - 1; aux = aux->link) {
        if (!Objetos_EsPortal(&aux->dato)) continue;

        int i = cantidad++;
        while (i > 0 && CentroX(portales[i - 1]) > CentroX(&aux->dato)) {
            portales[i] = portales[i - 1];
            i--;
        }
        portales[i] = &aux->dato;
    }

    /* 2) El primer tramo es siempre el cubo sobre el suelo base */
    plano->cantidad = 0;
    plano->tramos[plano->cantidad++] = (TramoPasillo){ -1.0e9f, VEHICULO_CUBO, 0, false };

    /* 3) Un tramo por portal */
    for (int i = 0; i < cantidad; i++) {
        TipoVehiculo vehiculo = Objetos_VehiculoDePortal(portales[i]);
        plano->tramos[plano->cantidad++] = (TramoPasillo){
            CentroX(portales[i]),
            vehiculo,
            Pasillo_PisoDePortal(portales[i]),
            vehiculo != VEHICULO_CUBO
        };
    }
}

const TramoPasillo *Pasillo_TramoEnX(const PlanoPasillos *plano, float x)
{
    const TramoPasillo *tramo = &plano->tramos[0];
    for (int i = 1; i < plano->cantidad; i++) {
        if (plano->tramos[i].xInicio <= x) tramo = &plano->tramos[i];
        else break;
    }
    return tramo;
}

/* ------------------
 * ESTADO VIVO (juego)
 * ------------------
*/
void Pasillo_Reiniciar(EstadoPasillo *pasillo)
{
    pasillo->pisoY = pasillo->pisoObjetivoY = 0.0f;
    pasillo->techoY = pasillo->techoObjetivoY = TechoRetirado(0.0f);
    pasillo->hayTecho = false;
}

void Pasillo_AplicarPortal(EstadoPasillo *pasillo, const ObjetoNivel *portal)
{
    TipoVehiculo vehiculo = Objetos_VehiculoDePortal(portal);
    if (vehiculo == VEHICULO_NINGUNO) return;

    if (vehiculo == VEHICULO_CUBO) {
        pasillo->pisoObjetivoY  = 0.0f;
        pasillo->techoObjetivoY = TechoRetirado(0.0f);
        pasillo->hayTecho = false;
        return;
    }

    pasillo->pisoObjetivoY  = -(float)Pasillo_PisoDePortal(portal) * CASILLA;
    pasillo->techoObjetivoY = pasillo->pisoObjetivoY - (float)ALTURA_PASILLO * CASILLA;

    /* Si el techo estaba retirado, entra deslizándose desde arriba de la pantalla */
    if (!pasillo->hayTecho)
        pasillo->techoY = fminf(pasillo->techoY, pasillo->techoObjetivoY - (float)PASILLO_MARGEN_SALIDA * CASILLA);

    pasillo->hayTecho = true;
}

void Pasillo_Actualizar(EstadoPasillo *pasillo, float tiempoTranscurrido)
{
    float paso = VELOCIDAD_PASILLO * tiempoTranscurrido;
    pasillo->pisoY  = Acercar(pasillo->pisoY,  pasillo->pisoObjetivoY,  paso);
    pasillo->techoY = Acercar(pasillo->techoY, pasillo->techoObjetivoY, paso);
}

LimitesPasillo Pasillo_Limites(const EstadoPasillo *pasillo)
{
    return (LimitesPasillo){ pasillo->pisoY, pasillo->techoY, pasillo->hayTecho };
}