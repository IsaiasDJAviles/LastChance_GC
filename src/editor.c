#include "editor.h"
#include "config.h"
#include "objects.h"
#include "render.h"
#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

/* Acciones que pueden disparar los botones y los atajos de teclado. */
enum {
    ACT_NONE = 0,
    ACT_UNDO, ACT_REDO, ACT_CLEAR, ACT_GRID, ACT_SAVE,
    ACT_PLAY, ACT_ZOOM_IN, ACT_ZOOM_OUT,
    ACT_MODE_BUILD, ACT_MODE_EDIT, ACT_MODE_DELETE, ACT_MODE_VIEW,
    ACT_SWIPE, ACT_BRUSH_ROTATE,
    ACT_MOVE_LEFT, ACT_MOVE_RIGHT, ACT_MOVE_UP, ACT_MOVE_DOWN,
    ACT_ROT_CW, ACT_ROT_CCW, ACT_DUPLICATE, ACT_DELETE_SEL, ACT_DESELECT,
    ACT_PICK_BASE = 100 /* ACT_PICK_BASE + tipo de objeto */
};

static const char *MODE_NAMES[MODE_COUNT] = { "CONSTRUIR", "EDITAR", "BORRAR", "VER" };

/* ========================================================================= */
/* Utilidades                                                                 */
/* ========================================================================= */
static float Clampf(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }

static bool CtrlDown(void)
{
    return IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL) ||
           IsKeyDown(KEY_LEFT_SUPER)   || IsKeyDown(KEY_RIGHT_SUPER);
}

static bool ShiftDown(void) { return IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT); }

static void Toast(Editor *e, const char *msg)
{
    snprintf(e->toast, sizeof e->toast, "%s", msg);
    e->toastTime = 2.2f;
}

/* Guarda el estado actual en el historial antes de un cambio puntual. */
static void Commit(Editor *e)
{
    History_Record(&e->history, e->level);
    e->dirty = true;
}

/* Igual, pero un trazo (arrastrar) entero cuenta como un solo paso. */
static void CommitStroke(Editor *e)
{
    if (!e->strokeRecorded) {
        Commit(e);
        e->strokeRecorded = true;
    }
}

/* ========================================================================= */
/* Selección                                                                  */
/* ========================================================================= */
static int SelectedIndex(const Editor *e)
{
    return e->hasSelection ? Level_FindAt(e->level, e->selGx, e->selGy) : -1;
}

static void Select(Editor *e, int gx, int gy)
{
    e->hasSelection = true;
    e->selGx = gx;
    e->selGy = gy;
}

static void Deselect(Editor *e) { e->hasSelection = false; }

static void ValidateSelection(Editor *e)
{
    if (e->hasSelection && SelectedIndex(e) < 0) e->hasSelection = false;
}

static void MoveSelection(Editor *e, int dx, int dy)
{
    int idx = SelectedIndex(e);
    if (idx < 0) return;
    int ngx = e->selGx + dx, ngy = e->selGy + dy;
    if (!Level_CellValid(ngx, ngy) || Level_FindAt(e->level, ngx, ngy) >= 0) return;

    Commit(e);
    e->level->objects[idx].gx = ngx;
    e->level->objects[idx].gy = ngy;
    Select(e, ngx, ngy);
}

static void RotateSelection(Editor *e, int dir)
{
    int idx = SelectedIndex(e);
    if (idx < 0) return;
    Commit(e);
    LevelObject *o = &e->level->objects[idx];
    o->rot = (o->rot + dir + 4) & 3;
}

static void DuplicateSelection(Editor *e)
{
    int idx = SelectedIndex(e);
    if (idx < 0) return;
    LevelObject copy = e->level->objects[idx];
    for (int gx = copy.gx + 1; gx < copy.gx + 200; gx++) {
        if (Level_CellValid(gx, copy.gy) && Level_FindAt(e->level, gx, copy.gy) < 0) {
            Commit(e);
            copy.gx = gx;
            if (Level_Add(e->level, copy)) {
                Select(e, copy.gx, copy.gy);
                Toast(e, "Objeto duplicado");
            } else {
                Toast(e, "Limite de objetos alcanzado");
            }
            return;
        }
    }
}

static void DeleteSelection(Editor *e)
{
    int idx = SelectedIndex(e);
    if (idx < 0) return;
    Commit(e);
    Level_RemoveAt(e->level, idx);
    Deselect(e);
}

/* ========================================================================= */
/* Cámara                                                                     */
/* ========================================================================= */
static void UpdateCameraOffset(Editor *e)
{
    e->cam.offset = (Vector2){ e->viewport.width * 0.5f, e->viewport.height * 0.5f };
}

