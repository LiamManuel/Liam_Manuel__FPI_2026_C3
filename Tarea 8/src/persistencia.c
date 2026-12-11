#include "biblioteca/persistencia.h"

#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cJSON.h"
#include "plataforma.h"

static bool fallo_escritura_simulado = false;

void persistencia_simular_fallo_escritura(bool activar)
{
    fallo_escritura_simulado = activar;
}

static bool agregar_numero(cJSON *objeto, const char *clave, int valor, Error *error)
{
    if (cJSON_AddNumberToObject(objeto, clave, (double)valor) == NULL) {
        return error_establecer(error, ERROR_MEMORIA, "No fue posible construir el JSON de salida");
    }
    return true;
}

static bool agregar_texto(cJSON *objeto, const char *clave, const char *valor, Error *error)
{
    if (cJSON_AddStringToObject(objeto, clave, valor) == NULL) {
        return error_establecer(error, ERROR_MEMORIA, "No fue posible construir el JSON de salida");
    }
    return true;
}

static bool agregar_booleano(cJSON *objeto, const char *clave, bool valor, Error *error)
{
    if (cJSON_AddBoolToObject(objeto, clave, valor ? 1 : 0) == NULL) {
        return error_establecer(error, ERROR_MEMORIA, "No fue posible construir el JSON de salida");
    }
    return true;
}

static bool agregar_fecha(cJSON *objeto, const char *clave, Fecha fecha, Error *error)
{
    char texto[11];

    if (!fecha_formatear(fecha, texto, sizeof texto, error)) {
        return false;
    }
    return agregar_texto(objeto, clave, texto, error);
}

static cJSON *libro_a_json(const Libro *libro, Error *error)
{
    cJSON *objeto = cJSON_CreateObject();

    if (objeto == NULL) {
        error_establecer(error, ERROR_MEMORIA, "No fue posible construir el JSON de salida");
        return NULL;
    }
    if (!agregar_numero(objeto, "id", libro->id, error) || !agregar_texto(objeto, "titulo", libro->titulo, error) ||
        !agregar_texto(objeto, "autor", libro->autor, error) || !agregar_texto(objeto, "isbn", libro->isbn, error) ||
        !agregar_numero(objeto, "ejemplares_totales", libro->ejemplares_totales, error)) {
        cJSON_Delete(objeto);
        return NULL;
    }
    return objeto;
}

static cJSON *persona_a_json(const Persona *persona, Error *error)
{
    cJSON *objeto = cJSON_CreateObject();
    const char *tipo = persona->tipo == PERSONA_EMPLEADO ? "empleado" : "estudiante";

    if (objeto == NULL) {
        error_establecer(error, ERROR_MEMORIA, "No fue posible construir el JSON de salida");
        return NULL;
    }
    if (!agregar_numero(objeto, "id", persona->id, error) || !agregar_texto(objeto, "tipo", tipo, error) ||
        !agregar_texto(objeto, "identificador", persona->identificador, error) ||
        !agregar_texto(objeto, "nombre", persona->nombre, error) ||
        !agregar_booleano(objeto, "activo", persona->activo, error)) {
        cJSON_Delete(objeto);
        return NULL;
    }
    return objeto;
}

static cJSON *prestamo_a_json(const Prestamo *prestamo, Error *error)
{
    cJSON *objeto = cJSON_CreateObject();

    if (objeto == NULL) {
        error_establecer(error, ERROR_MEMORIA, "No fue posible construir el JSON de salida");
        return NULL;
    }
    if (!agregar_numero(objeto, "id", prestamo->id, error) ||
        !agregar_numero(objeto, "libro_id", prestamo->libro_id, error) ||
        !agregar_numero(objeto, "persona_id", prestamo->persona_id, error) ||
        !agregar_fecha(objeto, "fecha_prestamo", prestamo->fecha_prestamo, error) ||
        !agregar_fecha(objeto, "fecha_vencimiento", prestamo->fecha_vencimiento, error)) {
        cJSON_Delete(objeto);
        return NULL;
    }

    if (prestamo->tiene_devolucion) {
        if (!agregar_fecha(objeto, "fecha_devolucion", prestamo->fecha_devolucion, error)) {
            cJSON_Delete(objeto);
            return NULL;
        }
    } else if (cJSON_AddNullToObject(objeto, "fecha_devolucion") == NULL) {
        cJSON_Delete(objeto);
        error_establecer(error, ERROR_MEMORIA, "No fue posible construir el JSON de salida");
        return NULL;
    }
    return objeto;
}

