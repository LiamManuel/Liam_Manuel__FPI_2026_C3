# biblioteca/tui Specification

## Purpose

Interfaz de terminal de 80x24 para operar la biblioteca (libros, personas, prestamos y devoluciones) sobre el nucleo existente, sin duplicar sus reglas de negocio.

## Requirements

### Requirement: Tamano minimo de terminal

La TUI SHALL dibujarse en un area de al menos 80 columnas por 24 filas. Si la terminal es menor, SHALL mostrar un aviso con el tamano requerido y el actual, y SHALL dejar de dibujar la interfaz hasta que la terminal alcance el minimo.

#### Scenario: Terminal demasiado pequena

- **WHEN** la terminal mide menos de 80x24
- **THEN** se muestra un aviso indicando el tamano minimo y el actual, sin dibujar las pantallas

#### Scenario: Terminal suficiente

- **WHEN** la terminal mide al menos 80x24
- **THEN** se dibuja la pantalla activa completa dentro de ese area

### Requirement: Pantalla principal con resumen general

La pantalla principal SHALL mostrar el titulo «Sistema de biblioteca», la fecha actual en formato `YYYY-MM-DD`, el menu lateral (Libros, Estudiantes, Empleados, Prestamos, Guardar/Salir), el resumen general y la ruta del archivo de datos. El resumen SHALL incluir libros registrados, ejemplares disponibles, prestamos activos y prestamos vencidos, calculados a partir del estado cargado y de la fecha de hoy.

#### Scenario: Resumen con datos cargados

- **WHEN** se abre la aplicacion con una biblioteca que tiene libros, ejemplares y prestamos
- **THEN** el resumen muestra los totales de libros registrados, ejemplares disponibles, prestamos activos y prestamos vencidos

#### Scenario: Biblioteca vacia

- **WHEN** no hay datos cargados
- **THEN** el resumen muestra cero en todos los contadores y la ruta del archivo de datos

### Requirement: Navegacion por teclado

La TUI SHALL permitir moverse con las flechas arriba/abajo, entrar con `Enter`, y volver o cancelar con `Esc`. La opcion seleccionada del menu SHALL resaltarse visualmente.

#### Scenario: Mover la seleccion

- **WHEN** el usuario pulsa la flecha abajo en el menu
- **THEN** la seleccion pasa a la siguiente opcion y se resalta

#### Scenario: Entrar a una seccion

- **WHEN** el usuario pulsa `Enter` sobre una opcion del menu
- **THEN** se abre la pantalla correspondiente

#### Scenario: Volver al menu

- **WHEN** el usuario pulsa `Esc` en una pantalla secundaria
- **THEN** se vuelve a la pantalla principal

### Requirement: Listado de libros

La pantalla de libros SHALL mostrar una tabla con ID, titulo, autor, ISBN, ejemplares totales y ejemplares disponibles de cada libro. Cuando no haya libros SHALL mostrar «sin registros». Los ejemplares disponibles SHALL calcularse con el nucleo, no almacenarse en la TUI.

#### Scenario: Libros con existencias

- **WHEN** hay libros registrados
- **THEN** cada fila muestra sus datos y sus ejemplares disponibles calculados

#### Scenario: Catalogo vacio

- **WHEN** no hay libros registrados
- **THEN** la tabla muestra «sin registros»

### Requirement: Gestion de libros desde la TUI

La pantalla de libros SHALL permitir dar de alta, modificar y eliminar libros mediante formularios, delegando la validacion en el nucleo. Los errores del nucleo SHALL mostrarse en la zona de mensajes y SHALL conservar el estado sin cambios.

#### Scenario: Alta valida

- **WHEN** el usuario completa un formulario de alta con datos validos
- **THEN** el libro aparece en la tabla y se muestra un mensaje de exito

#### Scenario: Alta rechazada

