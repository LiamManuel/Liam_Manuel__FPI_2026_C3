# T3RMINAL - biblioteca MVP

Núcleo de gestión de biblioteca escrito en C11 puro (sin C++), con catálogo de libros, personas, préstamos, devoluciones y persistencia JSON, más una interfaz de terminal (TUI) de 80x24 para operarlo de forma interactiva.

## Estado actual

Implementados los grupos 1 a 6 del cambio `biblioteca-mvp` y los grupos 1 a 6 del cambio `biblioteca-tui`:

- Estructura del proyecto, `Makefile` estricto y runner de pruebas.
- cJSON vendorizado (v1.7.18) en `third_party/cJSON/` con licencia MIT.
- Utilidades comunes de error y texto, y fechas estrictas `YYYY-MM-DD`.
- Modelo de libros, estudiantes, empleados, préstamos y arreglos dinámicos tipados.
- Estado agregado `Biblioteca` con identificadores monotónicos.
- Catálogo con alta, consulta, modificación, baja y disponibilidad calculada.
- Personas con unicidad de identificadores, desactivación y bajas controladas.
- Préstamos con validación de disponibilidad, devolución y detección de vencidos.
- Persistencia en `data/biblioteca.json` con carga validada y guardado atómico.
- TUI de 80x24 con pantalla principal, libros, personas, préstamos, devoluciones,
  formularios de alta/edición, filtros, búsqueda y zona de mensajes.

El grupo 7 de verificación final de `biblioteca-mvp` también está completado.

## Requisitos

- GCC con soporte C11 y GNU Make.
- En Windows: MSYS2/UCRT64 o una distribución de MinGW-w64 que incluya `make`.
- En Linux: GCC y Make (WSL es una opción válida).

cJSON ya está incluido en `third_party/cJSON/`; no se necesita instalación externa ni gestor de paquetes.

## Compilar y ejecutar la TUI

```sh
make clean
make all
./bin/biblioteca
```

En Windows, si tu instalación solo expone `mingw32-make` y el compilador por defecto `cc` no existe:

```sh
mingw32-make CC=gcc all
bin\biblioteca.exe
```

`make all` produce dos binarios:

- `bin/biblioteca`: ejecutable interactivo de la TUI.
- `bin/biblioteca-pruebas`: runner de pruebas sin terminal interactiva.

La TUI necesita una terminal de al menos 80 columnas por 24 filas. Si la terminal es menor, se muestra un aviso con el tamaño requerido y el actual, y no se dibuja la interfaz.

## Teclas de la TUI

Teclas globales en modo normal:

| Tecla | Acción |
| --- | --- |
| `[Arriba]` / `[Abajo]` | Mover la selección |
| `[Enter]` | Entrar en la opción o confirmar un formulario |
| `[Esc]` | Volver, cancelar un formulario o cerrar una confirmación |
| `S` | Guardar el estado en `data/biblioteca.json` |
| `Q` | Salir; si hay cambios sin guardar, pide confirmación |

Pantalla **Libros**:

| Tecla | Acción |
| --- | --- |
| `N` | Alta de libro |
| `E` | Edición del libro seleccionado |
| `X` | Baja con confirmación |
| `B` | Búsqueda por título, autor o ISBN (sin distinguir mayúsculas) |

Pantalla **Personas** (estudiantes, empleados o todos):

| Tecla | Acción |
| --- | --- |
| `N` | Alta de estudiante o empleado |
| `E` | Edición de la persona seleccionada |
| `A` | Activar o desactivar la persona seleccionada |
| `X` | Baja con confirmación |
| `B` | Búsqueda por código o nombre |
| `F` | Alternar el filtro Estudiantes / Empleados / Todos |

Pantalla **Prestamos y devoluciones**:

| Tecla | Acción |
| --- | --- |
| `N` | Nuevo préstamo de cinco campos |
| `D` | Devolución de un préstamo (ID y fecha) |
| `T` / `A` / `V` | Filtrar Todos / Activos / Vencidos |

En los formularios, `Tab` o las flechas cambian de campo, `Enter` confirma desde
cualquier campo y `Esc` cancela. La validación de dominio (ISBN duplicado,
disponibilidad, persona inactiva, fechas, referencias) la hace siempre el núcleo
y su mensaje se muestra al pie de la pantalla.