static bool agregar_arreglo(cJSON *raiz, const char *clave, cJSON **salida, Error *error)
{
    cJSON *arreglo = cJSON_CreateArray();

    if (arreglo == NULL) {
        return error_establecer(error, ERROR_MEMORIA, "No fue posible construir el JSON de salida");
    }
    if (!cJSON_AddItemToObject(raiz, clave, arreglo)) {
        cJSON_Delete(arreglo);
        return error_establecer(error, ERROR_MEMORIA, "No fue posible construir el JSON de salida");
    }
    *salida = arreglo;
    return true;
}

static bool serializar(const Biblioteca *biblioteca, char **salida, Error *error)
{
    cJSON *raiz;
    cJSON *libros;
    cJSON *personas;
    cJSON *prestamos;
    size_t i;

    *salida = NULL;
    raiz = cJSON_CreateObject();
    if (raiz == NULL) {
        return error_establecer(error, ERROR_MEMORIA, "No fue posible construir el JSON de salida");
    }

    if (!agregar_numero(raiz, "version", BIBLIOTECA_VERSION_ESQUEMA, error) ||
        !agregar_numero(raiz, "siguiente_id_libro", biblioteca->siguiente_id_libro, error) ||
        !agregar_numero(raiz, "siguiente_id_persona", biblioteca->siguiente_id_persona, error) ||
        !agregar_numero(raiz, "siguiente_id_prestamo", biblioteca->siguiente_id_prestamo, error) ||
        !agregar_arreglo(raiz, "libros", &libros, error) ||
        !agregar_arreglo(raiz, "personas", &personas, error) ||
        !agregar_arreglo(raiz, "prestamos", &prestamos, error)) {
        cJSON_Delete(raiz);
        return false;
    }

    for (i = 0; i < biblioteca->libros.cantidad; i++) {
        cJSON *item = libro_a_json(&biblioteca->libros.datos[i], error);
        if (item == NULL) {
            cJSON_Delete(raiz);
            return false;
        }
        if (!cJSON_AddItemToArray(libros, item)) {
            cJSON_Delete(item);
            cJSON_Delete(raiz);
            return error_establecer(error, ERROR_MEMORIA, "No fue posible construir el JSON de salida");
        }
    }
    for (i = 0; i < biblioteca->personas.cantidad; i++) {
        cJSON *item = persona_a_json(&biblioteca->personas.datos[i], error);
        if (item == NULL) {
            cJSON_Delete(raiz);
            return false;
        }
        if (!cJSON_AddItemToArray(personas, item)) {
            cJSON_Delete(item);
            cJSON_Delete(raiz);
            return error_establecer(error, ERROR_MEMORIA, "No fue posible construir el JSON de salida");
        }
    }
    for (i = 0; i < biblioteca->prestamos.cantidad; i++) {
        cJSON *item = prestamo_a_json(&biblioteca->prestamos.datos[i], error);
        if (item == NULL) {
            cJSON_Delete(raiz);
            return false;
        }
        if (!cJSON_AddItemToArray(prestamos, item)) {
            cJSON_Delete(item);
            cJSON_Delete(raiz);
            return error_establecer(error, ERROR_MEMORIA, "No fue posible construir el JSON de salida");
        }
    }

    *salida = cJSON_PrintUnformatted(raiz);
    cJSON_Delete(raiz);
    if (*salida == NULL) {
        return error_establecer(error, ERROR_MEMORIA, "No fue posible imprimir el JSON de salida");
    }
    return true;
}

