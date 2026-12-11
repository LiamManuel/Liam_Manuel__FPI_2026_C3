# biblioteca/persistencia Specification

## Purpose

Conserva el estado completo de la biblioteca entre ejecuciones en un único archivo JSON de texto plano y lo guarda de forma atómica para evitar pérdida o corrupción de datos.

## Requirements

### Requirement: Carga del estado al iniciar

El sistema SHALL cargar libros, personas y préstamos desde `data/biblioteca.json` al iniciar. Si el archivo no existe, el sistema MUST iniciar con un estado vacío. Si el archivo existe pero no es JSON válido o no cumple el esquema esperado, el sistema MUST informar un error y MUST NOT sobrescribir el archivo.

#### Scenario: Archivo existente y válido
- **WHEN** el sistema inicia con un archivo `data/biblioteca.json` válido
- **THEN** se cargan todos los libros, personas y préstamos guardados

#### Scenario: Archivo ausente
- **WHEN** el sistema inicia sin archivo de datos
- **THEN** inicia con catálogo, personas y préstamos vacíos y sin error

#### Scenario: Archivo corrupto
- **WHEN** el sistema inicia con un archivo que no es JSON válido
- **THEN** informa un error de carga y no modifica el archivo existente

#### Scenario: Esquema inválido
- **WHEN** el archivo contiene JSON válido pero le faltan campos obligatorios o tiene tipos incorrectos
- **THEN** informa un error de esquema y no modifica el archivo existente

### Requirement: Guardado atómico

El sistema SHALL guardar el estado completo escribiendo primero en un archivo temporal `.tmp` en el mismo directorio y luego renombrándolo a `data/biblioteca.json`. Si la escritura o el renombrado fallan, el archivo anterior MUST permanecer intacto y el error MUST informarse.

#### Scenario: Guardado exitoso
- **WHEN** se guarda el estado con datos válidos
- **THEN** `data/biblioteca.json` contiene el estado completo y no queda un archivo temporal pendiente

#### Scenario: Fallo durante la escritura
- **WHEN** ocurre un error al escribir el archivo temporal
- **THEN** el archivo `data/biblioteca.json` anterior permanece sin cambios y se informa el error

#### Scenario: Directorio de datos ausente
- **WHEN** el directorio `data/` no existe al guardar
- **THEN** el sistema lo crea antes de escribir o informa un error claro sin dejar archivos parciales

### Requirement: Integridad del estado cargado

El sistema SHALL validar al cargar que cada préstamo referencie un libro y una persona existentes, que las fechas almacenadas sean válidas en formato `YYYY-MM-DD` y que los ejemplares totales sean mayores o iguales a 1. Si la integridad se incumple, el sistema MUST rechazar la carga e informar el problema sin modificar el archivo.

#### Scenario: Referencia a libro inexistente
- **WHEN** el archivo contiene un préstamo cuyo libro no existe
- **THEN** la carga se rechaza con un error de integridad

#### Scenario: Referencia a persona inexistente
- **WHEN** el archivo contiene un préstamo cuya persona no existe
- **THEN** la carga se rechaza con un error de integridad

#### Scenario: Fecha inválida almacenada
- **WHEN** el archivo contiene una fecha con formato o valor inválido
- **THEN** la carga se rechaza con un error de fecha

### Requirement: Conservación de identificadores

El sistema SHALL conservar los identificadores internos de libros, personas y préstamos al guardar y cargar. Los identificadores nuevos MUST ser mayores que cualquier identificador ya usado y MUST NOT reutilizarse después de una baja.

#### Scenario: Identificadores tras recargar
- **WHEN** se guarda el estado y se vuelve a cargar
- **THEN** cada libro, persona y préstamo conserva su identificador interno

#### Scenario: Nuevo identificador tras baja
- **WHEN** se elimina el registro con el identificador interno más alto y se crea uno nuevo
- **THEN** el nuevo registro recibe un identificador mayor que el eliminado, sin reutilizarlo

### Requirement: Viaje de ida y vuelta del estado

El sistema SHALL permitir guardar el estado y volver a cargarlo obteniendo la misma información observable: libros, personas, préstamos, fechas y disponibilidad calculada.

#### Scenario: Ida y vuelta completa
- **WHEN** se guarda un estado con libros, personas, préstamos activos y devueltos, y luego se carga
- **THEN** todos los registros y la disponibilidad calculada coinciden con el estado guardado

#### Scenario: Estado vacío
- **WHEN** se guarda un estado sin registros y luego se carga
- **THEN** el sistema queda con catálogo, personas y préstamos vacíos sin errores
