#include "iluminacion.h"
#include "raymath.h"
#include "rlgl.h"

/* ------------------
 * Propiedades de un material, igual que en glMaterial
 * ------------------
*/
typedef struct {
    float ambiental;
    float difusa;
    float especular;
    float brillo;      /* exponente: más alto = reflejo más pequeño */
    float emision;     /* luz propia */
} PropiedadesMaterial;

/* ------------------
 * Una fila por TipoMaterial
 * ------------------
*/
static const PropiedadesMaterial MATERIALES[MATERIAL_CANTIDAD] = {
    /*                      ambiental  difusa  especular  brillo  emisión */
    [MATERIAL_ENTORNO]  = { 1.00f,     0.80f,  0.08f,      6.0f,  0.00f },
    [MATERIAL_HEROE]    = { 1.00f,     0.90f,  0.45f,     32.0f,  0.35f },
    [MATERIAL_PIEL]     = { 0.70f,     1.00f,  0.45f,     18.0f,  0.00f },
    [MATERIAL_PANTALLA] = { 0.40f,     0.25f,  0.20f,     30.0f,  0.80f },
};

/* ------------------
 * SHADER. Los nombres en inglés (vertexPosition, mvp, matModel, colDiffuse...)
 * son los que raylib busca y llena por su cuenta: no se pueden traducir.
 * ------------------
*/
static const char *const CODIGO_VERTICES =
    "#version 330\n"
    "in vec3 vertexPosition;\n"
    "in vec2 vertexTexCoord;\n"
    "in vec3 vertexNormal;\n"
    "in vec4 vertexColor;\n"
    "uniform mat4 mvp;\n"
    "uniform mat4 matModel;\n"
    "uniform mat4 matNormal;\n"
    "out vec3 posicionMundo;\n"
    "out vec2 coordenadaTextura;\n"
    "out vec3 normalMundo;\n"
    "out vec4 colorVertice;\n"
    "void main() {\n"
    "    posicionMundo = vec3(matModel*vec4(vertexPosition, 1.0));\n"
    "    coordenadaTextura = vertexTexCoord;\n"
    "    colorVertice = vertexColor;\n"      /* blanco si la malla no trae colores */
    "    normalMundo = vec3(matNormal*vec4(vertexNormal, 0.0));\n"
    "    gl_Position = mvp*vec4(vertexPosition, 1.0);\n"
    "}\n";

static const char *const CODIGO_PIXELES =
    "#version 330\n"
    "in vec3 posicionMundo;\n"
    "in vec2 coordenadaTextura;\n"
    "in vec3 normalMundo;\n"
    "in vec4 colorVertice;\n"
    "uniform sampler2D texture0;\n"
    "uniform vec4 colDiffuse;\n"
    "uniform vec3 posicionCamara;\n"
    "uniform vec3 colorAmbiente;\n"
    "uniform vec3 direccionSol;\n"
    "uniform vec3 colorSol;\n"
    "uniform vec3 posicionFoco;\n"
    "uniform vec3 colorFoco;\n"
    "uniform vec4 material;\n"            /* ambiental, difusa, especular, brillo */
    "uniform float emision;\n"
    "uniform vec4 ajusteTextura;\n"       /* repetición (xy) y desplazamiento (zw) */
    "out vec4 colorFinal;\n"
    "vec3 phong(vec3 normal, vec3 haciaLuz, vec3 haciaCamara, vec3 color) {\n"
    "    float difuso = max(dot(normal, haciaLuz), 0.0);\n"
    "    float reflejo = 0.0;\n"
    "    if (difuso > 0.0) reflejo = pow(max(dot(haciaCamara, reflect(-haciaLuz, normal)), 0.0), material.w);\n"
    "    return color*(difuso*material.y + reflejo*material.z);\n"
    "}\n"
    "void main() {\n"
    "    vec4 base = texture(texture0, coordenadaTextura*ajusteTextura.xy + ajusteTextura.zw)*colDiffuse*colorVertice;\n"
    "    if (base.a < 0.5) discard;\n"    /* recorta lo transparente de los PNG */
    "    vec3 normal = normalize(normalMundo);\n"
    "    if (!gl_FrontFacing) normal = -normal;\n"
    "    vec3 haciaCamara = normalize(posicionCamara - posicionMundo);\n"
    "    vec3 haciaFoco = posicionFoco - posicionMundo;\n"
    "    float distancia = length(haciaFoco);\n"
    "    float atenuacion = 1.0/(1.0 + 0.06*distancia*distancia);\n"
    "    vec3 luz = colorAmbiente*material.x + vec3(emision);\n"
    "    luz += phong(normal, normalize(-direccionSol), haciaCamara, colorSol);\n"
    "    luz += phong(normal, haciaFoco/max(distancia, 0.001), haciaCamara, colorFoco)*atenuacion;\n"
    "    colorFinal = vec4(base.rgb*luz, 1.0);\n"
    "}\n";