static bool json_obtener_entero(const cJSON *objeto, const char *clave, int *salida, Error *error)
{
    const cJSON *item = cJSON_GetObjectItemCaseSensitive(objeto, clave);
    double valor;

    if (!cJSON_IsNumber(item)) {
        return error_establecer(error, ERROR_JSON, "El JSON no cumple el esquema esperado");
    }
    valor = item->valuedouble;
    if (valor < (double)INT_MIN || valor > (double)INT_MAX || valor != (double)(int)valor) {
        return error_establecer(error, ERROR_JSON, "El JSON contiene un numero fuera de rango");
    }
    *salida = (int)valor;
    return true;
}

static const char *json_obtener_texto(const cJSON *objeto, const char *clave, Error *error)
{
    const cJSON *item = cJSON_GetObjectItemCaseSensitive(objeto, clave);

    if (!cJSON_IsString(item) || item->valuestring == NULL) {
        error_establecer(error, ERROR_JSON, "El JSON no cumple el esquema esperado");
        return NULL;
    }
    return item->valuestring;
}

static bool json_obtener_booleano(const cJSON *objeto, const char *clave, bool *salida, Error *error)
{
    const cJSON *item = cJSON_GetObjectItemCaseSensitive(objeto, clave);

    if (!cJSON_IsBool(item)) {
        return error_establecer(error, ERROR_JSON, "El JSON no cumple el esquema esperado");
    }
    *salida = cJSON_IsTrue(item) != 0;
    return true;
}

static bool json_obtener_arreglo(const cJSON *objeto, const char *clave, const cJSON **salida, Error *error)
{
    const cJSON *item = cJSON_GetObjectItemCaseSensitive(objeto, clave);

    if (!cJSON_IsArray(item)) {
        return error_establecer(error, ERROR_JSON, "El JSON no cumple el esquema esperado");
    }
    *salida = item;
    return true;
}

static bool libro_id_existe(const Biblioteca *biblioteca, int id)
{
    size_t i;

    for (i = 0; i < biblioteca->libros.cantidad; i++) {
        if (biblioteca->libros.datos[i].id == id) {
            return true;
        }
    }
    return false;
}

static bool persona_id_existe(const Biblioteca *biblioteca, int id)
{
    size_t i;

    for (i = 0; i < biblioteca->personas.cantidad; i++) {
        if (biblioteca->personas.datos[i].id == id) {
            return true;
        }
    }
    return false;
}

static bool prestamo_id_existe(const Biblioteca *biblioteca, int id)
{
    size_t i;

    for (i = 0; i < biblioteca->prestamos.cantidad; i++) {
        if (biblioteca->prestamos.datos[i].id == id) {
            return true;
        }
    }
    return false;
}