static void ClampCamera(Editor *e)
{
    float halfW = e->viewport.width  / (2.0f * e->cam.zoom);
    float halfH = e->viewport.height / (2.0f * e->cam.zoom);

    float minX = -4.0f * TILE + halfW;
    float maxX = LEVEL_MAX_COLS * TILE;
    e->cam.target.x = Clampf(e->cam.target.x, minX, maxX);

    float minY = -(LEVEL_MAX_ROWS + 2) * TILE + halfH;
    float maxY = 3.0f * TILE - halfH;        /* no bajar más de 3 casillas bajo el suelo */
    if (maxY < minY) maxY = minY;
    e->cam.target.y = Clampf(e->cam.target.y, minY, maxY);
}

static void ZoomAt(Editor *e, Vector2 screenPt, float factor)
{
    Vector2 before = GetScreenToWorld2D(screenPt, e->cam);
    e->cam.zoom = Clampf(e->cam.zoom * factor, EDITOR_ZOOM_MIN, EDITOR_ZOOM_MAX);
    Vector2 after = GetScreenToWorld2D(screenPt, e->cam);
    e->cam.target.x += before.x - after.x;
    e->cam.target.y += before.y - after.y;
    ClampCamera(e);
}

static void ResetCamera(Editor *e)
{
    e->cam.zoom = 1.0f;
    e->cam.rotation = 0.0f;
    UpdateCameraOffset(e);
    e->cam.target.x = e->cam.offset.x - 2.0f * TILE;      /* borde izq. en x = -2 casillas */
    e->cam.target.y = -e->viewport.height * 0.30f;        /* suelo al 80% del viewport     */
    ClampCamera(e);
}

static Vector2 ViewportCenter(const Editor *e)
{
    return (Vector2){ e->viewport.x + e->viewport.width * 0.5f, e->viewport.y + e->viewport.height * 0.5f };
}

/* ========================================================================= */
/* Layout de la interfaz (se reconstruye cada frame: tamaño de ventana,      */
/* modo y estados habilitados siempre están al día)                           */
/* ========================================================================= */
static void AddButton(Editor *e, UiButton b)
{
    if (e->buttonCount < EDITOR_MAX_BUTTONS) e->buttons[e->buttonCount++] = b;
}

static UiButton MakeRound(float cx, float cy, float r, UiIcon icon, int action, Color color, bool enabled)
{
    UiButton b = { 0 };
    b.rect = (Rectangle){ cx - r, cy - r, 2 * r, 2 * r };
    b.shape = UI_SHAPE_ROUND;
    b.icon = icon;
    b.action = action;
    b.color = color;
    b.enabled = enabled;
    return b;
}

static UiButton MakeRect(Rectangle r, UiShape shape, const char *label, UiIcon icon,
                         int action, Color color, bool enabled, bool active)
{
    UiButton b = { 0 };
    b.rect = r;
    b.shape = shape;
    b.label = label;
    b.icon = icon;
    b.action = action;
    b.color = color;
    b.enabled = enabled;
    b.active = active;
    return b;
}

