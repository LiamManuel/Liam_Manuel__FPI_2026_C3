# Propuesta: biblioteca-mvp

## Por qué

El proyecto T3RMINAL necesita un MVP de gestión de biblioteca que permita registrar libros, estudiantes y empleados, y controlar préstamos y devoluciones con fechas confiables y disponibilidad calculada. El repositorio parte vacío, por lo que conviene construir primero un núcleo de dominio en C11 verificable sin interfaz de terminal, y dejar la TUI 80x24 para una fase final condicionada a la aprobación de los bocetos.

## Qué cambia

- Se crea un núcleo de dominio en C11 (sin C++) organizado por módulos: catálogo de libros, personas (estudiantes y empleados), préstamos y devoluciones.
- Se implementa persistencia en un único archivo de texto `data/biblioteca.json` usando cJSON, con guardado atómico mediante archivo temporal `.tmp` y `rename`.
- Se valida toda fecha en formato estricto `YYYY-MM-DD`, incluyendo fechas de préstamo, vencimiento y devolución.
- La disponibilidad de cada libro se **calcula** a partir de los préstamos activos; no se almacena como campo editable.
- Se añade un arnés de pruebas ejecutable por línea de comandos que ejercita el dominio, la validación de fechas y la persistencia sin depender de la TUI.
- Se añade un `Makefile` portable con `gcc -std=c11 -Wall -Wextra -Werror`, pensado para MSYS2/UCRT64 en Windows y para WSL/GCC.
- **Fuera de alcance de este cambio:** la implementación de la TUI 80x24. Se planificará en un cambio posterior, únicamente después de que existan y se aprueben los bocetos en `docs/bocetos/`. Tampoco se incluyen multas, reservas, autenticación, red ni base de datos relacional.

## Capacidades

### Capacidades nuevas

- `biblioteca/catalogo`: alta, consulta, modificación y baja de libros, con ejemplares totales y disponibilidad derivada de préstamos.
- `biblioteca/personas`: registro y gestión de estudiantes y empleados como prestatarios, con identificador único y estado activo/inactivo.
- `biblioteca/prestamos`: préstamo y devolución de ejemplares, fechas `YYYY-MM-DD`, control de vencimiento y reglas de disponibilidad.
- `biblioteca/persistencia`: carga y guardado del estado completo en `data/biblioteca.json`, guardado atómico y manejo de archivos ausentes o corruptos.

### Capacidades modificadas

Ninguna. El proyecto no tiene especificaciones previas.

## Impacto

- Código nuevo en `src/` (dominio, persistencia y CLI de pruebas), `include/` para las interfaces públicas, `tests/` para el arnés, `data/` para el archivo de datos y `third_party/cJSON` para la dependencia vendorizada.
- Nuevo `Makefile` con objetivos `all`, `test`, `clean` y compilación estricta C11.
- Dependencia externa única: cJSON (vendorizado, sin gestor de paquetes).
- La TUI futura consumirá el mismo núcleo; por eso las interfaces del dominio deben mantenerse independientes de la terminal.
