#ifndef ILUMINACION_H
#define ILUMINACION_H

#include "raylib.h"
#include <stdbool.h>

/* ------------------
 * ILUMINACIÓN DE LAS ANIMACIONES 
 * ------------------
*/

/* ------------------
 * Cada tipo de superficie responde distinto a la luz (ver MATERIALES en el .c)
 * ------------------
*/
typedef enum {
    MATERIAL_ENTORNO,    /* piso, muros, pinchos: casi sin brillo        */
    MATERIAL_HEROE,      /* cubo, nave y wave: plástico brillante        */
    MATERIAL_PIEL,       /* rostro del villano: brillo suave             */
    MATERIAL_PANTALLA,   /* ventanas, portales y ojos: tienen luz propia */

    MATERIAL_CANTIDAD
} TipoMaterial;

/* ------------------
 * Luces de una toma
 * ------------------
*/
typedef struct {
    Color   ambiente;
    Vector3 direccionSol;     /* hacia dónde viaja la luz */
    Color   colorSol;
    Vector3 posicionFoco;
    Color   colorFoco;
    float   intensidadFoco;
} LucesEscena;

/* ------------------
 * Ciclo de vida: Iluminacion_Iniciar después de InitWindow,
 * Iluminacion_Liberar antes de CloseWindow.
 * ------------------
*/
void Iluminacion_Iniciar(void);
void Iluminacion_Liberar(void);

/* ------------------
 * Manda las luces y la cámara al shader. Una vez por frame, dentro de BeginMode3D.
 * ------------------
*/
void Iluminacion_ColocarLuces(const LucesEscena *luces, Vector3 posicionCamara);

/* ------------------
 * Dibuja una malla iluminada en el lugar que marque la pila de matrices
 * ------------------
*/
void Iluminacion_DibujarMalla(Mesh malla, Texture2D textura, Color tinte, TipoMaterial tipo,
                              Vector2 repeticion, Vector2 desplazamiento);

#endif
