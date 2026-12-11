#include "pruebas.h"

#include <stdint.h>

#include "biblioteca/modelo.h"

static void caso_reserva_y_crecimiento(void)
{
    LibroArreglo libros = {0};
    Error error;
    int i;

    error_limpiar(&error);
    AFIRMAR(libro_arreglo_reservar(&libros, 1, &error));
    AFIRMAR(libros.capacidad >= 1);

    for (i = 1; i <= 12; i++) {
        Libro libro = {0};
        libro.id = i;
        AFIRMAR(libro_arreglo_agregar(&libros, libro, &error));
    }

    AFIRMAR_IGUAL_INT(12, libros.cantidad);
    AFIRMAR(libros.capacidad >= 12);
    for (i = 0; i < 12; i++) {
        AFIRMAR_IGUAL_INT(i + 1, libros.datos[i].id);
    }

    libro_arreglo_liberar(&libros);
    AFIRMAR_NULO(libros.datos);
    AFIRMAR_IGUAL_INT(0, libros.cantidad);
    AFIRMAR_IGUAL_INT(0, libros.capacidad);
    libro_arreglo_liberar(&libros);
}

static void caso_eliminacion_conserva_orden(void)
{
    LibroArreglo libros = {0};
    Error error;
    int i;

    error_limpiar(&error);
    for (i = 1; i <= 6; i++) {
        Libro libro = {0};
        libro.id = i;
        AFIRMAR(libro_arreglo_agregar(&libros, libro, &error));
    }

    AFIRMAR(libro_arreglo_eliminar(&libros, 2, &error));
    AFIRMAR_IGUAL_INT(5, libros.cantidad);
    AFIRMAR_IGUAL_INT(1, libros.datos[0].id);
    AFIRMAR_IGUAL_INT(2, libros.datos[1].id);
    AFIRMAR_IGUAL_INT(4, libros.datos[2].id);
    AFIRMAR_IGUAL_INT(5, libros.datos[3].id);
    AFIRMAR_IGUAL_INT(6, libros.datos[4].id);

    AFIRMAR(!libro_arreglo_eliminar(&libros, 5, &error));
    AFIRMAR_IGUAL_INT(ERROR_ARGUMENTO, error.codigo);

    libro_arreglo_liberar(&libros);
}

static void caso_agregar_y_eliminar_personas(void)
{
    PersonaArreglo personas = {0};
    Error error;
    Persona primera = {0};
    Persona segunda = {0};

    error_limpiar(&error);
    primera.id = 1;
    primera.tipo = PERSONA_ESTUDIANTE;
    segunda.id = 2;
    segunda.tipo = PERSONA_EMPLEADO;

    AFIRMAR(persona_arreglo_agregar(&personas, primera, &error));
    AFIRMAR(persona_arreglo_agregar(&personas, segunda, &error));
    AFIRMAR_IGUAL_INT(2, personas.cantidad);

    AFIRMAR(persona_arreglo_eliminar(&personas, 0, &error));
    AFIRMAR_IGUAL_INT(1, personas.cantidad);
    AFIRMAR_IGUAL_INT(2, personas.datos[0].id);
    AFIRMAR_IGUAL_INT(PERSONA_EMPLEADO, personas.datos[0].tipo);

    persona_arreglo_liberar(&personas);
    AFIRMAR_NULO(personas.datos);
}

static void caso_agregar_y_eliminar_prestamos(void)
{
    PrestamoArreglo prestamos = {0};
    Error error;
    Prestamo primero = {0};
    Prestamo segundo = {0};

    error_limpiar(&error);
    primero.id = 1;
    primero.libro_id = 10;
    segundo.id = 2;
    segundo.libro_id = 20;

    AFIRMAR(prestamo_arreglo_agregar(&prestamos, primero, &error));
    AFIRMAR(prestamo_arreglo_agregar(&prestamos, segundo, &error));
    AFIRMAR_IGUAL_INT(2, prestamos.cantidad);

    AFIRMAR(prestamo_arreglo_eliminar(&prestamos, 1, &error));
    AFIRMAR_IGUAL_INT(1, prestamos.cantidad);
    AFIRMAR_IGUAL_INT(1, prestamos.datos[0].id);
    AFIRMAR_IGUAL_INT(10, prestamos.datos[0].libro_id);

    prestamo_arreglo_liberar(&prestamos);
    AFIRMAR_NULO(prestamos.datos);
}

static void caso_memoria_insuficiente(void)
{
    LibroArreglo libros = {0};
    Error error;

    error_limpiar(&error);
    AFIRMAR(!libro_arreglo_reservar(&libros, SIZE_MAX, &error));
    AFIRMAR_IGUAL_INT(ERROR_MEMORIA, error.codigo);
    AFIRMAR_NULO(libros.datos);

    libro_arreglo_liberar(&libros);
}

static void caso_arreglos_invalidos(void)
{
    Error error;

    error_limpiar(&error);
    AFIRMAR(!libro_arreglo_reservar(NULL, 1, &error));
    AFIRMAR_IGUAL_INT(ERROR_ARGUMENTO, error.codigo);

    error_limpiar(&error);
    AFIRMAR(!persona_arreglo_agregar(NULL, (Persona){0}, &error));
    AFIRMAR_IGUAL_INT(ERROR_ARGUMENTO, error.codigo);

    error_limpiar(&error);
    AFIRMAR(!prestamo_arreglo_eliminar(NULL, 0, &error));
    AFIRMAR_IGUAL_INT(ERROR_ARGUMENTO, error.codigo);
}

void pruebas_modelo_ejecutar(void)
{
    pruebas_ejecutar("modelo: reserva y crecimiento", caso_reserva_y_crecimiento);
    pruebas_ejecutar("modelo: eliminacion conserva orden", caso_eliminacion_conserva_orden);
    pruebas_ejecutar("modelo: arreglo de personas", caso_agregar_y_eliminar_personas);
    pruebas_ejecutar("modelo: arreglo de prestamos", caso_agregar_y_eliminar_prestamos);
    pruebas_ejecutar("modelo: memoria insuficiente", caso_memoria_insuficiente);
    pruebas_ejecutar("modelo: arreglos invalidos", caso_arreglos_invalidos);
}
