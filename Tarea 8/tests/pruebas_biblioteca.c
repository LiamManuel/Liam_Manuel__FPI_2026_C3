#include "pruebas.h"

#include <limits.h>

#include "biblioteca/biblioteca.h"

static void caso_inicializacion(void)
{
    Biblioteca biblioteca;

    biblioteca_inicializar(&biblioteca);

    AFIRMAR_NULO(biblioteca.libros.datos);
    AFIRMAR_NULO(biblioteca.personas.datos);
    AFIRMAR_NULO(biblioteca.prestamos.datos);
    AFIRMAR_IGUAL_INT(0, biblioteca.libros.cantidad);
    AFIRMAR_IGUAL_INT(0, biblioteca.personas.cantidad);
    AFIRMAR_IGUAL_INT(0, biblioteca.prestamos.cantidad);
    AFIRMAR_IGUAL_INT(1, biblioteca.siguiente_id_libro);
    AFIRMAR_IGUAL_INT(1, biblioteca.siguiente_id_persona);
    AFIRMAR_IGUAL_INT(1, biblioteca.siguiente_id_prestamo);

    biblioteca_destruir(&biblioteca);
}

static void caso_identificadores_monotonicos(void)
{
    Biblioteca biblioteca;
    Error error;

    error_limpiar(&error);
    biblioteca_inicializar(&biblioteca);

    AFIRMAR_IGUAL_INT(1, biblioteca_nuevo_id_libro(&biblioteca, &error));
    AFIRMAR_IGUAL_INT(2, biblioteca_nuevo_id_libro(&biblioteca, &error));
    AFIRMAR_IGUAL_INT(3, biblioteca_nuevo_id_libro(&biblioteca, &error));
    AFIRMAR_IGUAL_INT(1, biblioteca_nuevo_id_persona(&biblioteca, &error));
    AFIRMAR_IGUAL_INT(2, biblioteca_nuevo_id_persona(&biblioteca, &error));
    AFIRMAR_IGUAL_INT(1, biblioteca_nuevo_id_prestamo(&biblioteca, &error));
    AFIRMAR_IGUAL_INT(4, biblioteca.siguiente_id_libro);
    AFIRMAR_IGUAL_INT(3, biblioteca.siguiente_id_persona);
    AFIRMAR_IGUAL_INT(2, biblioteca.siguiente_id_prestamo);

    biblioteca_destruir(&biblioteca);
}

static void caso_destruir_con_registros(void)
{
    Biblioteca biblioteca;
    Error error;
    Libro libro = {0};
    Persona persona = {0};
    Prestamo prestamo = {0};

    error_limpiar(&error);
    biblioteca_inicializar(&biblioteca);

    libro.id = biblioteca_nuevo_id_libro(&biblioteca, &error);
    persona.id = biblioteca_nuevo_id_persona(&biblioteca, &error);
    prestamo.id = biblioteca_nuevo_id_prestamo(&biblioteca, &error);

    AFIRMAR(libro_arreglo_agregar(&biblioteca.libros, libro, &error));
    AFIRMAR(persona_arreglo_agregar(&biblioteca.personas, persona, &error));
    AFIRMAR(prestamo_arreglo_agregar(&biblioteca.prestamos, prestamo, &error));

    biblioteca_destruir(&biblioteca);

    AFIRMAR_NULO(biblioteca.libros.datos);
    AFIRMAR_NULO(biblioteca.personas.datos);
    AFIRMAR_NULO(biblioteca.prestamos.datos);
    AFIRMAR_IGUAL_INT(0, biblioteca.siguiente_id_libro);
    AFIRMAR_IGUAL_INT(0, biblioteca.siguiente_id_persona);
    AFIRMAR_IGUAL_INT(0, biblioteca.siguiente_id_prestamo);

    biblioteca_destruir(&biblioteca);
}

static void caso_agotamiento_de_identificadores(void)
{
    Biblioteca biblioteca;
    Error error;

    error_limpiar(&error);
    biblioteca_inicializar(&biblioteca);
    biblioteca.siguiente_id_libro = INT_MAX;

    AFIRMAR_IGUAL_INT(0, biblioteca_nuevo_id_libro(&biblioteca, &error));
    AFIRMAR_IGUAL_INT(ERROR_ID_INVALIDO, error.codigo);

    biblioteca_destruir(&biblioteca);
}

static void caso_biblioteca_nula(void)
{
    Error error;

    error_limpiar(&error);
    AFIRMAR_IGUAL_INT(0, biblioteca_nuevo_id_libro(NULL, &error));
    AFIRMAR_IGUAL_INT(ERROR_ARGUMENTO, error.codigo);

    error_limpiar(&error);
    AFIRMAR_IGUAL_INT(0, biblioteca_nuevo_id_persona(NULL, &error));
    AFIRMAR_IGUAL_INT(ERROR_ARGUMENTO, error.codigo);

    error_limpiar(&error);
    AFIRMAR_IGUAL_INT(0, biblioteca_nuevo_id_prestamo(NULL, &error));
    AFIRMAR_IGUAL_INT(ERROR_ARGUMENTO, error.codigo);
}

void pruebas_biblioteca_ejecutar(void)
{
    pruebas_ejecutar("biblioteca: inicializacion", caso_inicializacion);
    pruebas_ejecutar("biblioteca: identificadores monotonicos", caso_identificadores_monotonicos);
    pruebas_ejecutar("biblioteca: destruir con registros", caso_destruir_con_registros);
    pruebas_ejecutar("biblioteca: agotamiento de identificadores", caso_agotamiento_de_identificadores);
    pruebas_ejecutar("biblioteca: biblioteca nula", caso_biblioteca_nula);
}