static void BuildLayout(Editor *e)
{
    const float W = (float)GetScreenWidth(), H = (float)GetScreenHeight();
    const float ph = EDITOR_PANEL_H;
    const bool hasSel = SelectedIndex(e) >= 0;

    e->buttonCount = 0;
    e->panel    = (Rectangle){ 0, H - ph, W, ph };
    e->viewport = (Rectangle){ 0, 0, W, H - ph };

    /* --- Barra superior ------------------------------------------------- */
    AddButton(e, MakeRound(52,  50, 34, ICON_UNDO,  ACT_UNDO,  COL_BTN_GREEN, History_CanUndo(&e->history)));
    AddButton(e, MakeRound(132, 50, 34, ICON_REDO,  ACT_REDO,  COL_BTN_GREEN, History_CanRedo(&e->history)));
    AddButton(e, MakeRound(226, 50, 34, ICON_TRASH, ACT_CLEAR, COL_BTN_SLATE, e->level->count > 0));
    AddButton(e, MakeRound(W - 132, 50, 34, ICON_GRID, ACT_GRID, e->showGrid ? COL_BTN_GREEN : COL_BTN_GRAY, true));
    AddButton(e, MakeRound(W - 52,  50, 34, ICON_SAVE, ACT_SAVE, COL_BTN_GREEN, true));

    /* --- Columna izquierda: jugar y zoom -------------------------------- */
    AddButton(e, MakeRound(62, 178, 48, ICON_PLAY,     ACT_PLAY,     COL_BTN_GREEN, true));
    AddButton(e, MakeRound(62, 282, 32, ICON_ZOOM_IN,  ACT_ZOOM_IN,  COL_BTN_GREEN, e->cam.zoom < EDITOR_ZOOM_MAX - 0.001f));
    AddButton(e, MakeRound(62, 354, 32, ICON_ZOOM_OUT, ACT_ZOOM_OUT, COL_BTN_GREEN, e->cam.zoom > EDITOR_ZOOM_MIN + 0.001f));

    /* --- Panel inferior: modos (izquierda) ------------------------------ */
    const float bw = 128, bh = 74, gap = 10, margin = 14, slot = 74;
    const float py = e->panel.y + (ph - (2 * bh + gap)) * 0.5f;

    for (int i = 0; i < MODE_COUNT; i++) {
        Rectangle r = { margin + (i % 2) * (bw + gap), py + (i / 2) * (bh + gap), bw, bh };
        bool on = (int)e->mode == i;
        AddButton(e, MakeRect(r, UI_SHAPE_RECT, MODE_NAMES[i], ICON_NONE, ACT_MODE_BUILD + i,
                              on ? COL_BTN_CYAN : COL_BTN_GRAY, true, on));
    }

    /* --- Panel inferior: opciones (derecha) ----------------------------- */
    const float rx = W - margin - (2 * bw + gap);
    Rectangle R[4];
    for (int i = 0; i < 4; i++) {
        R[i] = (Rectangle){ rx + (i % 2) * (bw + gap), py + (i / 2) * (bh + gap), bw, bh };
    }
    if (e->mode == MODE_BUILD) {
        AddButton(e, MakeRect(R[0], UI_SHAPE_RECT, "SWIPE", ICON_NONE, ACT_SWIPE,
                              e->swipe ? COL_BTN_GREEN : COL_BTN_GRAY, true, e->swipe));
        AddButton(e, MakeRect(R[1], UI_SHAPE_RECT, "ROTAR", ICON_ROTATE_CW, ACT_BRUSH_ROTATE,
                              COL_BTN_GREEN, true, false));
    } else if (e->mode == MODE_EDIT) {
        AddButton(e, MakeRect(R[0], UI_SHAPE_RECT, "GIRAR IZQ", ICON_ROTATE_CCW, ACT_ROT_CCW, COL_BTN_GREEN,  hasSel, false));
        AddButton(e, MakeRect(R[1], UI_SHAPE_RECT, "GIRAR DER", ICON_ROTATE_CW,  ACT_ROT_CW,  COL_BTN_GREEN,  hasSel, false));
        AddButton(e, MakeRect(R[2], UI_SHAPE_RECT, "DUPLICAR",  ICON_NONE,       ACT_DUPLICATE,  COL_BTN_PURPLE, hasSel, false));
        AddButton(e, MakeRect(R[3], UI_SHAPE_RECT, "ELIMINAR",  ICON_TRASH,      ACT_DELETE_SEL, COL_BTN_RED,    hasSel, false));
    }

    /* --- Panel inferior: zona central ----------------------------------- */
    const float cx0 = margin + 2 * bw + gap + 30;
    const float cx1 = rx - 30;
    const float cw = cx1 - cx0;
    e->centerArea = (Rectangle){ cx0, py, cw, 2 * bh + gap };

    if (e->mode == MODE_BUILD) {
        /* Paleta: por ahora solo el pincho; las casillas vacías muestran
         * dónde irán los siguientes objetos. */
        int cols = (int)((cw + gap) / (slot + gap));
        if (cols > 6) cols = 6;
        if (cols < 1) cols = 1;
        float total = cols * slot + (cols - 1) * gap;
        float sx = cx0 + (cw - total) * 0.5f;

        for (int row = 0; row < 2; row++) {
            for (int col = 0; col < cols; col++) {
                int type = row * cols + col;
                bool valid = Object_TypeValid(type);
                Rectangle r = { sx + col * (slot + gap), py + row * (slot + gap), slot, slot };
                AddButton(e, MakeRect(r, UI_SHAPE_SLOT, NULL, ICON_NONE,
                                      valid ? ACT_PICK_BASE + type : ACT_NONE,
                                      valid ? COL_SLOT : COL_SLOT_EMPTY,
                                      valid, valid && e->brushType == type));
            }
        }
        /* Pestaña de categoría (como las de GD) */
        Rectangle tab = { sx, e->panel.y - 46, 88, 50 };
        AddButton(e, MakeRect(tab, UI_SHAPE_SLOT, NULL, ICON_NONE, ACT_PICK_BASE + OBJ_SPIKE,
                              (Color){ 44, 50, 70, 255 }, true, true));
    } else if (e->mode == MODE_EDIT) {
        const UiIcon icons[4] = { ICON_ARROW_LEFT, ICON_ARROW_UP, ICON_ARROW_DOWN, ICON_ARROW_RIGHT };
        const int acts[4] = { ACT_MOVE_LEFT, ACT_MOVE_UP, ACT_MOVE_DOWN, ACT_MOVE_RIGHT };
        float total = 4 * slot + 3 * gap;
        float sx = cx0 + (cw - total) * 0.5f;
        for (int i = 0; i < 4; i++) {
            Rectangle r = { sx + i * (slot + gap), py, slot, slot };
            AddButton(e, MakeRect(r, UI_SHAPE_SLOT, NULL, icons[i], acts[i], COL_SLOT, hasSel, false));
        }
        Rectangle r2 = { sx, py + slot + gap, total, slot };
        AddButton(e, MakeRect(r2, UI_SHAPE_RECT, "DESELECCIONAR", ICON_NONE, ACT_DESELECT, COL_BTN_TEAL, hasSel, false));
    }
}

