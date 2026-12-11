# Tareas

## 1. Estructura, dependencias y compilación

- [x] 1.1 Crear la estructura de directorios (`include/biblioteca`, `src`, `tests`, `third_party`, `data`) y verificar que existan los archivos base previstos en `design.md`.
- [x] 1.2 Vendorizar cJSON en `third_party/cJSON/` con versión fijada y su licencia MIT, y verificar que compile dentro del proyecto sin instalación externa.
- [x] 1.3 Crear el `Makefile` con `CC ?= gcc`, `-std=c11 -Wall -Wextra -Werror -pedantic`, objetivos `all`, `test` y `clean`, y verificar con `make clean && make all` que no hay advertencias.
- [x] 1.4 Crear un runner mínimo de pruebas en `tests/main.c` con macros de aserción y un caso trivial, y verificar que `make test` ejecute el binario y propague el código de salida.
- [x] 1.5 Escribir `README.md` con requisitos (MSYS2/UCRT64 o WSL), comandos `make all`, `make test` y `make clean`, alcance del MVP y aviso de que la TUI queda pendiente; verificar que los comandos documentados funcionan tal cual.

## 2. Utilidades base y fechas

- [x] 2.1 Implementar `include/biblioteca/comun.h` y su `.c` con `Error`, `CodigoError`, utilidades de texto seguro y validación de longitudes; verificar con pruebas de copia, longitud máxima y mensaje de error.
- [x] 2.2 Implementar `fecha.h`/`fecha.c` con parseo estricto `YYYY-MM-DD`, formateo, comparación y validación de año bisiesto; verificar con `pruebas_fecha.c` que cubra formatos inválidos, días por mes y `2024-02-29` vs `2025-02-29`.
- [x] 2.3 Implementar `modelo.h` con `Libro`, `Persona`, `Prestamo`, enums y los arreglos dinámicos tipados (`realloc` al doble, alta, baja con `memmove`, liberación); verificar con pruebas de crecimiento, eliminación y liberación sin fugas.
- [x] 2.4 Implementar `biblioteca.h`/`biblioteca.c` con inicialización, destrucción y generación monotónica de identificadores; verificar que destruir un estado vacío y uno con registros no deje memoria sin liberar (Valgrind en WSL o revisión con sanitizers si están disponibles).

## 3. Catálogo de libros

- [x] 3.1 Implementar el registro de libros con título, autor, ISBN único y ejemplares totales ≥ 1; verificar con pruebas de alta exitosa, ISBN duplicado, campos vacíos y cantidad inválida.
- [x] 3.2 Implementar listado y consulta por identificador con datos y disponibilidad calculada; verificar con pruebas de catálogo vacío, consulta existente e identificador inexistente.
- [x] 3.3 Implementar la modificación de título, autor, ISBN y ejemplares, rechazando ISBN de otro libro y reducciones por debajo de los préstamos activos; verificar cada caso con pruebas.
- [x] 3.4 Implementar la baja de libros rechazando cualquier libro con préstamos activos o históricos; verificar baja exitosa y baja rechazada.
- [x] 3.5 Implementar el cálculo de disponibilidad como ejemplares totales menos préstamos activos, sin campo persistido; verificar los escenarios de préstamo, devolución y límite no negativo usando préstamos de prueba.

## 4. Personas

- [x] 4.1 Implementar el registro de estudiantes con matrícula única y nombre no vacío; verificar alta exitosa, matrícula duplicada y nombre vacío.
- [x] 4.2 Implementar el registro de empleados con código único y nombre no vacío, validando unicidad también contra matrículas de estudiantes; verificar alta exitosa y código duplicado entre tipos.
- [x] 4.3 Implementar listado y consulta por identificador interno mostrando tipo, identificador visible, nombre y estado; verificar listado mixto e identificador inexistente.
- [x] 4.4 Implementar modificación de nombre, identificador visible y estado activo con validación de unicidad; verificar modificación exitosa e identificador en uso.
- [x] 4.5 Implementar baja solo sin préstamos asociados y desactivación para personas con historial; verificar baja exitosa, baja rechazada y que una persona inactiva conserva sus datos.

## 5. Préstamos y devoluciones

