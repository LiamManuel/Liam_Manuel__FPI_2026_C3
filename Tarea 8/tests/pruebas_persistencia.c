#include "pruebas.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "biblioteca/catalogo.h"
#include "biblioteca/personas.h"
#include "biblioteca/persistencia.h"
#include "biblioteca/prestamos.h"

#define RUTA_CAPACIDAD 512

static Fecha fecha_crear(const char *texto)
{
    Fecha fecha;
    Error error;

    error_limpiar(&error);
    if (!fecha_parsear(texto, &fecha, &error)) {
        fecha.anio = 0;
        fecha.mes = 0;
        fecha.dia = 0;
    }
    AFIRMAR_IGUAL_INT(ERROR_NINGUNO, error.codigo);
    return fecha;
}

static void ruta_prueba(char *destino, size_t capacidad, const char *nombre)
{
    const char *base = getenv("TEMP");
    char limpia[RUTA_CAPACIDAD];
    size_t longitud;
    static int contador = 0;

    if (base == NULL || base[0] == '\0') {
        base = ".";
    }
    longitud = strlen(base);
    if (longitud >= sizeof limpia) {
        longitud = sizeof limpia - 1;
    }
    memcpy(limpia, base, longitud);
    limpia[longitud] = '\0';
    while (longitud > 0 && (limpia[longitud - 1] == '/' || limpia[longitud - 1] == '\\')) {
        longitud--;
        limpia[longitud] = '\0';
    }

    contador++;
    snprintf(destino, capacidad, "%s/biblioteca-pruebas-%ld-%d/%s", limpia, (long)time(NULL), contador, nombre);
}

static bool archivo_existe(const char *ruta)
{
    FILE *archivo = fopen(ruta, "rb");

    if (archivo == NULL) {
        return false;
    }
    fclose(archivo);
    return true;
}

static bool leer_archivo_texto(const char *ruta, char *destino, size_t capacidad)
{
    FILE *archivo = fopen(ruta, "rb");
    size_t leidos;

    if (archivo == NULL || capacidad == 0) {
        return false;
    }
    leidos = fread(destino, 1, capacidad - 1, archivo);
    destino[leidos] = '\0';
    fclose(archivo);
    return true;
}

static bool escribir_archivo_texto(const char *ruta, const char *texto)
{
    FILE *archivo = fopen(ruta, "wb");
    size_t longitud = strlen(texto);

    if (archivo == NULL) {
        return false;
    }
    if (fwrite(texto, 1, longitud, archivo) != longitud) {
        fclose(archivo);
        return false;
    }
    return fclose(archivo) == 0;
}

typedef struct EstadoEjemplo {
    Libro libro_a;
    Libro libro_b;
    Persona estudiante;
    Persona empleado;
    Prestamo activo;
    Prestamo devuelto;
} EstadoEjemplo;

static void crear_estado_completo(Biblioteca *biblioteca, EstadoEjemplo *ejemplo)
{
    Error error;

    error_limpiar(&error);
    biblioteca_inicializar(biblioteca);
    AFIRMAR(catalogo_registrar(biblioteca, "Libro A", "Autora A", "ISBN-A", 1, &ejemplo->libro_a, &error));
    AFIRMAR(catalogo_registrar(biblioteca, "Libro B", "Autor B", "ISBN-B", 2, &ejemplo->libro_b, &error));
    AFIRMAR(personas_registrar_estudiante(biblioteca, "MAT-1", "Ana Perez", &ejemplo->estudiante, &error));
    AFIRMAR(personas_registrar_empleado(biblioteca, "EMP-1", "Luis Gomez", &ejemplo->empleado, &error));

    AFIRMAR(prestamos_registrar(biblioteca, ejemplo->libro_a.id, ejemplo->estudiante.id,
                                fecha_crear("2026-01-10"), fecha_crear("2026-01-24"), &ejemplo->activo, &error));
    AFIRMAR(prestamos_registrar(biblioteca, ejemplo->libro_b.id, ejemplo->empleado.id,
                                fecha_crear("2026-01-05"), fecha_crear("2026-01-19"), &ejemplo->devuelto,
                                &error));
    AFIRMAR(prestamos_devolver(biblioteca, ejemplo->devuelto.id, fecha_crear("2026-01-15"), &error));
}