static int FindHoveredButton(const Editor *e, Vector2 m)
{
    for (int i = e->buttonCount - 1; i >= 0; i--) {
        if (UI_ButtonContains(&e->buttons[i], m)) return i;
    }
    return -1;
}

static void RefreshUi(Editor *e)
{
    BuildLayout(e);
    UpdateCameraOffset(e);
    e->hoveredButton = FindHoveredButton(e, GetMousePosition());
}

/* ========================================================================= */
/* Acciones                                                                   */
/* ========================================================================= */
static void SetMode(Editor *e, EditorMode m)
{
    if (m != MODE_EDIT) Deselect(e);
    e->mode = m;
    e->strokeActive = false;
}

bool Editor_Save(Editor *e)
{
    if (Level_Save(e->level, LEVEL_FILE)) {
        e->dirty = false;
        Toast(e, "Nivel guardado en " LEVEL_FILE);
        return true;
    }
    Toast(e, "Error: no se pudo guardar el nivel");
    return false;
}

static void DoAction(Editor *e, int action)
{
    switch (action) {
    case ACT_UNDO:
        if (History_Undo(&e->history, e->level)) { e->dirty = true; ValidateSelection(e); }
        break;
    case ACT_REDO:
        if (History_Redo(&e->history, e->level)) { e->dirty = true; ValidateSelection(e); }
        break;
    case ACT_CLEAR:
        if (e->level->count > 0) {
            Commit(e);
            Level_Clear(e->level);
            Deselect(e);
            Toast(e, "Nivel vaciado (Ctrl+Z para deshacer)");
        }
        break;
    case ACT_GRID:       e->showGrid = !e->showGrid; break;
    case ACT_SAVE:       Editor_Save(e); break;
    case ACT_PLAY:       e->playRequested = true; e->strokeActive = false; break;
    case ACT_ZOOM_IN:    ZoomAt(e, ViewportCenter(e), 1.25f); break;
    case ACT_ZOOM_OUT:   ZoomAt(e, ViewportCenter(e), 1.0f / 1.25f); break;
    case ACT_MODE_BUILD: SetMode(e, MODE_BUILD); break;
    case ACT_MODE_EDIT:  SetMode(e, MODE_EDIT); break;
    case ACT_MODE_DELETE:SetMode(e, MODE_DELETE); break;
    case ACT_MODE_VIEW:  SetMode(e, MODE_VIEW); break;
    case ACT_SWIPE:      e->swipe = !e->swipe; break;
    case ACT_BRUSH_ROTATE: e->brushRot = (e->brushRot + 1) & 3; break;
    case ACT_MOVE_LEFT:  MoveSelection(e, -1, 0); break;
    case ACT_MOVE_RIGHT: MoveSelection(e,  1, 0); break;
    case ACT_MOVE_UP:    MoveSelection(e,  0, 1); break;
    case ACT_MOVE_DOWN:  MoveSelection(e,  0, -1); break;
    case ACT_ROT_CW:     RotateSelection(e,  1); break;
    case ACT_ROT_CCW:    RotateSelection(e, -1); break;
    case ACT_DUPLICATE:  DuplicateSelection(e); break;
    case ACT_DELETE_SEL: DeleteSelection(e); break;
    case ACT_DESELECT:   Deselect(e); break;
    default:
        if (action >= ACT_PICK_BASE && Object_TypeValid(action - ACT_PICK_BASE)) {
            e->brushType = action - ACT_PICK_BASE;
            SetMode(e, MODE_BUILD);
        }
        break;
    }
}

