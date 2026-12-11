# Proposal

## Why

El nucleo de gestion de biblioteca ya funciona (catalogo, personas, prestamos, devoluciones y persistencia JSON), pero no tiene interfaz: operarlo exige escribir codigo o editar el JSON a mano. Los bocetos `docs/bocetos/01` a `05` definen una interfaz de terminal de 80x24 que hace la biblioteca usable de forma interactiva.

## What Changes

- Nuevo ejecutable interactivo de terminal (TUI) que arranca cargando `data/biblioteca.json` y muestra el estado de la biblioteca.
- Pantalla **Principal**: cabecera «Sistema de biblioteca» con la fecha de hoy, menu lateral (Libros, Estudiantes, Empleados, Prestamos, Guardar/Salir), panel de resumen (libros registrados, ejemplares disponibles, prestamos activos, prestamos vencidos, ruta del archivo) y zona de mensajes.
- Pantalla **Libros**: tabla con ID, titulo, autor, ISBN, ejemplares y disponibles; alta, modificacion, baja, busqueda y filtro.
- Pantalla **Personas**: tabla de estudiantes y empleados con Codigo, Nombre y Estado (estudiantes) o Cargo (empleados); alta, modificacion, baja y desactivacion.
- Pantalla **Prestamos y devoluciones**: tabla con ID, libro, estudiante, fechas y estado calculado (ACTIVO/VENCIDO/DEVUELTO); filtros Todos/Activos/Vencidos; recuadro de devolucion con ID y fecha; alta de nuevo prestamo.
- Pantalla **Nuevo prestamo**: formulario con los cinco campos ID Libro, ID Estudiante, ID Empleado, Fecha prestamo y Fecha vence, con validacion y mensajes de error del nucleo.
- Navegacion por teclado: flechas arriba/abajo, `Enter` para entrar/confirmar, `Esc` para cancelar/volver, `S` guardar, `Q` salir, `N` nuevo prestamo, `D` devolver, `T`/`A`/`V` filtrar.
- El tamano minimo de pantalla es 80x24; si la terminal es menor se muestra un aviso y no se dibuja la interfaz.
- Guardado explicito con `S` y aviso de cambios sin guardar al salir con `Q`.
- Sin dependencias externas nuevas: el manejo de terminal se encapsula en los shims de plataforma existentes (Windows y POSIX).

## Capabilities

### New Capabilities

- `biblioteca/tui`: interfaz de terminal 80x24 para operar la biblioteca (navegacion, pantallas, teclado, formularios, filtros y mensajes), sin duplicar las reglas de negocio del nucleo.

### Modified Capabilities

<!-- Ninguna: la TUI consume las APIs existentes sin cambiar sus requisitos. -->

## Impact

- Nuevo codigo de interfaz en `src/` e `include/biblioteca/` (render, entrada de teclado, estado de la aplicacion y pantallas).
- `src/plataforma.c`/`plataforma.h`: se amplian los shims para modo de terminal (crudo, tamano, cursor) manteniendo encapsulada la dependencia de Windows.
- `Makefile`: nueva regla para el ejecutable de la TUI y objetivo de pruebas.
- `tests/`: pruebas del nucleo de la TUI (navegacion, filtros, formateo de filas, validacion) con entrada/salida simuladas.
- `README.md`: documentacion de como compilar y ejecutar la TUI.