static void caso_serializacion(void)
{
    Biblioteca biblioteca;
    EstadoEjemplo ejemplo;
    Error error;
    char ruta[RUTA_CAPACIDAD];
    char temporal[RUTA_CAPACIDAD + sizeof ".tmp"];
    char contenido[8192];

    ruta_prueba(ruta, sizeof ruta, "serializacion/data/biblioteca.json");
    snprintf(temporal, sizeof temporal, "%s.tmp", ruta);
    crear_estado_completo(&biblioteca, &ejemplo);

    error_limpiar(&error);
    AFIRMAR(persistencia_guardar(&biblioteca, ruta, &error));
    AFIRMAR(leer_archivo_texto(ruta, contenido, sizeof contenido));
    AFIRMAR_IGUAL_INT('{', contenido[0]);
    AFIRMAR_NO_NULO(strstr(contenido, "\"version\":1"));
    AFIRMAR_NO_NULO(strstr(contenido, "\"titulo\":\"Libro A\""));
    AFIRMAR_NO_NULO(strstr(contenido, "\"tipo\":\"estudiante\""));
    AFIRMAR_NO_NULO(strstr(contenido, "\"tipo\":\"empleado\""));
    AFIRMAR_NO_NULO(strstr(contenido, "\"activo\":true"));
    AFIRMAR_NO_NULO(strstr(contenido, "\"fecha_devolucion\":null"));
    AFIRMAR_NO_NULO(strstr(contenido, "\"fecha_devolucion\":\"2026-01-15\""));
    AFIRMAR(!archivo_existe(temporal));

    biblioteca_destruir(&biblioteca);
}

static void caso_archivo_ausente(void)
{
    Biblioteca biblioteca;
    Error error;
    char ruta[RUTA_CAPACIDAD];

    ruta_prueba(ruta, sizeof ruta, "ausente/data/biblioteca.json");
    error_limpiar(&error);
    biblioteca_inicializar(&biblioteca);

    AFIRMAR(!archivo_existe(ruta));
    AFIRMAR(persistencia_cargar(&biblioteca, ruta, &error));
    AFIRMAR_IGUAL_INT(ERROR_NINGUNO, error.codigo);
    AFIRMAR_IGUAL_INT(0, biblioteca.libros.cantidad);
    AFIRMAR_IGUAL_INT(0, biblioteca.personas.cantidad);
    AFIRMAR_IGUAL_INT(0, biblioteca.prestamos.cantidad);
    AFIRMAR_IGUAL_INT(1, biblioteca.siguiente_id_libro);
    AFIRMAR_IGUAL_INT(1, biblioteca.siguiente_id_persona);
    AFIRMAR_IGUAL_INT(1, biblioteca.siguiente_id_prestamo);

    biblioteca_destruir(&biblioteca);
}

static void caso_archivo_corrupto_y_esquema(void)
{
    Biblioteca biblioteca;
    Biblioteca vacia;
    Error error;
    char ruta[RUTA_CAPACIDAD];
    char antes[8192];
    char despues[8192];

    ruta_prueba(ruta, sizeof ruta, "corrupto/data/biblioteca.json");
    biblioteca_inicializar(&vacia);
    error_limpiar(&error);
    AFIRMAR(persistencia_guardar(&vacia, ruta, &error));
    biblioteca_destruir(&vacia);

    AFIRMAR(escribir_archivo_texto(ruta, "{ esto no es json"));
    AFIRMAR(leer_archivo_texto(ruta, antes, sizeof antes));

    error_limpiar(&error);
    biblioteca_inicializar(&biblioteca);
    AFIRMAR(!persistencia_cargar(&biblioteca, ruta, &error));
    AFIRMAR_IGUAL_INT(ERROR_JSON, error.codigo);
    AFIRMAR_IGUAL_INT(0, biblioteca.libros.cantidad);
    AFIRMAR(leer_archivo_texto(ruta, despues, sizeof despues));
    AFIRMAR_TEXTO(antes, despues);
    biblioteca_destruir(&biblioteca);

    AFIRMAR(escribir_archivo_texto(ruta, "{\"version\":1}"));
    AFIRMAR(leer_archivo_texto(ruta, antes, sizeof antes));

    error_limpiar(&error);
    biblioteca_inicializar(&biblioteca);
    AFIRMAR(!persistencia_cargar(&biblioteca, ruta, &error));
    AFIRMAR_IGUAL_INT(ERROR_JSON, error.codigo);
    AFIRMAR_IGUAL_INT(0, biblioteca.libros.cantidad);
    AFIRMAR(leer_archivo_texto(ruta, despues, sizeof despues));
    AFIRMAR_TEXTO(antes, despues);
    biblioteca_destruir(&biblioteca);
}