/* ========================================================================= */
/* Entrada                                                                    */
/* ========================================================================= */
static void HandleShortcuts(Editor *e)
{
    const bool ctrl = CtrlDown(), shift = ShiftDown();
    const bool editingSel = e->mode == MODE_EDIT && SelectedIndex(e) >= 0;

    if (ctrl) {
        if (IsKeyPressed(KEY_Z)) DoAction(e, shift ? ACT_REDO : ACT_UNDO);
        if (IsKeyPressed(KEY_Y)) DoAction(e, ACT_REDO);
        if (IsKeyPressed(KEY_S)) DoAction(e, ACT_SAVE);
        if (IsKeyPressed(KEY_D)) DoAction(e, ACT_DUPLICATE);
        return;
    }

    if (IsKeyPressed(KEY_ONE))   DoAction(e, ACT_MODE_BUILD);
    if (IsKeyPressed(KEY_TWO))   DoAction(e, ACT_MODE_EDIT);
    if (IsKeyPressed(KEY_THREE)) DoAction(e, ACT_MODE_DELETE);
    if (IsKeyPressed(KEY_FOUR))  DoAction(e, ACT_MODE_VIEW);
    if (IsKeyPressed(KEY_G))     DoAction(e, ACT_GRID);
    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER) || IsKeyPressed(KEY_F5)) DoAction(e, ACT_PLAY);

    if (IsKeyPressed(KEY_R)) {
        if (editingSel)                  DoAction(e, shift ? ACT_ROT_CCW : ACT_ROT_CW);
        else if (e->mode == MODE_BUILD)  e->brushRot = (e->brushRot + (shift ? 3 : 1)) & 3;
    }
    if (editingSel) {
        if (IsKeyPressed(KEY_LEFT))  DoAction(e, ACT_MOVE_LEFT);
        if (IsKeyPressed(KEY_RIGHT)) DoAction(e, ACT_MOVE_RIGHT);
        if (IsKeyPressed(KEY_UP))    DoAction(e, ACT_MOVE_UP);
        if (IsKeyPressed(KEY_DOWN))  DoAction(e, ACT_MOVE_DOWN);
        if (IsKeyPressed(KEY_DELETE) || IsKeyPressed(KEY_BACKSPACE)) DoAction(e, ACT_DELETE_SEL);
    }
    if (IsKeyPressed(KEY_ESCAPE)) Deselect(e);
}

static void UpdateEditorCamera(Editor *e, float dt, Vector2 mouse)
{
    const bool inView = CheckCollisionPointRec(mouse, e->viewport) && e->hoveredButton < 0;
    const bool ctrl = CtrlDown(), shift = ShiftDown();

    /* Arrastre con clic derecho/medio (o izquierdo en modo VER) */
    if ((IsMouseButtonPressed(MOUSE_BUTTON_RIGHT) || IsMouseButtonPressed(MOUSE_BUTTON_MIDDLE)) && inView) {
        e->panning = true;
    }
    if (!IsMouseButtonDown(MOUSE_BUTTON_RIGHT) && !IsMouseButtonDown(MOUSE_BUTTON_MIDDLE)) e->panning = false;

    if (e->panning || (e->mode == MODE_VIEW && e->strokeActive)) {
        Vector2 d = GetMouseDelta();
        e->cam.target.x -= d.x / e->cam.zoom;
        e->cam.target.y -= d.y / e->cam.zoom;
    }

    /* Rueda: desplazar horizontal; Shift = vertical; Ctrl = zoom al cursor */
    float wheel = GetMouseWheelMove();
    if (wheel != 0.0f && CheckCollisionPointRec(mouse, e->viewport)) {
        if (ctrl)       ZoomAt(e, mouse, wheel > 0 ? 1.1f : 1.0f / 1.1f);
        else if (shift) e->cam.target.y -= wheel * 2.0f * TILE / e->cam.zoom;
        else            e->cam.target.x -= wheel * 3.0f * TILE / e->cam.zoom;
    }

    /* Teclado: WASD siempre; flechas solo si no se está moviendo una selección */
    if (!ctrl) {
        const bool arrows = !(e->mode == MODE_EDIT && SelectedIndex(e) >= 0);
        float dx = 0, dy = 0;
        if (IsKeyDown(KEY_D) || (arrows && IsKeyDown(KEY_RIGHT))) dx += 1;
        if (IsKeyDown(KEY_A) || (arrows && IsKeyDown(KEY_LEFT)))  dx -= 1;
        if (IsKeyDown(KEY_S) || (arrows && IsKeyDown(KEY_DOWN)))  dy += 1;
        if (IsKeyDown(KEY_W) || (arrows && IsKeyDown(KEY_UP)))    dy -= 1;
        float speed = 900.0f / e->cam.zoom * (shift ? 2.2f : 1.0f);
        e->cam.target.x += dx * speed * dt;
        e->cam.target.y += dy * speed * dt;
    }

    ClampCamera(e);
}