/* ------------------
 * Variables del shader que se llenan desde C
 * ------------------
*/
typedef struct {
    int posicionCamara, colorAmbiente;
    int direccionSol, colorSol;
    int posicionFoco, colorFoco;
    int material, emision, ajusteTextura;
} UbicacionesShader;

static Shader shaderLuz;
static Material materialBase;
static UbicacionesShader ubicaciones;

void Iluminacion_Iniciar(void)
{
    shaderLuz = LoadShaderFromMemory(CODIGO_VERTICES, CODIGO_PIXELES);

    ubicaciones.posicionCamara = GetShaderLocation(shaderLuz, "posicionCamara");
    ubicaciones.colorAmbiente  = GetShaderLocation(shaderLuz, "colorAmbiente");
    ubicaciones.direccionSol   = GetShaderLocation(shaderLuz, "direccionSol");
    ubicaciones.colorSol       = GetShaderLocation(shaderLuz, "colorSol");
    ubicaciones.posicionFoco   = GetShaderLocation(shaderLuz, "posicionFoco");
    ubicaciones.colorFoco      = GetShaderLocation(shaderLuz, "colorFoco");
    ubicaciones.material       = GetShaderLocation(shaderLuz, "material");
    ubicaciones.emision        = GetShaderLocation(shaderLuz, "emision");
    ubicaciones.ajusteTextura  = GetShaderLocation(shaderLuz, "ajusteTextura");

    materialBase = LoadMaterialDefault();
    materialBase.shader = shaderLuz;
}

void Iluminacion_Liberar(void)
{
    /* La textura es de quien la cargó: se quita para que UnloadMaterial no la borre */
    materialBase.maps[MATERIAL_MAP_DIFFUSE].texture.id = rlGetTextureIdDefault();
    UnloadMaterial(materialBase);   /* también descarga el shader */
}

/* ------------------
 * Color (0..255) a vector (0..1) multiplicado por una intensidad
 * ------------------
*/
static Vector3 ColorAVector(Color color, float intensidad)
{
    return (Vector3){ color.r / 255.0f * intensidad, color.g / 255.0f * intensidad, color.b / 255.0f * intensidad };
}

void Iluminacion_ColocarLuces(const LucesEscena *luces, Vector3 posicionCamara)
{
    const Vector3 ambiente = ColorAVector(luces->ambiente, 1.0f);
    const Vector3 sol      = ColorAVector(luces->colorSol, 1.0f);
    const Vector3 foco     = ColorAVector(luces->colorFoco, luces->intensidadFoco);

    SetShaderValue(shaderLuz, ubicaciones.posicionCamara, &posicionCamara,      SHADER_UNIFORM_VEC3);
    SetShaderValue(shaderLuz, ubicaciones.colorAmbiente,  &ambiente,            SHADER_UNIFORM_VEC3);
    SetShaderValue(shaderLuz, ubicaciones.direccionSol,   &luces->direccionSol, SHADER_UNIFORM_VEC3);
    SetShaderValue(shaderLuz, ubicaciones.colorSol,       &sol,                 SHADER_UNIFORM_VEC3);
    SetShaderValue(shaderLuz, ubicaciones.posicionFoco,   &luces->posicionFoco, SHADER_UNIFORM_VEC3);
    SetShaderValue(shaderLuz, ubicaciones.colorFoco,      &foco,                SHADER_UNIFORM_VEC3);
}

void Iluminacion_DibujarMalla(Mesh malla, Texture2D textura, Color tinte, TipoMaterial tipo,
                              Vector2 repeticion, Vector2 desplazamiento)
{
    const PropiedadesMaterial *propiedades = &MATERIALES[tipo];
    const Vector4 valores = { propiedades->ambiental, propiedades->difusa, propiedades->especular, propiedades->brillo };
    const Vector4 ajuste  = { repeticion.x, repeticion.y, desplazamiento.x, desplazamiento.y };

    SetShaderValue(shaderLuz, ubicaciones.material,      &valores,              SHADER_UNIFORM_VEC4);
    SetShaderValue(shaderLuz, ubicaciones.emision,       &propiedades->emision, SHADER_UNIFORM_FLOAT);
    SetShaderValue(shaderLuz, ubicaciones.ajusteTextura, &ajuste,               SHADER_UNIFORM_VEC4);

    if (textura.id == 0) {   /* color liso: la textura blanca de raylib */
        textura = (Texture2D){ 0 };
        textura.id = rlGetTextureIdDefault();
        textura.width = textura.height = textura.mipmaps = 1;
        textura.format = PIXELFORMAT_UNCOMPRESSED_R8G8B8A8;
    }
    materialBase.maps[MATERIAL_MAP_DIFFUSE].texture = textura;
    materialBase.maps[MATERIAL_MAP_DIFFUSE].color = tinte;

    DrawMesh(malla, materialBase, MatrixIdentity());   /* DrawMesh le suma la pila de matrices */
}