static void probar_integridad(const char *nombre, const char *json, CodigoError esperado)
{
    Biblioteca biblioteca;
    Biblioteca vacia;
    Error error;
    char ruta[RUTA_CAPACIDAD];

    ruta_prueba(ruta, sizeof ruta, nombre);
    biblioteca_inicializar(&vacia);
    error_limpiar(&error);
    AFIRMAR(persistencia_guardar(&vacia, ruta, &error));
    biblioteca_destruir(&vacia);
    AFIRMAR(escribir_archivo_texto(ruta, json));

    error_limpiar(&error);
    biblioteca_inicializar(&biblioteca);
    AFIRMAR(!persistencia_cargar(&biblioteca, ruta, &error));
    AFIRMAR_IGUAL_INT(esperado, error.codigo);
    AFIRMAR_IGUAL_INT(0, biblioteca.libros.cantidad);
    AFIRMAR_IGUAL_INT(0, biblioteca.personas.cantidad);
    AFIRMAR_IGUAL_INT(0, biblioteca.prestamos.cantidad);
    biblioteca_destruir(&biblioteca);
}

static void caso_integridad_al_cargar(void)
{
    static const char *base_libro =
        "\"libros\":[{\"id\":1,\"titulo\":\"T\",\"autor\":\"A\",\"isbn\":\"I\",\"ejemplares_totales\":1}]";
    static const char *base_persona =
        "\"personas\":[{\"id\":1,\"tipo\":\"estudiante\",\"identificador\":\"M\",\"nombre\":\"N\",\"activo\":true}]";
    static const char *base_prestamo_libro_99 =
        "\"prestamos\":[{\"id\":1,\"libro_id\":99,\"persona_id\":1,\"fecha_prestamo\":\"2026-01-10\","
        "\"fecha_vencimiento\":\"2026-01-20\",\"fecha_devolucion\":null}]";
    static const char *base_prestamo_persona_99 =
        "\"prestamos\":[{\"id\":1,\"libro_id\":1,\"persona_id\":99,\"fecha_prestamo\":\"2026-01-10\","
        "\"fecha_vencimiento\":\"2026-01-20\",\"fecha_devolucion\":null}]";
    static const char *base_prestamo_fecha_mala =
        "\"prestamos\":[{\"id\":1,\"libro_id\":1,\"persona_id\":1,\"fecha_prestamo\":\"2026-02-30\","
        "\"fecha_vencimiento\":\"2026-03-10\",\"fecha_devolucion\":null}]";
    char json[2048];

    snprintf(json, sizeof json,
             "{\"version\":1,\"siguiente_id_libro\":2,\"siguiente_id_persona\":2,\"siguiente_id_prestamo\":2,"
             "%s,%s,%s}",
             base_libro, base_persona, base_prestamo_libro_99);
    probar_integridad("integridad-libro/data/biblioteca.json", json, ERROR_INTEGRIDAD);

    snprintf(json, sizeof json,
             "{\"version\":1,\"siguiente_id_libro\":2,\"siguiente_id_persona\":2,\"siguiente_id_prestamo\":2,"
             "%s,%s,%s}",
             base_libro, base_persona, base_prestamo_persona_99);
    probar_integridad("integridad-persona/data/biblioteca.json", json, ERROR_INTEGRIDAD);

    snprintf(json, sizeof json,
             "{\"version\":1,\"siguiente_id_libro\":2,\"siguiente_id_persona\":2,\"siguiente_id_prestamo\":2,"
             "%s,%s,%s}",
             base_libro, base_persona, base_prestamo_fecha_mala);
    probar_integridad("integridad-fecha/data/biblioteca.json", json, ERROR_FECHA_INVALIDA);

    snprintf(json, sizeof json,
             "{\"version\":1,\"siguiente_id_libro\":2,\"siguiente_id_persona\":2,\"siguiente_id_prestamo\":1,"
             "\"libros\":[{\"id\":1,\"titulo\":\"T\",\"autor\":\"A\",\"isbn\":\"I\",\"ejemplares_totales\":0}],"
             "%s,\"prestamos\":[]}",
             base_persona);
    probar_integridad("integridad-ejemplares/data/biblioteca.json", json, ERROR_CANTIDAD_INVALIDA);
}