static void UpdateHover(Editor *e, Vector2 mouse)
{
    e->mouseInWorld = e->hoveredButton < 0 && CheckCollisionPointRec(mouse, e->viewport);
    Vector2 w = GetScreenToWorld2D(mouse, e->cam);
    e->hoverGx = (int)floorf(w.x / TILE);
    e->hoverGy = (int)floorf(-w.y / TILE);
    e->hoverValid = e->mouseInWorld && Level_CellValid(e->hoverGx, e->hoverGy);
}

static void UpdateWorldInput(Editor *e)
{
    /* Inicio del trazo */
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && e->mouseInWorld) {
        e->strokeActive = true;
        e->strokeRecorded = false;
        e->strokeMoving = false;
        e->lastGx = INT_MIN;
        e->lastGy = INT_MIN;

        if (e->mode == MODE_EDIT) {
            if (e->hoverValid && Level_FindAt(e->level, e->hoverGx, e->hoverGy) >= 0) {
                Select(e, e->hoverGx, e->hoverGy);
                e->strokeMoving = true;
            } else {
                Deselect(e);
            }
        }
    }
    if (!IsMouseButtonDown(MOUSE_BUTTON_LEFT)) e->strokeActive = false;
    if (!e->strokeActive || !e->hoverValid) return;

    /* Solo actuamos al entrar en una casilla nueva */
    if (e->hoverGx == e->lastGx && e->hoverGy == e->lastGy) return;
    const bool first = (e->lastGx == INT_MIN);
    const int gx = e->hoverGx, gy = e->hoverGy;

    switch (e->mode) {
    case MODE_BUILD:
        if (!first && !e->swipe) break;
        if (Level_FindAt(e->level, gx, gy) < 0) {
            if (e->level->count >= LEVEL_MAX_OBJECTS) {
                Toast(e, "Limite de objetos alcanzado");
                break;
            }
            CommitStroke(e);
            LevelObject o = { e->brushType, gx, gy, e->brushRot };
            Level_Add(e->level, o);
        }
        break;

    case MODE_DELETE: {
        if (!first && !e->swipe) break;
        int idx = Level_FindAt(e->level, gx, gy);
        if (idx >= 0) {
            CommitStroke(e);
            Level_RemoveAt(e->level, idx);
        }
    } break;

    case MODE_EDIT: {
        int idx = SelectedIndex(e);
        if (first || !e->strokeMoving || idx < 0) break;
        if (Level_FindAt(e->level, gx, gy) < 0) {
            CommitStroke(e);
            e->level->objects[idx].gx = gx;
            e->level->objects[idx].gy = gy;
            Select(e, gx, gy);
        }
    } break;

    default:
        break;
    }

    e->lastGx = gx;
    e->lastGy = gy;
}

/* ========================================================================= */
/* API                                                                        */
/* ========================================================================= */
void Editor_Init(Editor *e, Level *level)
{
    memset(e, 0, sizeof *e);
    e->level = level;
    History_Init(&e->history);
    e->mode = MODE_BUILD;
    e->brushType = OBJ_SPIKE;
    e->swipe = true;
    e->showGrid = true;
    e->hoveredButton = -1;
    BuildLayout(e);
    ResetCamera(e);
}

void Editor_Unload(Editor *e)
{
    History_Free(&e->history);
}

void Editor_Update(Editor *e, float dt)
{
    RefreshUi(e);
    const Vector2 mouse = GetMousePosition();

    HandleShortcuts(e);

    if (e->hoveredButton >= 0 && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        const UiButton *b = &e->buttons[e->hoveredButton];
        if (b->enabled) DoAction(e, b->action);
    }

    UpdateEditorCamera(e, dt, mouse);
    UpdateHover(e, mouse);
    UpdateWorldInput(e);
    ValidateSelection(e);

    if (e->toastTime > 0.0f) e->toastTime -= dt;

    RefreshUi(e); /* que el dibujo refleje los cambios de este frame */
}