- [x] 5.1 Implementar el registro de préstamos validando libro existente, persona existente y activa, disponibilidad > 0 y vencimiento posterior al préstamo; verificar los cinco escenarios de la especificación.
- [x] 5.2 Implementar la devolución de préstamos activos con fecha válida no anterior al préstamo, rechazando devoluciones duplicadas o inexistentes; verificar los cuatro escenarios.
- [x] 5.3 Implementar listado y filtros por persona, libro y estado, además del cálculo de vencidos con una fecha `hoy` inyectada; verificar filtros y préstamo vencido, vigente y devuelto.
- [x] 5.4 Integrar la disponibilidad del catálogo con préstamos y devoluciones reales; verificar que disminuya al prestar, aumente al devolver y que un libro sin ejemplares rechace nuevos préstamos.
- [x] 5.5 Revisar que las reglas de préstamo no permitan operar con personas inactivas ni con fechas inválidas, y verificar que ningún rechazo altere el estado previo.

## 6. Persistencia JSON

- [x] 6.1 Implementar la serialización del estado completo al esquema JSON versionado de `design.md`, incluyendo `null` para devoluciones activas; verificar con una prueba que inspeccione el JSON generado.
- [x] 6.2 Implementar la carga con archivo ausente como estado vacío, rechazo de JSON corrupto y rechazo de esquema inválido sin sobrescribir el archivo; verificar los cuatro escenarios de carga.
- [x] 6.3 Implementar la validación de integridad al cargar (referencias existentes, fechas válidas, ejemplares ≥ 1); verificar referencias rotas a libro y persona y fecha inválida almacenada.
- [x] 6.4 Implementar el guardado atómico con `.tmp` en el mismo directorio, sincronización a disco y reemplazo mediante shim POSIX/Windows; verificar guardado exitoso, ausencia de `.tmp` residual, creación de `data/` y archivo anterior intacto ante fallo de escritura.
- [x] 6.5 Implementar la conservación y recálculo defensivo de identificadores al cargar; verificar que los identificadores se mantengan tras recargar y que no se reutilice el mayor tras una baja.
- [x] 6.6 Implementar y verificar el viaje de ida y vuelta completo con libros, personas, préstamos activos y devueltos, además del caso de estado vacío.

## 7. Integración y verificación final

- [x] 7.1 Ejecutar `make clean && make all && make test` dos veces seguidas y verificar que compila sin advertencias y que ambas ejecuciones terminan con código 0.
- [x] 7.2 Ejecutar la suite en WSL (o con Valgrind/sanitizers disponibles) y verificar que no hay fugas ni errores de memoria en los módulos de dominio y persistencia.
- [x] 7.3 Verificar que `src/`, `include/` y `tests/` no incluyan C++, `curses.h`, `windows.h` fuera de `plataforma.c` ni dependencias de la TUI, con una búsqueda en el árbol y revisión de los include.
- [x] 7.4 Revisar que cada escenario de las specs de `catalogo`, `personas`, `prestamos` y `persistencia` tenga al menos una prueba asociada y anotar cualquier hueco corregido.

Notas de verificación:

- 7.1: dos ciclos `clean/all/test` consecutivos terminaron con código 0 y sin advertencias; la suite reportó 58 pruebas y 0 fallos en ambos ciclos.
- 7.2: en este entorno no hay WSL, Valgrind ni runtimes de sanitizers (`libasan`/`libubsan` no están instalados). Se ejecutó `gcc -fanalyzer` sobre todo `src/` sin avisos y la suite completa con un rastreador de allocaciones enlazado mediante `--wrap`, que reportó 0 reservas vivas y 0 dobles liberaciones.
- 7.3: solo `src/plataforma.c` incluye `windows.h`; no hay archivos C++, `curses.h`, `conio.h` ni referencias a PDCurses/ncurses en `src/`, `include/` o `tests/`.
- 7.4: cada escenario de `catalogo`, `personas`, `prestamos` y `persistencia` tiene cobertura en la suite; no se encontraron huecos que corregir.


## Seguimiento del flujo

- Archivar el cambio cuando la revisión del proyecto esté aprobada y la suite pase.
- Verificar el resultado archivado y que las specs principales reflejen las capacidades nuevas.
- Planificar la TUI 80x24 en un cambio posterior, solo después de aprobar los bocetos en `docs/bocetos/`.