static void caso_guardado_atomico(void)
{
    Biblioteca biblioteca;
    Error error;
    Libro libro;
    char ruta[RUTA_CAPACIDAD];
    char temporal[RUTA_CAPACIDAD + sizeof ".tmp"];
    char antes[8192];
    char despues[8192];

    ruta_prueba(ruta, sizeof ruta, "atomico/data/biblioteca.json");
    snprintf(temporal, sizeof temporal, "%s.tmp", ruta);

    error_limpiar(&error);
    biblioteca_inicializar(&biblioteca);
    AFIRMAR(catalogo_registrar(&biblioteca, "Antes", "Autor", "ISBN-1", 1, &libro, &error));

    AFIRMAR(!archivo_existe(ruta));
    AFIRMAR(persistencia_guardar(&biblioteca, ruta, &error));
    AFIRMAR(archivo_existe(ruta));
    AFIRMAR(!archivo_existe(temporal));
    AFIRMAR(leer_archivo_texto(ruta, antes, sizeof antes));

    persistencia_simular_fallo_escritura(true);
    error_limpiar(&error);
    AFIRMAR(!persistencia_guardar(&biblioteca, ruta, &error));
    persistencia_simular_fallo_escritura(false);
    AFIRMAR_IGUAL_INT(ERROR_ARCHIVO, error.codigo);
    AFIRMAR(!archivo_existe(temporal));
    AFIRMAR(leer_archivo_texto(ruta, despues, sizeof despues));
    AFIRMAR_TEXTO(antes, despues);

    AFIRMAR(persistencia_guardar(&biblioteca, ruta, &error));
    AFIRMAR(!archivo_existe(temporal));

    biblioteca_destruir(&biblioteca);
}

static void caso_identificadores(void)
{
    Biblioteca biblioteca;
    Biblioteca recargada;
    Error error;
    Libro uno;
    Libro dos;
    Libro tres;
    char ruta[RUTA_CAPACIDAD];

    ruta_prueba(ruta, sizeof ruta, "ids/data/biblioteca.json");
    error_limpiar(&error);
    biblioteca_inicializar(&biblioteca);
    AFIRMAR(catalogo_registrar(&biblioteca, "Uno", "Autor", "ISBN-1", 1, &uno, &error));
    AFIRMAR(catalogo_registrar(&biblioteca, "Dos", "Autor", "ISBN-2", 1, &dos, &error));
    AFIRMAR(persistencia_guardar(&biblioteca, ruta, &error));

    biblioteca_inicializar(&recargada);
    AFIRMAR(persistencia_cargar(&recargada, ruta, &error));
    AFIRMAR_IGUAL_INT(2, recargada.libros.cantidad);
    AFIRMAR_IGUAL_INT(uno.id, recargada.libros.datos[0].id);
    AFIRMAR_IGUAL_INT(dos.id, recargada.libros.datos[1].id);
    AFIRMAR_IGUAL_INT(3, recargada.siguiente_id_libro);
    AFIRMAR(persistencia_guardar(&recargada, ruta, &error));
    biblioteca_destruir(&recargada);

    AFIRMAR(catalogo_eliminar(&biblioteca, dos.id, &error));
    AFIRMAR(catalogo_registrar(&biblioteca, "Tres", "Autor", "ISBN-3", 1, &tres, &error));
    AFIRMAR_IGUAL_INT(3, tres.id);
    AFIRMAR_IGUAL_INT(dos.id + 1, tres.id);

    AFIRMAR(persistencia_guardar(&biblioteca, ruta, &error));
    biblioteca_inicializar(&recargada);
    AFIRMAR(persistencia_cargar(&recargada, ruta, &error));
    AFIRMAR_IGUAL_INT(4, recargada.siguiente_id_libro);
    biblioteca_destruir(&recargada);

    biblioteca_destruir(&biblioteca);
}