/* ========================================================================= */
/* Dibujo                                                                     */
/* ========================================================================= */
static void DrawStartAndEnd(const Editor *e, Rectangle view)
{
    const float px = 1.0f / e->cam.zoom; /* 1 píxel de pantalla en unidades de mundo */

    /* Inicio: línea y silueta del jugador */
    DrawLineEx((Vector2){ 0, view.y }, (Vector2){ 0, 0 }, 3 * px, (Color){ 255, 160, 40, 200 });
    Rectangle start = { 0, -PLAYER_SIZE, PLAYER_SIZE, PLAYER_SIZE };
    DrawRectangleRec(start, (Color){ 125, 255, 0, 50 });
    DrawRectangleLinesEx(start, 3 * px, (Color){ 125, 255, 0, 200 });
    DrawText("INICIO", 6, (int)(-PLAYER_SIZE - 26), 20, (Color){ 255, 255, 255, 200 });

    /* Meta: línea discontinua */
    float endX = Level_EndX(e->level);
    if (endX >= view.x && endX <= view.x + view.width) {
        for (float y = 0; y > view.y; y -= 28.0f) {
            DrawLineEx((Vector2){ endX, y }, (Vector2){ endX, y - 14.0f }, 3 * px, (Color){ 255, 255, 255, 170 });
        }
        DrawText("FIN", (int)(endX + 8), (int)(-PLAYER_SIZE - 26), 20, (Color){ 255, 255, 255, 200 });
    }
}

static void DrawWorld(const Editor *e)
{
    BeginMode2D(e->cam);

    Rectangle view = Render_VisibleWorld(e->cam);
    Render_Ground(view);
    if (e->showGrid) Render_Grid(view);
    DrawStartAndEnd(e, view);

    const int sel = SelectedIndex(e);
    const int hoverIdx = e->hoverValid ? Level_FindAt(e->level, e->hoverGx, e->hoverGy) : -1;

    for (int i = 0; i < e->level->count; i++) {
        const LevelObject *o = &e->level->objects[i];
        if (!CheckCollisionRecs(Object_CellRect(o->gx, o->gy), view)) continue;

        ObjDrawStyle st = DRAW_NORMAL;
        if (i == sel)                                      st = DRAW_SELECTED;
        else if (i == hoverIdx && e->mode == MODE_DELETE)  st = DRAW_DANGER;
        Object_Draw(o, st);
    }

    /* Cursor de casilla + vista previa del objeto a colocar */
    if (e->hoverValid && e->mode != MODE_VIEW) {
        Rectangle cell = Object_CellRect(e->hoverGx, e->hoverGy);
        if (e->mode == MODE_BUILD && hoverIdx < 0) {
            Object_DrawInRect(e->brushType, e->brushRot, cell, DRAW_GHOST);
        }
        DrawRectangleLinesEx(cell, 2.0f / e->cam.zoom, (Color){ 255, 255, 255, 140 });
    }
    if (sel >= 0) {
        DrawRectangleLinesEx(Object_CellRect(e->selGx, e->selGy), 3.0f / e->cam.zoom, (Color){ 140, 255, 140, 255 });
    }

    EndMode2D();
}

static void DrawPanel(const Editor *e)
{
    DrawRectangleRec(e->panel, COL_PANEL);
    DrawRectangle(0, (int)e->panel.y, (int)e->panel.width, 3, COL_PANEL_EDGE);

    /* separadores verticales entre secciones */
    float sepL = e->centerArea.x - 15, sepR = e->centerArea.x + e->centerArea.width + 15;
    DrawRectangle((int)sepL, (int)e->panel.y + 14, 2, (int)e->panel.height - 28, (Color){ 50, 56, 76, 255 });
    DrawRectangle((int)sepR, (int)e->panel.y + 14, 2, (int)e->panel.height - 28, (Color){ 50, 56, 76, 255 });
}

static void DrawButtons(const Editor *e)
{
    const bool down = IsMouseButtonDown(MOUSE_BUTTON_LEFT);
    for (int i = 0; i < e->buttonCount; i++) {
        const UiButton *b = &e->buttons[i];
        bool hovered = (i == e->hoveredButton) && b->enabled;
        UI_DrawButton(b, hovered, hovered && down);

        /* Las casillas de la paleta muestran el objeto que representan */
        if (b->action >= ACT_PICK_BASE) {
            float inset = b->rect.height * 0.22f;
            Rectangle r = { b->rect.x + inset, b->rect.y + inset,
                            b->rect.width - 2 * inset, b->rect.height - 2 * inset };
            float side = fminf(r.width, r.height);
            r = (Rectangle){ r.x + (r.width - side) * 0.5f, r.y + (r.height - side) * 0.5f, side, side };
            if (hovered && down) r.y += 3;
            Object_DrawInRect(b->action - ACT_PICK_BASE, 0, r, DRAW_NORMAL);
        }
    }
}