static bool parsear_libro(const cJSON *item, Biblioteca *biblioteca, Error *error)
{
    Libro libro;
    const char *titulo;
    const char *autor;
    const char *isbn;

    if (!cJSON_IsObject(item)) {
        return error_establecer(error, ERROR_JSON, "El JSON no cumple el esquema esperado");
    }
    if (!json_obtener_entero(item, "id", &libro.id, error)) {
        return false;
    }
    if (libro.id <= 0 || libro_id_existe(biblioteca, libro.id)) {
        return error_establecer(error, ERROR_INTEGRIDAD, "Los identificadores de libro no son coherentes");
    }
    titulo = json_obtener_texto(item, "titulo", error);
    if (titulo == NULL) {
        return false;
    }
    autor = json_obtener_texto(item, "autor", error);
    if (autor == NULL) {
        return false;
    }
    isbn = json_obtener_texto(item, "isbn", error);
    if (isbn == NULL) {
        return false;
    }
    if (!json_obtener_entero(item, "ejemplares_totales", &libro.ejemplares_totales, error)) {
        return false;
    }
    if (libro.ejemplares_totales < 1) {
        return error_establecer(error, ERROR_CANTIDAD_INVALIDA, "Los ejemplares totales deben ser al menos 1");
    }
    if (!texto_validar(titulo, BIBLIOTECA_TITULO_MAX, error) ||
        !texto_validar(autor, BIBLIOTECA_AUTOR_MAX, error) ||
        !texto_validar(isbn, BIBLIOTECA_ISBN_MAX, error)) {
        return false;
    }
    if (!texto_copiar(libro.titulo, sizeof libro.titulo, titulo, error) ||
        !texto_copiar(libro.autor, sizeof libro.autor, autor, error) ||
        !texto_copiar(libro.isbn, sizeof libro.isbn, isbn, error)) {
        return false;
    }
    return libro_arreglo_agregar(&biblioteca->libros, libro, error);
}

static bool parsear_persona(const cJSON *item, Biblioteca *biblioteca, Error *error)
{
    Persona persona;
    const char *tipo;
    const char *identificador;
    const char *nombre;

    if (!cJSON_IsObject(item)) {
        return error_establecer(error, ERROR_JSON, "El JSON no cumple el esquema esperado");
    }
    if (!json_obtener_entero(item, "id", &persona.id, error)) {
        return false;
    }
    if (persona.id <= 0 || persona_id_existe(biblioteca, persona.id)) {
        return error_establecer(error, ERROR_INTEGRIDAD, "Los identificadores de persona no son coherentes");
    }
    tipo = json_obtener_texto(item, "tipo", error);
    if (tipo == NULL) {
        return false;
    }
    if (strcmp(tipo, "estudiante") == 0) {
        persona.tipo = PERSONA_ESTUDIANTE;
    } else if (strcmp(tipo, "empleado") == 0) {
        persona.tipo = PERSONA_EMPLEADO;
    } else {
        return error_establecer(error, ERROR_INTEGRIDAD, "El tipo de persona almacenado no es valido");
    }
    identificador = json_obtener_texto(item, "identificador", error);
    if (identificador == NULL) {
        return false;
    }
    nombre = json_obtener_texto(item, "nombre", error);
    if (nombre == NULL) {
        return false;
    }
    if (!json_obtener_booleano(item, "activo", &persona.activo, error)) {
        return false;
    }
    if (!texto_validar(identificador, BIBLIOTECA_IDENTIFICADOR_MAX, error) ||
        !texto_validar(nombre, BIBLIOTECA_NOMBRE_MAX, error)) {
        return false;
    }
    if (!texto_copiar(persona.identificador, sizeof persona.identificador, identificador, error) ||
        !texto_copiar(persona.nombre, sizeof persona.nombre, nombre, error)) {
        return false;
    }
    return persona_arreglo_agregar(&biblioteca->personas, persona, error);
}

static bool parsear_fecha(const cJSON *objeto, const char *clave, Fecha *salida, Error *error)
{
    const cJSON *item = cJSON_GetObjectItemCaseSensitive(objeto, clave);

    if (!cJSON_IsString(item) || item->valuestring == NULL) {
        return error_establecer(error, ERROR_JSON, "El JSON no cumple el esquema esperado");
    }
    return fecha_parsear(item->valuestring, salida, error);
}

