# Tasks

## 1. Infraestructura de terminal

- [x] 1.1 Extender `src/plataforma.h/c` con activar/desactivar modo crudo, tamano de terminal, lectura de tecla, visibilidad del cursor y fecha de hoy; verificar que `make all` compila en estricto en Windows y, si hay WSL disponible, en POSIX.
- [x] 1.2 Definir en `include/biblioteca/tui.h` los tipos `Tecla`, `App`, `Pantalla` y el buffer de pantalla 80x24; verificar con una prueba que el buffer recorta lineas y columnas fuera de rango.
- [x] 1.3 Implementar el bucle de eventos y repintado ANSI en `src/tui.c`, con restauracion del modo de terminal al salir; verificar manualmente que al salir con `Q` la terminal queda usable y el cursor visible.
- [x] 1.4 Agregar la regla del ejecutable de la TUI al `Makefile` separando el binario interactivo del binario de pruebas; verificar que `make all` produce ambos binarios.

## 2. Pantalla principal

- [x] 2.1 Dibujar la pantalla principal (cabecera con fecha, menu lateral resaltado, resumen general, ruta del archivo, zona de mensajes) en 80x24; verificar con una prueba de buffer que las cadenas y contadores esperados aparecen en las filas correctas.
- [x] 2.2 Calcular el resumen (libros registrados, ejemplares disponibles, prestamos activos y vencidos) a partir del estado y de la fecha inyectada; verificar con una biblioteca de prueba que los contadores coinciden con los del nucleo.
- [x] 2.3 Implementar la navegacion del menu (flechas, `Enter`, `Esc`) y el despacho a cada pantalla; verificar con teclas simuladas que la seleccion cambia y que `Enter` abre la pantalla esperada.
- [x] 2.4 Mostrar el aviso de tamano minimo cuando la terminal mide menos de 80x24; verificar con un tamano simulado de 79x23 que la interfaz no se dibuja.

## 3. Gestion de libros

- [x] 3.1 Dibujar la tabla de libros (ID, titulo, autor, ISBN, ejemplares, disponibles) con estado vacio «sin registros»; verificar con pruebas de buffer con cero y varios libros.
- [x] 3.2 Implementar el formulario de alta de libro y conectarlo a `catalogo_registrar`; verificar que un alta valida aparece en la tabla y que un ISBN duplicado muestra el error y no agrega filas.
- [x] 3.3 Implementar el formulario de modificacion conectado a `catalogo_modificar`; verificar que los cambios se reflejan en la tabla y que los errores se muestran en la zona de mensajes.
- [x] 3.4 Implementar la baja con confirmacion conectada a `catalogo_eliminar`; verificar que un libro con prestamos no se elimina y muestra el error del nucleo.

## 4. Gestion de personas

- [x] 4.1 Dibujar la tabla de personas (Codigo, Nombre y Estado para estudiantes; Codigo, Nombre y Cargo para empleados) con filtro estudiantes/empleados/todos y estado vacio; verificar con pruebas de buffer para cada filtro.
- [x] 4.2 Implementar el alta de estudiante y empleado conectada a `personas_registrar_estudiante` y `personas_registrar_empleado`; verificar que un identificador duplicado muestra el error y no crea la persona.
- [x] 4.3 Implementar modificacion/desactivacion y baja conectadas a `personas_modificar` y `personas_eliminar`; verificar que una persona con prestamos activos no se elimina.

## 5. Prestamos y devoluciones

- [x] 5.1 Dibujar la tabla de prestamos (ID, libro, estudiante, prestamo, vence, estado calculado) con estado vacio; verificar con datos de prueba que un prestamo vencido muestra VENCIDO, uno cerrado DEVUELTO y uno vigente ACTIVO.
- [x] 5.2 Implementar los filtros `T`/`A`/`V` y su indicador en la cabecera; verificar que cada filtro muestra exactamente los prestamos que devuelve el nucleo.
- [x] 5.3 Implementar el recuadro de devolucion (`D` Devolver, ID y fecha, `Enter`/`Esc`) conectado a `prestamos_devolver`; verificar una devolucion exitosa, una fecha invalida y una cancelacion.
- [x] 5.4 Implementar el formulario de nuevo prestamo (ID Libro, ID Estudiante, ID Empleado, Fecha prestamo, Fecha vence) conectado a `prestamos_registrar`; verificar un alta exitosa, un libro sin disponibilidad, un vencimiento no posterior al prestamo y el rechazo cuando se informan ambos IDs de persona o ninguno.

## 6. Persistencia, integracion y documentacion

- [x] 6.1 Cargar `data/biblioteca.json` al arrancar y manejar archivo ausente o invalido sin sobrescribirlo; verificar con un archivo corrupto temporal que se muestra el error y el archivo queda intacto.
- [x] 6.2 Implementar el guardado con `S`/opcion Guardar y la confirmacion al salir con cambios pendientes; verificar que el archivo se crea o actualiza y que `Q` con cambios pide confirmacion.
- [x] 6.3 Ejecutar `make test` con toda la suite (nucleo y TUI) y `openspec validate "biblioteca-tui" --strict`; verificar que ambos comandos terminan con exito.
- [x] 6.4 Documentar en `README.md` como compilar y ejecutar la TUI, las teclas disponibles y la limitacion de terminales Windows sin soporte ANSI; verificar que los comandos documentados funcionan tal cual.

## Workflow follow-up

- Archivar el cambio cuando la revision del proyecto lo apruebe.
