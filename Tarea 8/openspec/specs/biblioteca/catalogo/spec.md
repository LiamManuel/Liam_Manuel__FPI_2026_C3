# biblioteca/catalogo Specification

## Purpose

Permite mantener el inventario de libros de la biblioteca, consultarlos y conocer cuántos ejemplares están disponibles en función de los préstamos activos.

## Requirements

### Requirement: Registro de libros

El sistema SHALL permitir registrar un libro con identificador interno generado automáticamente, título, autor, ISBN y cantidad de ejemplares totales. El título, el autor y el ISBN MUST ser no vacíos, el ISBN MUST ser único en el catálogo y la cantidad de ejemplares MUST ser un entero mayor o igual a 1.

#### Scenario: Registro exitoso
- **WHEN** se registra un libro con título, autor, ISBN único y 3 ejemplares
- **THEN** el libro queda en el catálogo con un identificador nuevo y 3 ejemplares disponibles

#### Scenario: ISBN duplicado
- **WHEN** se intenta registrar un libro con un ISBN ya existente en el catálogo
- **THEN** el registro se rechaza con un error de ISBN duplicado y el catálogo no cambia

#### Scenario: Cantidad de ejemplares inválida
- **WHEN** se intenta registrar un libro con 0 ejemplares o con una cantidad negativa
- **THEN** el registro se rechaza y el catálogo no cambia

#### Scenario: Campos obligatorios vacíos
- **WHEN** se intenta registrar un libro con título, autor o ISBN vacío
- **THEN** el registro se rechaza con un error de campo obligatorio y el catálogo no cambia

### Requirement: Consulta del catálogo

El sistema SHALL permitir listar todos los libros registrados y consultar un libro por su identificador interno. Cada consulta MUST mostrar los datos del libro junto con sus ejemplares totales y su disponibilidad calculada.

#### Scenario: Catálogo vacío
- **WHEN** se lista el catálogo sin libros registrados
- **THEN** la consulta devuelve una lista vacía sin errores

#### Scenario: Consulta por identificador
- **WHEN** se consulta un libro existente por su identificador
- **THEN** se devuelven su título, autor, ISBN, ejemplares totales y disponibilidad

#### Scenario: Identificador inexistente
- **WHEN** se consulta un identificador de libro que no existe
- **THEN** la consulta devuelve un error de libro no encontrado

### Requirement: Modificación de libros

El sistema SHALL permitir modificar el título, el autor, el ISBN y los ejemplares totales de un libro existente, manteniendo las mismas validaciones del registro. Los ejemplares totales MUST poder reducirse solo hasta la cantidad de ejemplares actualmente prestados.

#### Scenario: Modificación exitosa
- **WHEN** se modifica el título y el autor de un libro existente con datos válidos
- **THEN** los nuevos datos quedan guardados y el identificador del libro no cambia

#### Scenario: Reducción por debajo de los prestados
- **WHEN** un libro tiene 2 ejemplares prestados y se intenta reducir sus ejemplares totales a 1
- **THEN** la modificación se rechaza y el libro conserva sus ejemplares anteriores

#### Scenario: ISBN de otro libro
- **WHEN** se intenta modificar un libro usando el ISBN de otro libro existente
- **THEN** la modificación se rechaza con un error de ISBN duplicado

### Requirement: Baja de libros

El sistema SHALL permitir eliminar un libro únicamente cuando ninguna referencia de préstamo, activa o histórica, apunte a ese libro. Si el libro tiene préstamos asociados, la baja MUST rechazarse.

#### Scenario: Baja exitosa
- **WHEN** se elimina un libro sin préstamos asociados
- **THEN** el libro deja de aparecer en el catálogo

#### Scenario: Baja con préstamos asociados
- **WHEN** se intenta eliminar un libro que tiene al menos un préstamo registrado
- **THEN** la baja se rechaza y el libro permanece en el catálogo

### Requirement: Disponibilidad calculada

La disponibilidad de un libro SHALL calcularse como sus ejemplares totales menos la cantidad de préstamos activos de ese libro. La disponibilidad MUST actualizarse de inmediato al registrar un préstamo o una devolución y MUST NOT almacenarse como un valor editable.

#### Scenario: Disponibilidad tras un préstamo
- **WHEN** un libro con 3 ejemplares y sin préstamos activos recibe un préstamo
- **THEN** su disponibilidad consultada es 2

#### Scenario: Disponibilidad tras una devolución
- **WHEN** un libro con 2 préstamos activos registra la devolución de uno de ellos
- **THEN** su disponibilidad consultada aumenta en 1

#### Scenario: Disponibilidad nunca negativa
- **WHEN** se consulta la disponibilidad de cualquier libro
- **THEN** el valor devuelto nunca es menor que 0