static bool parsear_prestamo(const cJSON *item, Biblioteca *biblioteca, Error *error)
{
    Prestamo prestamo;
    const cJSON *devolucion;

    if (!cJSON_IsObject(item)) {
        return error_establecer(error, ERROR_JSON, "El JSON no cumple el esquema esperado");
    }
    if (!json_obtener_entero(item, "id", &prestamo.id, error)) {
        return false;
    }
    if (prestamo.id <= 0 || prestamo_id_existe(biblioteca, prestamo.id)) {
        return error_establecer(error, ERROR_INTEGRIDAD, "Los identificadores de prestamo no son coherentes");
    }
    if (!json_obtener_entero(item, "libro_id", &prestamo.libro_id, error) ||
        !json_obtener_entero(item, "persona_id", &prestamo.persona_id, error)) {
        return false;
    }
    if (!parsear_fecha(item, "fecha_prestamo", &prestamo.fecha_prestamo, error) ||
        !parsear_fecha(item, "fecha_vencimiento", &prestamo.fecha_vencimiento, error)) {
        return false;
    }

    devolucion = cJSON_GetObjectItemCaseSensitive(item, "fecha_devolucion");
    if (devolucion == NULL) {
        return error_establecer(error, ERROR_JSON, "El JSON no cumple el esquema esperado");
    }
    if (cJSON_IsNull(devolucion)) {
        prestamo.tiene_devolucion = false;
        prestamo.fecha_devolucion.anio = 0;
        prestamo.fecha_devolucion.mes = 0;
        prestamo.fecha_devolucion.dia = 0;
    } else if (cJSON_IsString(devolucion) && devolucion->valuestring != NULL) {
        prestamo.tiene_devolucion = true;
        if (!fecha_parsear(devolucion->valuestring, &prestamo.fecha_devolucion, error)) {
            return false;
        }
    } else {
        return error_establecer(error, ERROR_JSON, "El JSON no cumple el esquema esperado");
    }

    return prestamo_arreglo_agregar(&biblioteca->prestamos, prestamo, error);
}

static bool validar_referencias(const Biblioteca *biblioteca, Error *error)
{
    size_t i;

    for (i = 0; i < biblioteca->prestamos.cantidad; i++) {
        const Prestamo *prestamo = &biblioteca->prestamos.datos[i];

        if (!libro_id_existe(biblioteca, prestamo->libro_id)) {
            return error_establecer(error, ERROR_INTEGRIDAD,
                                    "Un prestamo referencia un libro que no existe");
        }
        if (!persona_id_existe(biblioteca, prestamo->persona_id)) {
            return error_establecer(error, ERROR_INTEGRIDAD,
                                    "Un prestamo referencia una persona que no existe");
        }
    }
    return true;
}

static bool calcular_siguiente(int guardado, int maximo, int *salida, Error *error)
{
    int calculado;

    if (maximo >= INT_MAX) {
        return error_establecer(error, ERROR_ID_INVALIDO, "No quedan identificadores disponibles");
    }
    calculado = maximo + 1;
    *salida = guardado > calculado ? guardado : calculado;
    return true;
}

static bool calcular_contadores(const cJSON *raiz, Biblioteca *biblioteca, Error *error)
{
    int guardado;
    int maximo = 0;
    size_t i;

    if (!json_obtener_entero(raiz, "siguiente_id_libro", &guardado, error)) {
        return false;
    }
    if (guardado < 1) {
        return error_establecer(error, ERROR_INTEGRIDAD, "El contador de libros no es valido");
    }
    for (i = 0; i < biblioteca->libros.cantidad; i++) {
        if (biblioteca->libros.datos[i].id > maximo) {
            maximo = biblioteca->libros.datos[i].id;
        }
    }
    if (!calcular_siguiente(guardado, maximo, &biblioteca->siguiente_id_libro, error)) {
        return false;
    }

    if (!json_obtener_entero(raiz, "siguiente_id_persona", &guardado, error)) {
        return false;
    }
    if (guardado < 1) {
        return error_establecer(error, ERROR_INTEGRIDAD, "El contador de personas no es valido");
    }
    maximo = 0;
    for (i = 0; i < biblioteca->personas.cantidad; i++) {
        if (biblioteca->personas.datos[i].id > maximo) {
            maximo = biblioteca->personas.datos[i].id;
        }
    }
    if (!calcular_siguiente(guardado, maximo, &biblioteca->siguiente_id_persona, error)) {
        return false;
    }

    if (!json_obtener_entero(raiz, "siguiente_id_prestamo", &guardado, error)) {
        return false;
    }
    if (guardado < 1) {
        return error_establecer(error, ERROR_INTEGRIDAD, "El contador de prestamos no es valido");
    }
    maximo = 0;
    for (i = 0; i < biblioteca->prestamos.cantidad; i++) {
        if (biblioteca->prestamos.datos[i].id > maximo) {
            maximo = biblioteca->prestamos.datos[i].id;
        }
    }
    return calcular_siguiente(guardado, maximo, &biblioteca->siguiente_id_prestamo, error);
}