- **WHEN** el nucleo rechaza el alta (por ejemplo, ISBN duplicado o titulo vacio)
- **THEN** se muestra el mensaje de error y no se agrega ningun libro

#### Scenario: Baja con referencias

- **WHEN** el usuario intenta eliminar un libro con prestamos asociados
- **THEN** se muestra el error del nucleo y el libro permanece

### Requirement: Listado de personas

La pantalla de personas SHALL mostrar estudiantes y empleados en una tabla con las columnas Codigo, Nombre y Estado para estudiantes, o Codigo, Nombre y Cargo para empleados, con un filtro para alternar entre estudiantes, empleados o todos. El Estado SHALL indicar activo o inactivo. Cuando no haya personas SHALL mostrar «sin registros».

#### Scenario: Alternar el filtro

- **WHEN** el usuario filtra por estudiantes
- **THEN** solo se muestran las personas de tipo estudiante

#### Scenario: Sin personas

- **WHEN** no hay personas registradas
- **THEN** la tabla muestra «sin registros»

### Requirement: Gestion de personas desde la TUI

La pantalla de personas SHALL permitir registrar estudiantes y empleados, modificarlos y darlos de baja o desactivarlos, delegando la validacion en el nucleo. Un identificador duplicado o una persona con prestamos activos SHALL producir el mensaje de error del nucleo sin modificar el estado.

#### Scenario: Registro de estudiante

- **WHEN** el usuario registra un estudiante con matricula y nombre validos
- **THEN** el estudiante aparece en la tabla como activo

#### Scenario: Identificador duplicado

- **WHEN** el usuario registra una persona con un identificador ya existente
- **THEN** se muestra el error y no se crea la persona

### Requirement: Tabla de prestamos y devoluciones

La pantalla de prestamos SHALL mostrar una tabla con ID, libro, estudiante, fecha de prestamo, fecha de vencimiento y estado. El estado SHALL ser DEVUELTO si el prestamo tiene devolucion, VENCIDO si sigue activo y su vencimiento es anterior a hoy, o ACTIVO en otro caso. Cuando no haya prestamos SHALL mostrar «sin registros».

#### Scenario: Prestamo vencido

- **WHEN** un prestamo activo tiene fecha de vencimiento anterior a hoy
- **THEN** la fila muestra el estado VENCIDO

#### Scenario: Prestamo devuelto

- **WHEN** un prestamo tiene fecha de devolucion
- **THEN** la fila muestra el estado DEVUELTO

#### Scenario: Sin prestamos

- **WHEN** no hay prestamos registrados
- **THEN** la tabla muestra «sin registros»

### Requirement: Filtros de prestamos

La pantalla de prestamos SHALL permitir filtrar entre Todos, Activos y Vencidos con las teclas `T`, `A` y `V`. El filtro activo SHALL indicarse en la cabecera de la tabla.

#### Scenario: Filtrar vencidos

- **WHEN** el usuario pulsa `V`
- **THEN** solo se muestran los prestamos activos con vencimiento anterior a hoy

#### Scenario: Filtrar activos

- **WHEN** el usuario pulsa `A`
- **THEN** solo se muestran los prestamos sin devolucion

#### Scenario: Volver a todos

- **WHEN** el usuario pulsa `T`
- **THEN** se muestran todos los prestamos

### Requirement: Registro de devoluciones

La pantalla de prestamos SHALL abrir un recuadro de devolucion al pulsar `D` (Devolver), solicitando el ID del prestamo y la fecha de devolucion en formato `YYYY-MM-DD`, con `Enter` para confirmar y `Esc` para cancelar. La devolucion SHALL delegarse en el nucleo y sus errores se SHALL mostrar en la zona de mensajes.

#### Scenario: Devolucion exitosa

- **WHEN** el usuario introduce un ID de prestamo activo y una fecha valida
- **THEN** el prestamo pasa a DEVUELTO y se muestra un mensaje de exito

#### Scenario: Fecha invalida