static void DrawCenterHint(const Editor *e)
{
    const char *title = NULL, *text = NULL;
    if (e->mode == MODE_DELETE) {
        title = "MODO BORRAR";
        text  = "Haz clic o arrastra sobre los pinchos para quitarlos";
    } else if (e->mode == MODE_VIEW) {
        title = "MODO VER";
        text  = "Arrastra con el clic izquierdo para recorrer el nivel";
    }
    if (!title) return;

    Vector2 c = { e->centerArea.x + e->centerArea.width * 0.5f, e->centerArea.y + e->centerArea.height * 0.5f };
    UI_DrawTextCentered(title, (Vector2){ c.x, c.y - 18 }, 28, WHITE, COL_TEXT_OUTLINE);
    int fs = UI_FitFontSize(text, e->centerArea.width - 10, 18, 10);
    UI_DrawTextCentered(text, (Vector2){ c.x, c.y + 18 }, fs, (Color){ 190, 200, 220, 255 }, COL_TEXT_OUTLINE);
}

static void DrawInfo(const Editor *e)
{
    const float W = (float)GetScreenWidth();

    const char *info = TextFormat("%s  |  Objetos: %d%s  |  Zoom: %d%%",
                                  MODE_NAMES[e->mode], e->level->count, e->dirty ? " *" : "",
                                  (int)(e->cam.zoom * 100.0f + 0.5f));
    UI_DrawTextCentered(info, (Vector2){ W * 0.5f, 36 }, 20, WHITE, COL_TEXT_OUTLINE);

    if (e->hoverValid) {
        UI_DrawTextCentered(TextFormat("Casilla (%d, %d)", e->hoverGx, e->hoverGy),
                            (Vector2){ W * 0.5f, 62 }, 16, (Color){ 210, 225, 255, 255 }, COL_TEXT_OUTLINE);
    }

    /* Ayuda contextual, alineada a la derecha justo encima del panel */
    const char *help;
    switch (e->mode) {
    case MODE_BUILD:  help = "Clic/arrastrar: colocar  |  R: rotar  |  Clic der.: mover camara  |  Ctrl+Rueda: zoom"; break;
    case MODE_EDIT:   help = "Clic: seleccionar  |  Arrastrar o flechas: mover  |  R: rotar  |  Supr: eliminar"; break;
    case MODE_DELETE: help = "Clic/arrastrar: borrar  |  Clic der.: mover camara  |  Ctrl+Rueda: zoom"; break;
    default:          help = "Arrastrar: mover camara  |  Rueda: desplazar  |  Ctrl+Rueda: zoom"; break;
    }
    const char *help2 = "Ctrl+Z / Ctrl+Y: deshacer / rehacer  |  Ctrl+S: guardar  |  Enter: jugar  |  1-4: modos";
    const int fs = 14;
    float y = e->panel.y - 44;
    UI_DrawTextOutlined(help,  W - 16 - MeasureText(help,  fs), y,      fs, (Color){ 230, 240, 255, 255 }, COL_TEXT_OUTLINE);
    UI_DrawTextOutlined(help2, W - 16 - MeasureText(help2, fs), y + 20, fs, (Color){ 190, 205, 235, 255 }, COL_TEXT_OUTLINE);
}

static void DrawToast(const Editor *e)
{
    if (e->toastTime <= 0.0f) return;
    float a = Clampf(e->toastTime / 0.4f, 0.0f, 1.0f);
    const int fs = 22;
    int w = MeasureText(e->toast, fs);
    float cx = GetScreenWidth() * 0.5f, y = 100;
    Rectangle bg = { cx - w * 0.5f - 18, y - 10, w + 36.0f, fs + 20.0f };
    DrawRectangleRounded(bg, 0.5f, 8, Fade(BLACK, 0.6f * a));
    UI_DrawTextOutlined(e->toast, cx - w * 0.5f, y, fs, Fade(WHITE, a), Fade(COL_TEXT_OUTLINE, a));
}

void Editor_Draw(const Editor *e)
{
    Render_Background(e->cam);
    DrawWorld(e);
    DrawPanel(e);
    DrawButtons(e);
    DrawCenterHint(e);
    DrawInfo(e);
    DrawToast(e);
}