static void caso_ida_y_vuelta(void)
{
    Biblioteca biblioteca;
    Biblioteca recargada;
    EstadoEjemplo ejemplo;
    Error error;
    char ruta[RUTA_CAPACIDAD];
    int disponibles = -1;

    ruta_prueba(ruta, sizeof ruta, "viaje/data/biblioteca.json");
    crear_estado_completo(&biblioteca, &ejemplo);

    error_limpiar(&error);
    AFIRMAR(persistencia_guardar(&biblioteca, ruta, &error));
    biblioteca_inicializar(&recargada);
    AFIRMAR(persistencia_cargar(&recargada, ruta, &error));

    AFIRMAR_IGUAL_INT(2, recargada.libros.cantidad);
    AFIRMAR_IGUAL_INT(2, recargada.personas.cantidad);
    AFIRMAR_IGUAL_INT(2, recargada.prestamos.cantidad);
    AFIRMAR_IGUAL_INT(3, recargada.siguiente_id_libro);
    AFIRMAR_IGUAL_INT(3, recargada.siguiente_id_persona);
    AFIRMAR_IGUAL_INT(3, recargada.siguiente_id_prestamo);

    AFIRMAR_IGUAL_INT(ejemplo.libro_a.id, recargada.libros.datos[0].id);
    AFIRMAR_TEXTO(ejemplo.libro_a.titulo, recargada.libros.datos[0].titulo);
    AFIRMAR_TEXTO(ejemplo.libro_a.isbn, recargada.libros.datos[0].isbn);
    AFIRMAR_IGUAL_INT(ejemplo.libro_a.ejemplares_totales, recargada.libros.datos[0].ejemplares_totales);

    AFIRMAR_IGUAL_INT(PERSONA_EMPLEADO, recargada.personas.datos[1].tipo);
    AFIRMAR_TEXTO(ejemplo.empleado.identificador, recargada.personas.datos[1].identificador);
    AFIRMAR(recargada.personas.datos[0].activo);

    AFIRMAR(!recargada.prestamos.datos[0].tiene_devolucion);
    AFIRMAR(fecha_igual(ejemplo.activo.fecha_prestamo, recargada.prestamos.datos[0].fecha_prestamo));
    AFIRMAR(recargada.prestamos.datos[1].tiene_devolucion);
    AFIRMAR(fecha_igual(fecha_crear("2026-01-15"), recargada.prestamos.datos[1].fecha_devolucion));

    AFIRMAR(catalogo_disponibilidad(&recargada, ejemplo.libro_a.id, &disponibles, &error));
    AFIRMAR_IGUAL_INT(0, disponibles);
    AFIRMAR(catalogo_disponibilidad(&recargada, ejemplo.libro_b.id, &disponibles, &error));
    AFIRMAR_IGUAL_INT(2, disponibles);

    biblioteca_destruir(&recargada);
    biblioteca_destruir(&biblioteca);
}

static void caso_estado_vacio(void)
{
    Biblioteca biblioteca;
    Biblioteca recargada;
    Error error;
    char ruta[RUTA_CAPACIDAD];

    ruta_prueba(ruta, sizeof ruta, "vacio/data/biblioteca.json");
    error_limpiar(&error);
    biblioteca_inicializar(&biblioteca);
    AFIRMAR(persistencia_guardar(&biblioteca, ruta, &error));

    biblioteca_inicializar(&recargada);
    AFIRMAR(persistencia_cargar(&recargada, ruta, &error));
    AFIRMAR_IGUAL_INT(0, recargada.libros.cantidad);
    AFIRMAR_IGUAL_INT(0, recargada.personas.cantidad);
    AFIRMAR_IGUAL_INT(0, recargada.prestamos.cantidad);
    AFIRMAR_IGUAL_INT(1, recargada.siguiente_id_libro);
    AFIRMAR_IGUAL_INT(1, recargada.siguiente_id_persona);
    AFIRMAR_IGUAL_INT(1, recargada.siguiente_id_prestamo);

    biblioteca_destruir(&recargada);
    biblioteca_destruir(&biblioteca);
}

void pruebas_persistencia_ejecutar(void)
{
    pruebas_ejecutar("persistencia: serializacion JSON", caso_serializacion);
    pruebas_ejecutar("persistencia: archivo ausente", caso_archivo_ausente);
    pruebas_ejecutar("persistencia: archivo corrupto y esquema", caso_archivo_corrupto_y_esquema);
    pruebas_ejecutar("persistencia: integridad al cargar", caso_integridad_al_cargar);
    pruebas_ejecutar("persistencia: guardado atomico", caso_guardado_atomico);
    pruebas_ejecutar("persistencia: conservacion de identificadores", caso_identificadores);
    pruebas_ejecutar("persistencia: ida y vuelta completa", caso_ida_y_vuelta);
    pruebas_ejecutar("persistencia: estado vacio", caso_estado_vacio);
}