- **WHEN** la fecha introducida no es una fecha valida o es anterior al prestamo
- **THEN** se muestra el error y el prestamo sigue activo

#### Scenario: Cancelar

- **WHEN** el usuario pulsa `Esc` en el recuadro de devolucion
- **THEN** se cierra el recuadro sin cambios

### Requirement: Registro de nuevo prestamo

La pantalla de nuevo prestamo SHALL solicitar los cinco campos ID Libro, ID Estudiante, ID Empleado, Fecha prestamo y Fecha vence en formato `YYYY-MM-DD`, con `Enter` para confirmar y `Esc` para cancelar. El usuario SHALL informar exactamente uno de ID Estudiante o ID Empleado, que determina la persona del prestamo.

#### Scenario: Prestamo exitoso

- **WHEN** el usuario introduce un libro con disponibilidad, exactamente un ID de estudiante o de empleado activo y fechas validas
- **THEN** el prestamo aparece en la tabla y se muestra un mensaje de exito

#### Scenario: Campos de persona incompletos o duplicados

- **WHEN** el usuario deja vacios ambos IDs de persona o informa estudiante y empleado a la vez
- **THEN** se muestra un error y no se registra el prestamo

#### Scenario: Sin disponibilidad

- **WHEN** el libro no tiene ejemplares disponibles
- **THEN** se muestra el error del nucleo y no se registra el prestamo

#### Scenario: Vencimiento invalido

- **WHEN** la fecha de vencimiento no es posterior a la fecha de prestamo
- **THEN** se muestra el error y no se registra el prestamo

#### Scenario: IDs inexistentes

- **WHEN** el ID de libro o el ID de persona no existen en la biblioteca
- **THEN** se muestra el error del nucleo y no se registra el prestamo

### Requirement: Zona de mensajes

Cada pantalla SHALL incluir una zona de mensajes al pie para mostrar errores del nucleo, confirmaciones y pistas de teclado. Los mensajes de error SHALL permanecer visibles hasta la siguiente accion del usuario.

#### Scenario: Mostrar un error

- **WHEN** una operacion es rechazada por el nucleo
- **THEN** el mensaje de error aparece en la zona de mensajes de la pantalla

#### Scenario: Limpiar el mensaje

- **WHEN** el usuario realiza una nueva accion
- **THEN** el mensaje anterior se reemplaza por el resultado de la nueva accion

### Requirement: Guardar y salir

La TUI SHALL guardar el estado en `data/biblioteca.json` al elegir Guardar o pulsar `S`, mostrando el resultado en la zona de mensajes. Al salir con `Q` SHALL hacerlo directamente si no hay cambios pendientes y, si los hay, SHALL pedir confirmacion antes de descartar.

#### Scenario: Guardar

- **WHEN** el usuario pulsa `S`
- **THEN** se persiste el estado y se muestra un mensaje de exito o el error de escritura

#### Scenario: Salir con cambios pendientes

- **WHEN** el usuario pulsa `Q` habiendo cambios sin guardar
- **THEN** se pide confirmacion antes de descartar los cambios

#### Scenario: Salir sin cambios

- **WHEN** el usuario pulsa `Q` sin cambios pendientes
- **THEN** la aplicacion termina

### Requirement: Carga inicial de datos

Al arrancar, la TUI SHALL cargar el estado desde `data/biblioteca.json`. Si el archivo no existe SHALL iniciar con una biblioteca vacia; si el archivo es invalido SHALL mostrar el error del nucleo y no sobrescribirlo.

#### Scenario: Archivo ausente

- **WHEN** no existe `data/biblioteca.json`
- **THEN** la aplicacion inicia vacia y lo indica en la zona de mensajes

#### Scenario: Archivo invalido

- **WHEN** el archivo existe pero no es un JSON valido de la biblioteca
- **THEN** se muestra el error y los datos del archivo no se modifican
