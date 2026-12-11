# Diseño: biblioteca-mvp

## Contexto

El repositorio solo contiene el scaffold de OpenSpec; no hay código ni convenciones previas. La motivación está en `proposal.md`. Las restricciones que condicionan el diseño son:

- C11 puro, sin C++ y sin dependencias externas salvo cJSON vendorizado.
- Compilación con `gcc -std=c11 -Wall -Wextra -Werror` mediante `Makefile`, en MSYS2/UCRT64 (Windows) o WSL.
- Persistencia en un único `data/biblioteca.json` de texto plano con guardado atómico.
- Fechas estrictas `YYYY-MM-DD` y disponibilidad calculada.
- Pruebas ejecutables sin TUI y deterministas.
- La TUI 80x24 se implementará después, cuando existan y se aprueben los bocetos en `docs/bocetos/`; el núcleo no debe depender de ella.

## Objetivos / No objetivos

**Objetivos:**

- Separar dominio, persistencia y presentación para que la futura TUI consuma una API estable.
- Hacer que las reglas de negocio sean verificables con pruebas automatizadas sin terminal interactiva.
- Evitar pérdida de datos ante fallos de escritura o archivos corruptos.
- Mantener identificadores estables y no reutilizables.
- Lograr una compilación limpia con `-Wall -Wextra -Werror` en GCC.

**No objetivos:**

- TUI, PDCurses/ncurses, manejo de teclas o pantallas de 80x24.
- Multiusuario, concurrencia, bloqueos de archivo o acceso por red.
- Base de datos relacional, ORM o migraciones de esquema.
- Multas, reservas, autenticación, roles o auditoría.
- Ejemplares individuales con código de barras: el MVP cuenta ejemplares por libro.
- Compatibilidad con datos de versiones anteriores: es un proyecto nuevo.

## Decisiones

### 1. Arquitectura en capas y API pública

Se organiza el código en tres capas:

- **Dominio** (`catalogo`, `personas`, `prestamos`, `fecha`): reglas y validaciones, sin E/S de archivos ni terminal.
- **Persistencia** (`persistencia`): carga/guardado JSON y validación de integridad.
- **Pruebas** (`tests/`): binario de pruebas que usa la API pública y un runner de línea de comandos.

El estado agregado vive en una estructura `Biblioteca` con arreglos dinámicos de libros, personas y préstamos, más los contadores de identificadores y la ruta del archivo de datos. La ruta es configurable para que las pruebas usen directorios temporales.

Se descartó una API con estado global: complica las pruebas, impide tener dos instancias en un mismo proceso y acopla la persistencia al dominio.

### 2. Arreglos dinámicos tipados

Cada colección usa una estructura del tipo `LibroArreglo { Libro *datos; size_t cantidad; size_t capacidad; }` con operaciones comunes: reservar con crecimiento al doble (`realloc`), agregar, eliminar conservando el orden (`memmove`) y liberar (`free`). Se descartó un vector genérico con `void *` porque en C11 obliga a conversiones y cálculos de tamaño propensos a errores; se acepta algo de repetición a cambio de seguridad de tipos.

Los campos de texto (`titulo`, `autor`, `isbn`, `nombre`, `identificador`) usan arreglos de tamaño fijo con límites documentados y validación de longitud. Se descartaron cadenas dinámicas por registro para reducir el riesgo de fugas y simplificar la serialización; si en el futuro se necesitan textos largos, se puede migrar a `char *` con una capa de propiedad clara.

Las fechas se representan con una estructura `Fecha { int anio; int mes; int dia; }`, no como texto. El parseo y formateo canónicos se hacen en un solo módulo, las comparaciones son numéricas y la serialización JSON usa siempre `YYYY-MM-DD`. Se descartó guardar la fecha como cadena porque repetiría la validación en cada comparación.

### 3. Errores explícitos, sin estado global

Las funciones de dominio devuelven un booleano de éxito y reciben un puntero a `Error { CodigoError codigo; char mensaje[256]; }`. Los códigos son un `enum` (por ejemplo, `ERROR_ISBN_DUPLICADO`, `ERROR_SIN_DISPONIBILIDAD`, `ERROR_FECHA_INVALIDA`, `ERROR_NO_ENCONTRADO`) para que las pruebas verifiquen la causa sin comparar textos. Se descartaron `errno`, mensajes por `stderr` dentro del dominio y códigos de retorno numéricos sueltos: el dominio no debe imprimir ni depender de la terminal.

### 4. Fechas y determinismo

`fecha_parsear` valida formato estricto (10 caracteres, guiones en posiciones 4 y 7, dígitos en el resto), rango de mes y día real según el mes y el año bisiesto. Las fechas se comparan con `(anio, mes, dia)`. Las funciones que necesitan "hoy" (detección de vencidos) reciben una `Fecha hoy` como parámetro; solo el ejecutable de pruebas o una futura TUI obtiene la fecha del sistema. Se descartó llamar a `time()` dentro del dominio porque haría las pruebas dependientes del reloj.

