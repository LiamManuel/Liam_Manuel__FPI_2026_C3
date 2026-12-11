# biblioteca/prestamos Specification

## Purpose

Permite prestar ejemplares de libros a estudiantes y empleados, registrar sus devoluciones y determinar qué préstamos están activos o vencidos usando fechas en formato `YYYY-MM-DD`.

## Requirements

### Requirement: Registro de préstamos

El sistema SHALL permitir registrar un préstamo indicando libro, persona, fecha de préstamo y fecha de vencimiento. Solo MUST permitirse cuando el libro exista, la persona exista y esté activa, haya al menos un ejemplar disponible y las dos fechas sean válidas con vencimiento posterior a la fecha de préstamo.

#### Scenario: Préstamo exitoso
- **WHEN** se presta un libro con disponibilidad a una persona activa con fechas válidas y vencimiento posterior
- **THEN** el préstamo queda registrado como activo y la disponibilidad del libro disminuye en 1

#### Scenario: Libro sin disponibilidad
- **WHEN** se intenta prestar un libro cuyos ejemplares están todos prestados
- **THEN** el préstamo se rechaza por falta de disponibilidad y no se crea ningún registro

#### Scenario: Persona inactiva
- **WHEN** se intenta prestar un libro a una persona desactivada
- **THEN** el préstamo se rechaza y no se crea ningún registro

#### Scenario: Persona o libro inexistente
- **WHEN** se intenta registrar un préstamo con un identificador de libro o de persona que no existe
- **THEN** el préstamo se rechaza y no se crea ningún registro

#### Scenario: Vencimiento no posterior
- **WHEN** se intenta registrar un préstamo cuya fecha de vencimiento es igual o anterior a la fecha de préstamo
- **THEN** el préstamo se rechaza y no se crea ningún registro

### Requirement: Validación estricta de fechas

El sistema SHALL aceptar fechas únicamente en el formato `YYYY-MM-DD`, con año de cuatro dígitos, mes y día de dos dígitos. La fecha MUST corresponder a un día real del calendario, incluyendo la validación de años bisiestos. Cualquier fecha inválida MUST rechazarse sin modificar los datos.

#### Scenario: Fecha válida
- **WHEN** se registra un préstamo con fecha `2026-02-28`
- **THEN** la fecha se acepta y se conserva exactamente con ese formato

#### Scenario: Día inexistente en el mes
- **WHEN** se intenta usar `2026-02-30` como fecha
- **THEN** la operación se rechaza por fecha inválida

#### Scenario: Formato incorrecto
- **WHEN** se intenta usar `2026-2-8` o `08/02/2026` como fecha
- **THEN** la operación se rechaza por formato de fecha inválido

#### Scenario: Año bisiesto
- **WHEN** se usa `2024-02-29` como fecha
- **THEN** la fecha se acepta por ser un día real de un año bisiesto

#### Scenario: Año no bisiesto
- **WHEN** se usa `2025-02-29` como fecha
- **THEN** la fecha se rechaza por no existir en ese año

### Requirement: Devolución de préstamos

El sistema SHALL permitir registrar la devolución de un préstamo activo indicando una fecha de devolución válida. La devolución MUST registrarse una sola vez por préstamo, la fecha de devolución MUST NOT ser anterior a la fecha de préstamo y la disponibilidad del libro MUST restaurarse.

#### Scenario: Devolución exitosa
- **WHEN** se devuelve un préstamo activo con una fecha válida no anterior al préstamo
- **THEN** el préstamo queda cerrado con su fecha de devolución y la disponibilidad del libro aumenta en 1

#### Scenario: Devolución duplicada
- **WHEN** se intenta devolver un préstamo que ya tiene fecha de devolución
- **THEN** la operación se rechaza y el préstamo no cambia

#### Scenario: Fecha de devolución anterior al préstamo
- **WHEN** se intenta devolver un préstamo con una fecha anterior a su fecha de préstamo
- **THEN** la operación se rechaza y el préstamo permanece activo

#### Scenario: Devolución de préstamo inexistente
- **WHEN** se intenta devolver un identificador de préstamo que no existe
- **THEN** la operación se rechaza con un error de préstamo no encontrado

### Requirement: Consulta de préstamos

El sistema SHALL permitir listar los préstamos registrados y filtrarlos por persona, por libro o por estado activo/cerrado. Cada préstamo MUST mostrar libro, persona, fecha de préstamo, fecha de vencimiento, fecha de devolución cuando exista y si está vencido.

#### Scenario: Filtro por persona
- **WHEN** se listan los préstamos de una persona
- **THEN** solo aparecen los préstamos asociados a esa persona

#### Scenario: Filtro por libro
- **WHEN** se listan los préstamos de un libro
- **THEN** solo aparecen los préstamos asociados a ese libro

#### Scenario: Filtro por estado activo
- **WHEN** se listan los préstamos activos
- **THEN** no aparecen los préstamos que ya tienen fecha de devolución

### Requirement: Detección de préstamos vencidos

El sistema SHALL considerar vencido un préstamo que no tenga fecha de devolución y cuya fecha de vencimiento sea anterior a la fecha actual. El estado de vencimiento MUST calcularse al consultar y MUST NOT almacenarse como un campo editable.

#### Scenario: Préstamo vencido
- **WHEN** se consulta un préstamo activo con vencimiento anterior a la fecha actual
- **THEN** el préstamo se muestra como vencido

#### Scenario: Préstamo devuelto no vencido
- **WHEN** se consulta un préstamo que fue devuelto después de su vencimiento
- **THEN** el préstamo se muestra como cerrado y no como vencido

#### Scenario: Préstamo vigente
- **WHEN** se consulta un préstamo activo con vencimiento igual o posterior a la fecha actual
- **THEN** el préstamo no se muestra como vencido