Los empleados no tienen un campo de cargo en el modelo actual. La columna
Estado/Cargo muestra `Empleado` para empleados activos y `Empleado (inactivo)`
para los desactivados; los estudiantes muestran `ACTIVO` o `INACTIVO`.

## Persistencia y arranque

Al arrancar, la TUI intenta cargar `data/biblioteca.json`:

- Si no existe, inicia con una biblioteca vacía y lo indica en la zona de mensajes.
- Si existe pero no es un JSON válido de la biblioteca, muestra el error y no
  sobrescribe el archivo; el guardado queda bloqueado para esa sesión.
- Si es válido, carga libros, personas y préstamos.

El guardado se hace con `S` o con la opción `5. Guardar/Salir` del menú. La
escritura es atómica: primero se escribe un archivo temporal en el mismo
directorio y después se reemplaza el archivo final.

## Compilar y ejecutar pruebas

```sh
make test
```

La suite también se puede ejecutar directamente:

```sh
./bin/biblioteca-pruebas
```

`make test` devuelve código 0 solo si todas las pruebas pasan. No requiere TUI,
red ni variables de entorno. Si tu instalación solo expone `mingw32-make`, usa
`mingw32-make CC=gcc test`.

## Limitación de consolas Windows

La TUI usa secuencias ANSI y habilita el procesamiento de terminal virtual en
Windows. Funciona en Windows 10 y posteriores con una consola compatible. En
consolas antiguas sin soporte ANSI, la aplicación muestra un mensaje de error en
lugar de dibujar basura en pantalla. En Linux, WSL o MSYS2 con un terminal
compatible no hay limitación adicional.

## Estrategia de validación

1. **Compilación estricta:** todo el código propio se compila con
   `-std=c11 -Wall -Wextra -Werror -pedantic`, de modo que cualquier advertencia
   detiene la compilación.
2. **Pruebas deterministas:** el runner propio ejecuta casos por módulo sin TUI
   ni red. Las fechas que dependen de "hoy" se inyectan y las pruebas de
   persistencia usan directorios temporales.
3. **Cobertura del núcleo:** hay pruebas para los escenarios de `catalogo`,
   `personas`, `prestamos` y `persistencia`, incluyendo altas, duplicados,
   límites, bajas, filtros, vencimientos, devoluciones y viajes de ida y vuelta
   en JSON.
4. **Cobertura de la TUI:** las pruebas inyectan teclas y comparan el buffer de
   80x24. Cubren navegación, tablas, estados vacíos, alta/edición/baja de libros
   y personas, activación, búsqueda, préstamos, devoluciones, filtros, guardado,
   carga inicial y confirmación al salir con cambios pendientes.
5. **Persistencia defensiva:** se verifican archivo ausente, JSON corrupto,
   esquema inválido, referencias rotas, fechas inválidas, ejemplares inválidos y
   fallo de escritura con el archivo anterior intacto.
6. **Memoria y análisis estático:** cuando el entorno lo permite, la suite se
   ejecuta en WSL con Valgrind o con sanitizers. Además, `gcc -fanalyzer` se
   puede ejecutar sobre `src/*.c` para revisar fugas y usos de memoria.
7. **Validación de OpenSpec:** los cambios se comprueban con
   `openspec validate "biblioteca-tui" --strict` y
   `openspec validate "biblioteca-mvp" --strict` antes de archivarlos.

## Estructura

```text
app/                  Punto de entrada del ejecutable interactivo
include/biblioteca/   Encabezados públicos del dominio, persistencia y TUI
src/                  Implementación del dominio, persistencia, shims y TUI
tests/                Runner y pruebas por módulo
third_party/cJSON/    Dependencia vendorizada con licencia MIT
data/                 Archivo de datos JSON creado en el primer guardado
```

## Convenciones

- Código y mensajes en español sin acentos para evitar problemas de codificación.
- La TUI dibuja solo ASCII (`+ - |`) para no depender de la code page.
- Compilación del código propio con `-std=c11 -Wall -Wextra -Werror -pedantic`.
- Los arreglos dinámicos crecen al doble con `realloc` y se liberan con `free`.
- Las fechas se comparan numéricamente y se serializan como `YYYY-MM-DD`.
- La persistencia escribe primero un archivo `.tmp`, lo sincroniza a disco y
  después reemplaza el archivo final.