Se adopta la regla de que la fecha de vencimiento la proporciona quien registra el préstamo y debe ser posterior a la fecha de préstamo. No se impone un plazo fijo porque los requisitos no lo definen; queda como dato de entrada.

### 5. Disponibilidad y vencimiento derivados

La disponibilidad se calcula recorriendo los préstamos activos del libro: `ejemplares_totales - activos`. No se guarda ningún contador. El estado "vencido" se calcula al consultar: préstamo sin devolución y con vencimiento anterior a `hoy`. Se descartaron columnas/campos persistidos porque se desincronizan con devoluciones y fechas.

Un préstamo está activo mientras `fecha_devolucion` sea nula. Devolver un préstamo asigna la fecha y lo cierra; no se permite devolver dos veces. No se limita la cantidad de préstamos por persona porque el alcance no lo especifica; el límite efectivo es la disponibilidad del libro.

### 6. Integridad referencial y bajas

Las entidades se referencian por identificador interno (`libro_id`, `persona_id`) y los préstamos conservan referencias históricas. Por eso:

- Un libro o una persona con cualquier préstamo asociado (activo o histórico) no se elimina; la persona puede desactivarse.
- Reducir ejemplares por debajo de los préstamos activos se rechaza.
- Al cargar, se valida que toda referencia exista y que las fechas sean válidas; un archivo incoherente se rechaza completo.

Se descartaron borrados en cascada porque destruirían historial y dificultarían la auditoría básica.

### 7. Persistencia JSON con cJSON y guardado atómico

cJSON se vendoriza en `third_party/cJSON/` con su licencia MIT. Se descartaron un parser propio (más superficie de error), SQLite (fuera del alcance de texto plano) y depender de un paquete del sistema (no está garantizado en Windows).

Esquema versionado:

```json
{
  "version": 1,
  "siguiente_id_libro": 2,
  "siguiente_id_persona": 2,
  "siguiente_id_prestamo": 2,
  "libros": [
    { "id": 1, "titulo": "...", "autor": "...", "isbn": "...", "ejemplares_totales": 3 }
  ],
  "personas": [
    { "id": 1, "tipo": "estudiante", "identificador": "...", "nombre": "...", "activo": true }
  ],
  "prestamos": [
    {
      "id": 1,
      "libro_id": 1,
      "persona_id": 1,
      "fecha_prestamo": "2026-01-10",
      "fecha_vencimiento": "2026-01-24",
      "fecha_devolucion": null
    }
  ]
}
```

Reglas de serialización:

- UTF-8 sin BOM; `fecha_devolucion` se escribe como `null` si el préstamo está activo.
- Los contadores `siguiente_id_*` se guardan, pero al cargar se recalculan como `max(id) + 1` si el valor guardado es menor, para no reutilizar identificadores por datos manipulados.
- Los campos desconocidos se ignoran para permitir extensiones futuras; los campos obligatorios faltantes o con tipo incorrecto invalidan la carga.

Guardado:

1. Se serializa el estado completo en memoria.
2. Se escribe en `data/biblioteca.json.tmp` (mismo directorio) con `fopen("wb")`, se comprueba cada escritura y se hace `fflush` + sincronización a disco (`fsync` en POSIX, `_commit` en Windows).
3. Se reemplaza el archivo final con un shim de plataforma: `rename` en POSIX y `MoveFileEx` con `MOVEFILE_REPLACE_EXISTING` en Windows, porque `rename` de la CRT de Windows falla si el destino existe.
4. Si algo falla, se elimina el `.tmp` y se informa; el archivo anterior no se toca.
5. Si `data/` no existe, se crea antes de escribir (`_mkdir`/`mkdir`).

Se descartó escribir directamente sobre `biblioteca.json` porque un fallo a mitad dejaría el archivo truncado. Se descartó un diario de transacciones (journal) por complejidad innecesaria para un MVP de un solo proceso.

### 8. Concurrencia y bloqueo

Se asume un único proceso usando el archivo de datos a la vez. No se implementan bloqueos. Un segundo proceso concurrente podría pisar cambios; se documenta como limitación y se mitiga manteniendo el guardado atómico y rechazando cargas inválidas. Un bloqueo de archivo portable (por ejemplo, con `flock`/`LockFileEx`) queda fuera del MVP.

### 9. Estructura de archivos y compilación