static bool parsear_estado(const cJSON *raiz, Biblioteca *destino, Error *error)
{
    const cJSON *libros;
    const cJSON *personas;
    const cJSON *prestamos;
    const cJSON *item;
    int version;

    if (!cJSON_IsObject(raiz)) {
        return error_establecer(error, ERROR_JSON, "El JSON no cumple el esquema esperado");
    }
    if (!json_obtener_entero(raiz, "version", &version, error)) {
        return false;
    }
    if (version != BIBLIOTECA_VERSION_ESQUEMA) {
        return error_establecer(error, ERROR_JSON, "La version del esquema no es compatible");
    }
    if (!json_obtener_arreglo(raiz, "libros", &libros, error) ||
        !json_obtener_arreglo(raiz, "personas", &personas, error) ||
        !json_obtener_arreglo(raiz, "prestamos", &prestamos, error)) {
        return false;
    }

    cJSON_ArrayForEach(item, libros)
    {
        if (!parsear_libro(item, destino, error)) {
            return false;
        }
    }
    cJSON_ArrayForEach(item, personas)
    {
        if (!parsear_persona(item, destino, error)) {
            return false;
        }
    }
    cJSON_ArrayForEach(item, prestamos)
    {
        if (!parsear_prestamo(item, destino, error)) {
            return false;
        }
    }

    if (!validar_referencias(destino, error)) {
        return false;
    }
    return calcular_contadores(raiz, destino, error);
}

static bool leer_archivo(const char *ruta, char **contenido, bool *ausente, Error *error)
{
    FILE *archivo;
    long tamano;
    char *buffer;
    size_t leidos;

    *contenido = NULL;
    *ausente = false;
    archivo = fopen(ruta, "rb");
    if (archivo == NULL) {
        if (errno == ENOENT) {
            *ausente = true;
            return true;
        }
        return error_establecer(error, ERROR_ARCHIVO, "No fue posible abrir el archivo de datos");
    }
    if (fseek(archivo, 0, SEEK_END) != 0) {
        fclose(archivo);
        return error_establecer(error, ERROR_ARCHIVO, "No fue posible leer el archivo de datos");
    }
    tamano = ftell(archivo);
    if (tamano < 0 || fseek(archivo, 0, SEEK_SET) != 0) {
        fclose(archivo);
        return error_establecer(error, ERROR_ARCHIVO, "No fue posible leer el archivo de datos");
    }

    buffer = malloc((size_t)tamano + 1);
    if (buffer == NULL) {
        fclose(archivo);
        return error_establecer(error, ERROR_MEMORIA, "No hay memoria para leer el archivo de datos");
    }
    leidos = fread(buffer, 1, (size_t)tamano, archivo);
    if (leidos != (size_t)tamano) {
        free(buffer);
        fclose(archivo);
        return error_establecer(error, ERROR_ARCHIVO, "No fue posible leer el archivo de datos");
    }
    buffer[tamano] = '\0';
    fclose(archivo);

    *contenido = buffer;
    return true;
}

