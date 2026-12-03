# Editor de niveles estilo Geometry Dash (C + raylib)

Primer avance: editor de niveles con un solo objeto (el pincho/triángulo) y botón
de **Jugar** para probar el nivel al instante.
<!-- 
## Compilar

**Opción A: CMake** (recomendada; si no tienes raylib, lo descarga solo)

```bash
cmake -B build
cmake --build build
./build/gd_editor        # en Windows: build\Debug\gd_editor.exe o build\gd_editor.exe
```

**Opción B: Makefile** (raylib ya instalado)

```bash
make run
# Windows con w64devkit/MinGW y raylib en otra carpeta:
make RAYLIB_PATH=C:/raylib/raylib
```
-->
## Controles del editor

| Acción | Ratón / botón | Teclado |
|---|---|---|
| Colocar pincho | Modo CONSTRUIR + clic (arrastra con SWIPE activo) | `1` |
| Rotar pincho a colocar | Botón ROTAR | `R` / `Shift+R` |
| Seleccionar / mover | Modo EDITAR + clic y arrastrar, o flechas del panel | `2`, flechas |
| Girar / duplicar / eliminar selección | Botones del panel derecho | `R`, `Ctrl+D`, `Supr` |
| Borrar | Modo BORRAR + clic o arrastrar | `3` |
| Mover cámara | Clic derecho/medio, modo VER, rueda (Shift = vertical) | `WASD` / flechas |
| Zoom | Botones lupa, `Ctrl+Rueda` (al cursor) | — |
| Deshacer / rehacer | Flechas verdes | `Ctrl+Z` / `Ctrl+Y` |
| Vaciar nivel | Papelera (se puede deshacer) | — |
| Cuadrícula | Botón GRID | `G` |
| Guardar | Disquete (`nivel.txt`) | `Ctrl+S` |
| **Jugar** | Botón verde grande ▶ | `Enter` / `F5` |

En el juego: `Espacio`, `↑`, `W` o clic para saltar (mantener = saltar al tocar suelo),
`R` reinicia, `H` muestra hitboxes, `ESC` vuelve al editor.

El nivel se carga de `nivel.txt` al abrir y se guarda solo al cerrar si hay cambios.

## Arquitectura

```
src/
  main.c      ventana, bucle y cambio de escena (EDITOR <-> JUEGO)
  config.h    constantes: tamaño de casilla, física, colores
  objects.*   catálogo de tipos de objeto (dibujo + hitbox) -> aquí se añaden nuevos
  level.*     modelo de datos del nivel + guardar/cargar (sin lógica de UI)
  history.*   deshacer/rehacer con snapshots (patrón Memento)
  render.*    dibujo del mundo compartido: lo que editas es lo que juegas
  ui.*        botones e iconos estilo GD hechos con primitivas (sin texturas)
  editor.*    escena del editor: layout -> entrada -> acciones -> dibujo
  player.*    física del cubo con paso fijo (240 Hz)
  game.*      escena de prueba: colisiones, muerte, reintentos, meta
```
<!-- 
Decisiones clave:

- **El nivel es solo datos.** El editor lo modifica, el juego solo lo lee (`const Level*`).
- **Objetos guiados por datos.** Para añadir un bloque: un valor en `ObjectType` y una
  entrada en `OBJECT_DEFS` (nombre, si mata, hitbox, función de dibujo). La paleta lo muestra sola.
- **Botones como datos.** Cada frame se construye la lista de botones según el modo y el
  tamaño de la ventana; la misma lista sirve para la entrada y el dibujo.
- **Acciones centralizadas.** Botones y atajos llaman a la misma `DoAction`, así no se duplica lógica.
- **Física con paso fijo**, independiente de los FPS. El salto mide ~2.1 casillas de alto
  y ~4.5 de largo: el triple pincho se puede pasar y el cuádruple no, como en GD.

Formato de `nivel.txt`:

```
GDLEVEL 1 <cantidad>
<tipo> <x> <y> <rotacion>
```
-->