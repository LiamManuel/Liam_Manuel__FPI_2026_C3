# biblioteca/personas Specification

## Purpose

Permite registrar y mantener a los estudiantes y empleados que pueden solicitar préstamos, con un identificador único, su tipo y su estado de actividad.

## Requirements

### Requirement: Registro de estudiantes

El sistema SHALL permitir registrar un estudiante con matrícula, nombre y estado activo inicial. La matrícula MUST ser única entre todas las personas registradas y el nombre MUST ser no vacío.

#### Scenario: Registro exitoso de estudiante
- **WHEN** se registra un estudiante con matrícula única y nombre válido
- **THEN** la persona queda registrada como estudiante y activa con un identificador interno nuevo

#### Scenario: Matrícula duplicada
- **WHEN** se intenta registrar un estudiante con una matrícula ya usada por otra persona
- **THEN** el registro se rechaza y no se crea la persona

#### Scenario: Nombre vacío
- **WHEN** se intenta registrar un estudiante con nombre vacío
- **THEN** el registro se rechaza y no se crea la persona

### Requirement: Registro de empleados

El sistema SHALL permitir registrar un empleado con código de empleado, nombre y estado activo inicial. El código MUST ser único entre todas las personas registradas y el nombre MUST ser no vacío.

#### Scenario: Registro exitoso de empleado
- **WHEN** se registra un empleado con código único y nombre válido
- **THEN** la persona queda registrada como empleado y activa con un identificador interno nuevo

#### Scenario: Código duplicado entre tipos
- **WHEN** se intenta registrar un empleado con un código igual a la matrícula de un estudiante o al código de otro empleado
- **THEN** el registro se rechaza porque el identificador ya está en uso

### Requirement: Consulta de personas

El sistema SHALL permitir listar todas las personas registradas y consultar una persona por su identificador interno. Cada resultado MUST indicar el tipo de persona, su identificador visible, su nombre y si está activa.

#### Scenario: Listado de personas
- **WHEN** se listan las personas registradas con estudiantes y empleados
- **THEN** cada entrada muestra tipo, identificador visible, nombre y estado

#### Scenario: Identificador interno inexistente
- **WHEN** se consulta un identificador interno que no corresponde a ninguna persona
- **THEN** la consulta devuelve un error de persona no encontrada

### Requirement: Modificación de personas

El sistema SHALL permitir modificar el nombre, el identificador visible y el estado activo de una persona existente. Un identificador visible modificado MUST seguir siendo único entre todas las personas.

#### Scenario: Modificación exitosa
- **WHEN** se modifica el nombre o el identificador visible de una persona con datos válidos y únicos
- **THEN** los nuevos datos quedan guardados y el identificador interno no cambia

#### Scenario: Identificador visible en uso
- **WHEN** se intenta asignar a una persona un identificador visible que ya pertenece a otra persona
- **THEN** la modificación se rechaza y la persona conserva sus datos anteriores

### Requirement: Baja y desactivación de personas

El sistema SHALL permitir eliminar una persona solo si no tiene préstamos asociados, activos o históricos. Una persona con préstamos asociados MUST poder desactivarse en lugar de eliminarse. Una persona desactivada MUST NOT poder recibir nuevos préstamos.

#### Scenario: Baja sin préstamos
- **WHEN** se elimina una persona sin préstamos asociados
- **THEN** la persona deja de aparecer en el listado

#### Scenario: Baja con préstamos asociados
- **WHEN** se intenta eliminar una persona que tiene préstamos registrados
- **THEN** la baja se rechaza y la persona permanece registrada

#### Scenario: Desactivación de persona
- **WHEN** se marca como inactiva una persona existente
- **THEN** su estado pasa a inactiva y no puede recibir nuevos préstamos
