#include "biblioteca/biblioteca.h"

#include <limits.h>

void biblioteca_inicializar(Biblioteca *biblioteca)
{
    if (biblioteca == NULL) {
        return;
    }

    biblioteca->libros.datos = NULL;
    biblioteca->libros.cantidad = 0;
    biblioteca->libros.capacidad = 0;

    biblioteca->personas.datos = NULL;
    biblioteca->personas.cantidad = 0;
    biblioteca->personas.capacidad = 0;

    biblioteca->prestamos.datos = NULL;
    biblioteca->prestamos.cantidad = 0;
    biblioteca->prestamos.capacidad = 0;

    biblioteca->siguiente_id_libro = 1;
    biblioteca->siguiente_id_persona = 1;
    biblioteca->siguiente_id_prestamo = 1;
}

void biblioteca_destruir(Biblioteca *biblioteca)
{
    if (biblioteca == NULL) {
        return;
    }

    libro_arreglo_liberar(&biblioteca->libros);
    persona_arreglo_liberar(&biblioteca->personas);
    prestamo_arreglo_liberar(&biblioteca->prestamos);

    biblioteca->siguiente_id_libro = 0;
    biblioteca->siguiente_id_persona = 0;
    biblioteca->siguiente_id_prestamo = 0;
}

static int generar_id(int *siguiente, Error *error)
{
    int id;

    if (siguiente == NULL || *siguiente < 1 || *siguiente >= INT_MAX) {
        error_establecer(error, ERROR_ID_INVALIDO, "No quedan identificadores disponibles");
        return 0;
    }

    id = *siguiente;
    (*siguiente)++;
    return id;
}

int biblioteca_nuevo_id_libro(Biblioteca *biblioteca, Error *error)
{
    if (biblioteca == NULL) {
        error_establecer(error, ERROR_ARGUMENTO, "La biblioteca no es valida");
        return 0;
    }
    return generar_id(&biblioteca->siguiente_id_libro, error);
}

int biblioteca_nuevo_id_persona(Biblioteca *biblioteca, Error *error)
{
    if (biblioteca == NULL) {
        error_establecer(error, ERROR_ARGUMENTO, "La biblioteca no es valida");
        return 0;
    }
    return generar_id(&biblioteca->siguiente_id_persona, error);
}

int biblioteca_nuevo_id_prestamo(Biblioteca *biblioteca, Error *error)
{
    if (biblioteca == NULL) {
        error_establecer(error, ERROR_ARGUMENTO, "La biblioteca no es valida");
        return 0;
    }
    return generar_id(&biblioteca->siguiente_id_prestamo, error);
}
