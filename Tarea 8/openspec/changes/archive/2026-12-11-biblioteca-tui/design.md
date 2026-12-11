# Design

## Context

Ver `proposal.md` para la motivacion y `specs/biblioteca/tui/spec.md` para los requisitos. El nucleo ya expone catalogo, personas, prestamos, fechas y persistencia (`include/biblioteca/*.h`), se compila con `-std=c11 -Wall -Wextra -Werror -pedantic` y no tiene dependencias externas mas alla de cJSON vendorizado. `src/plataforma.c` ya encapsula las diferencias entre Windows y POSIX para operaciones de archivo; es el unico lugar donde puede vivir codigo dependiente de la plataforma.

## Goals / Non-Goals

**Goals:**

- TUI de 80x24 sin dependencias externas nuevas, con el nucleo como unica fuente de reglas de negocio.
- Logica de pantallas y teclado testeable sin terminal real.
- Mantener la compilacion estricta C11 y la portabilidad Windows/POSIX.

**Non-Goals:**

- Redimensionado dinamico por debajo del minimo (solo aviso y bloqueo).
- Raton, colores configurables, internacionalizacion o soporte de terminales distintas de 80x24 o mayores.
- Cambios en las reglas del nucleo o en el esquema JSON.
- Edicion completa de todos los campos de personas/libros en una primera iteracion: los formularios cubren los campos que ya acepta el nucleo.

## Decisions

### Backend de terminal propio sobre `plataforma.c`, sin curses

Se extiende `src/plataforma.h/c` con: activar/desactivar modo crudo, consultar tamano de terminal, leer una tecla, obtener la fecha de hoy y controlar visibilidad del cursor.

- Windows: habilitar `ENABLE_VIRTUAL_TERMINAL_PROCESSING` para interpretar secuencias ANSI, leer entrada con `_getch` y obtener tamano con `GetConsoleScreenBufferInfo`.
- POSIX: `termios` en modo no canonico sin eco, `read` de bytes y `ioctl(TIOCGWINSZ)` para el tamano.

Alternativa considerada: ncurses/PDCurses. Se descarta por introducir dependencia externa, complicar Windows y chocar con el objetivo de C11 puro y compilacion estricta.

### Dibujo con doble buffer en ASCII puro

Cada fotograma se compone en una matriz interna de 24 lineas x 80 columnas y luego se escribe completa con secuencias ANSI de posicionamiento, ocultando el cursor durante el repintado. A 80x24 el coste de un repintado completo es despreciable y evita la complejidad de actualizaciones parciales.

Se usa solo ASCII (`+ - |`) para bordes y tablas: evita problemas de codificacion en consolas Windows y respeta la convencion del proyecto de textos sin acentos. Alternativa considerada: caracteres de caja Unicode; se descarta por code page y ancho de caracteres.

### Separacion entre logica de pantalla y E/S

- `Tecla` (enum) abstrae la entrada: flechas, `Enter`, `Esc`, `Tab`, retroceso y caracteres imprimibles.
- Un `Pantalla` se define por dos operaciones puras: dibujar en el buffer a partir de `App*` y manejar una `Tecla` devolviendo una accion (redibujar, navegar, ejecutar operacion, salir...).
- `App` contiene `Biblioteca`, pantalla actual, seleccion, filtro, modo (normal/formulario/confirmacion), buffer de entrada y mensaje.
- `main` solo orquesta: cargar datos, bucle de eventos (leer tecla, manejar, dibujar, presentar) y guardar al salir.

Esta separacion permite probar pantallas inyectando teclas y comparando el contenido del buffer o el estado resultante, sin terminal.

### Formularios como campos secuenciales

Cada formulario es una lista de campos con etiqueta, buffer de texto y validador de formato basico; `Tab`/flechas avanzan, `Enter` confirma y `Esc` cancela. La validacion de dominio (ISBN duplicado, disponibilidad, persona inactiva, fecha) la hace el nucleo al construir la llamada, y su `Error.mensaje` se muestra tal cual en la zona de mensajes.

### Personas y prestamos en la interfaz

- La tabla de personas muestra Codigo, Nombre y Estado para estudiantes, y Codigo, Nombre y Cargo para empleados.
- El formulario de nuevo prestamo expone cinco campos (ID Libro, ID Estudiante, ID Empleado, Fecha prestamo, Fecha vence); exactamente uno de los dos IDs de persona se traduce al unico `persona_id` que acepta el nucleo.
- `D` (Devolver) es la unica tecla que abre el recuadro de devolucion.

### Cargo de empleado sin cambiar el esquema

El modelo `Persona` del nucleo no almacena un cargo y el esquema JSON queda fuera del alcance de este cambio. La columna Estado/Cargo muestra ACTIVO/INACTIVO para estudiantes y la etiqueta «Empleado» para empleados (con el sufijo «(inactivo)» cuando la persona esta desactivada). El alta solo pide codigo y nombre, que son los datos que ya acepta el nucleo.

### Estado derivado, nunca duplicado

El resumen general y la columna de estado de prestamos se calculan en cada dibujo: libros y ejemplares desde los arreglos y `catalogo_disponibilidad`, activos/vencidos con `prestamos_esta_vencido` y la fecha obtenida del shim. La TUI no almacena contadores ni estados.

### Fecha de hoy mediante shim

`Fecha` ya existe en el nucleo. Se agrega `plataforma_fecha_hoy(Fecha *salida)` para encapsular `time`/`localtime` y permitir inyectar una fecha fija en pruebas via una funcion de test.

### Estructura de archivos

- `include/biblioteca/tui.h`: tipos publicos de la interfaz (`App`, `Tecla`, `Pantalla`) para pruebas.
- `src/tui.c`: bucle de eventos y despacho de pantallas.
- `src/tui_pantallas.c` (o modulos por pantalla si crece): dibujo y manejo de las 5 pantallas.
- `src/tui_formularios.c`: formularios reutilizables (libro, persona, prestamo, devolucion).
- `src/main.c`: punto de entrada del ejecutable.
- `tests/pruebas_tui.c`: pruebas con teclas simuladas y buffer virtual.

## Open Questions

- Sin preguntas abiertas para los grupos 1 a 6. La decision sobre el Cargo de empleado queda descrita arriba.

## Risks / Trade-offs

- [Consolas Windows antiguas sin soporte de ANSI] -> Se habilita el modo VT y, si falla, se muestra un mensaje claro en lugar de basura en pantalla; se documenta la limitacion.
- [Entrada de teclas especiales distinta por plataforma] -> Toda la traduccion a `Tecla` vive en `plataforma.c`; el resto del codigo nunca ve bytes crudos.
- [Bloqueo del bucle si la terminal no restaura el modo crudo al salir] -> Se registra `atexit`/manejador de salida que restaura el modo original y muestra el cursor.
- [Descarte de cambios al salir] -> Confirmacion obligatoria con `Q` cuando hay cambios pendientes (ver spec).
- [Formularios largos en 80x24] -> Se limitan los campos visibles por pantalla y se muestran uno a la vez cuando no caben.