```text
include/biblioteca/
  comun.h        # Error, CodigoError, utilidades de texto
  fecha.h
  modelo.h       # Libro, Persona, Prestamo, enums, arreglos
  biblioteca.h   # Estado agregado y ciclo de vida
  catalogo.h
  personas.h
  prestamos.h
  persistencia.h
src/
  fecha.c
  biblioteca.c
  catalogo.c
  personas.c
  prestamos.c
  persistencia.c
  plataforma.c   # shims de mkdir, reemplazo atómico y sincronización
tests/
  pruebas.h      # macros mínimas de aserción y registro
  main.c
  pruebas_fecha.c
  pruebas_catalogo.c
  pruebas_personas.c
  pruebas_prestamos.c
  pruebas_persistencia.c
third_party/cJSON/
data/.gitkeep
Makefile
```

Decisiones de construcción:

- `CC ?= gcc`, `CFLAGS ?= -std=c11 -Wall -Wextra -Werror -pedantic -g`, con `-Iinclude -Ithird_party/cJSON`.
- Objetos y biblioteca estática en `build/`; binario de pruebas en `bin/biblioteca-pruebas`.
- `make all` compila la biblioteca y las pruebas; `make test` ejecuta el binario y propaga el código de salida; `make clean` borra `build/` y `bin/`.
- `make test` no requiere TUI ni variables de entorno; cada prueba de persistencia usa su propio directorio temporal.
- Se compila también en WSL para detectar diferencias entre `rename` POSIX y Windows. No se incluye CI en este cambio.

Los identificadores de código se escriben en español sin acentos (`libro`, `prestamo`, `fecha_vencimiento`) para mantener consistencia con el dominio y evitar problemas de codificación en herramientas C. Los comentarios también van en español.

### 10. Estrategia de pruebas

Un runner propio minimalista (sin framework externo) registra pruebas por módulo, imprime `OK`/`FALLO` por caso y devuelve un código distinto de cero si alguna falla. Se cubren:

- Fechas: formatos inválidos, días por mes, bisiestos, comparaciones y formateo.
- Catálogo: altas, duplicados, modificaciones, límites de ejemplares, bajas y disponibilidad calculada.
- Personas: estudiantes, empleados, unicidad entre tipos, desactivación y bajas.
- Préstamos: disponibilidad, persona inactiva, fechas, devoluciones, doble devolución y vencimiento con `hoy` fijo.
- Persistencia: ida y vuelta, archivo ausente, JSON corrupto, esquema inválido, integridad referencial, contadores de identificadores y fallo de escritura con el archivo anterior intacto.

Se descartaron frameworks como Unity o CMocka para no agregar dependencias; las aserciones necesarias son simples. Las pruebas evitan depender de la hora real y de la TUI.

### 11. Ruta hacia la TUI (fase posterior)

La TUI se implementará en un cambio separado, después de aprobar `docs/bocetos/`. Consumirá únicamente los encabezados de `include/biblioteca/` y añadirá una capa de presentación (por ejemplo, `src/tui/`) con PDCurses en MSYS2/UCRT64 o ncurses en WSL. El núcleo no incluirá `curses.h`, `windows.h` ni código de dibujo; el shim `plataforma.c` queda limitado a operaciones de archivo.

## Riesgos / Compensaciones

- **Textos truncados por tamaños fijos** → validar longitud máxima al registrar y modificar, y devolver un error explícito en lugar de truncar en silencio.
- **Fugas de memoria en arreglos y en cJSON** → una única función de destrucción del estado, liberación de nodos y cadenas de cJSON, y pruebas con Valgrind en WSL como objetivo opcional.
- **Diferencias de `rename` y sincronización entre Windows y POSIX** → shim de plataforma probado en ambos entornos y prueba de fallo que verifica que el archivo anterior sigue intacto.
- **Archivo JSON manipulado o de otra versión** → validación estricta de tipos, referencias, fechas y contadores; rechazo sin sobrescribir.
- **Dos instancias concurrentes** → supuesto de un solo proceso documentado; el guardado atómico evita archivos truncados, aunque no evita la pérdida de la última escritura.
- **`-Werror` con compiladores distintos** → compilar y probar con GCC de MSYS2/UCRT64 y de WSL; evitar extensiones no estándar salvo en el shim de plataforma.
- **Reglas no especificadas (plazo de préstamo, límite por persona, ejemplares individuales)** → se documentan como supuestos y se mantienen fuera del MVP para no inventar comportamiento.

## Plan de migración

No aplica: es un proyecto nuevo sin datos ni código previos. La primera ejecución sin `data/biblioteca.json` inicia el estado vacío y el archivo se crea en el primer guardado. Como reversión basta con eliminar `build/`, `bin/` y el archivo de datos; no hay migraciones ni cambios de esquema previos.

## Preguntas abiertas

- El contenido exacto de la TUI y sus pantallas queda pendiente de los bocetos en `docs/bocetos/`; no afecta la API del núcleo ni este cambio.