bool persistencia_guardar(const Biblioteca *biblioteca, const char *ruta, Error *error)
{
    char *json = NULL;
    char *temporal = NULL;
    size_t longitud_ruta;
    FILE *archivo = NULL;
    bool archivo_abierto = false;
    bool exito = false;

    if (biblioteca == NULL) {
        return error_establecer(error, ERROR_ARGUMENTO, "La biblioteca no es valida");
    }
    if (ruta == NULL) {
        ruta = BIBLIOTECA_RUTA_DATOS;
    }

    if (!serializar(biblioteca, &json, error)) {
        goto fin;
    }
    if (json == NULL) {
        error_establecer(error, ERROR_MEMORIA, "No fue posible construir el JSON de salida");
        goto fin;
    }
    longitud_ruta = strlen(ruta) + sizeof ".tmp";
    temporal = malloc(longitud_ruta);
    if (temporal == NULL) {
        error_establecer(error, ERROR_MEMORIA, "No hay memoria para la ruta temporal");
        goto fin;
    }
    snprintf(temporal, longitud_ruta, "%s.tmp", ruta);

    if (!plataforma_crear_directorio_padre(ruta, error)) {
        goto fin;
    }

    archivo = fopen(temporal, "wb");
    if (archivo == NULL) {
        error_establecer(error, ERROR_ARCHIVO, "No fue posible crear el archivo temporal");
        goto fin;
    }
    archivo_abierto = true;

    if (fallo_escritura_simulado) {
        size_t longitud_json = strlen(json);
        if (longitud_json > 0) {
            (void)fwrite(json, 1, longitud_json / 2, archivo);
        }
        error_establecer(error, ERROR_ARCHIVO, "Fallo de escritura simulado");
        goto fin;
    }

    {
        size_t longitud_json = strlen(json);
        if (fwrite(json, 1, longitud_json, archivo) != longitud_json) {
            error_establecer(error, ERROR_ARCHIVO, "No fue posible escribir el archivo temporal");
            goto fin;
        }
    }
    if (fflush(archivo) != 0) {
        error_establecer(error, ERROR_ARCHIVO, "No fue posible vaciar el archivo temporal");
        goto fin;
    }
    if (!plataforma_sincronizar(archivo, error)) {
        goto fin;
    }
    if (fclose(archivo) != 0) {
        archivo_abierto = false;
        error_establecer(error, ERROR_ARCHIVO, "No fue posible cerrar el archivo temporal");
        goto fin;
    }
    archivo_abierto = false;

    if (!plataforma_reemplazar(temporal, ruta, error)) {
        goto fin;
    }
    exito = true;

fin:
    if (archivo_abierto) {
        fclose(archivo);
    }
    if (!exito && temporal != NULL) {
        remove(temporal);
    }
    cJSON_free(json);
    free(temporal);
    return exito;
}

bool persistencia_cargar(Biblioteca *biblioteca, const char *ruta, Error *error)
{
    Biblioteca cargada;
    char *contenido = NULL;
    bool ausente = false;
    cJSON *raiz;
    bool exito;

    if (biblioteca == NULL) {
        return error_establecer(error, ERROR_ARGUMENTO, "La biblioteca no es valida");
    }
    if (ruta == NULL) {
        ruta = BIBLIOTECA_RUTA_DATOS;
    }

    if (!leer_archivo(ruta, &contenido, &ausente, error)) {
        return false;
    }
    if (ausente) {
        return true;
    }

    raiz = cJSON_Parse(contenido);
    free(contenido);
    if (raiz == NULL) {
        return error_establecer(error, ERROR_JSON, "El archivo de datos no contiene JSON valido");
    }

    biblioteca_inicializar(&cargada);
    exito = parsear_estado(raiz, &cargada, error);
    cJSON_Delete(raiz);

    if (!exito) {
        biblioteca_destruir(&cargada);
        return false;
    }

    biblioteca_destruir(biblioteca);
    *biblioteca = cargada;
    return true;
}
