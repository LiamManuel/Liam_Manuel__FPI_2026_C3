#include "biblioteca/modelo.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#define ARREGLO_CAPACIDAD_INICIAL 8

static bool calcular_capacidad(size_t actual, size_t necesaria, size_t tamano, size_t *salida)
{
    size_t capacidad = actual == 0 ? ARREGLO_CAPACIDAD_INICIAL : actual;

    while (capacidad < necesaria) {
        if (capacidad > SIZE_MAX / 2) {
            capacidad = necesaria;
            break;
        }
        capacidad *= 2;
    }
    if (capacidad > SIZE_MAX / tamano) {
        return false;
    }

    *salida = capacidad;
    return true;
}

bool libro_arreglo_reservar(LibroArreglo *arreglo, size_t capacidad, Error *error)
{
    size_t nueva_capacidad;
    Libro *memoria;

    if (arreglo == NULL) {
        return error_establecer(error, ERROR_ARGUMENTO, "El arreglo de libros no es valido");
    }
    if (capacidad <= arreglo->capacidad) {
        return true;
    }
    if (!calcular_capacidad(arreglo->capacidad, capacidad, sizeof(Libro), &nueva_capacidad)) {
        return error_establecer(error, ERROR_MEMORIA, "No fue posible reservar memoria para libros");
    }

    memoria = realloc(arreglo->datos, nueva_capacidad * sizeof(Libro));
    if (memoria == NULL) {
        return error_establecer(error, ERROR_MEMORIA, "No fue posible reservar memoria para libros");
    }

    arreglo->datos = memoria;
    arreglo->capacidad = nueva_capacidad;
    return true;
}

bool libro_arreglo_agregar(LibroArreglo *arreglo, Libro libro, Error *error)
{
    if (arreglo == NULL) {
        return error_establecer(error, ERROR_ARGUMENTO, "El arreglo de libros no es valido");
    }
    if (arreglo->cantidad == SIZE_MAX || !libro_arreglo_reservar(arreglo, arreglo->cantidad + 1, error)) {
        return false;
    }

    arreglo->datos[arreglo->cantidad] = libro;
    arreglo->cantidad++;
    return true;
}

bool libro_arreglo_eliminar(LibroArreglo *arreglo, size_t indice, Error *error)
{
    size_t restantes;

    if (arreglo == NULL || indice >= arreglo->cantidad) {
        return error_establecer(error, ERROR_ARGUMENTO, "El indice de libro no es valido");
    }

    restantes = arreglo->cantidad - indice - 1;
    if (restantes > 0) {
        memmove(&arreglo->datos[indice], &arreglo->datos[indice + 1], restantes * sizeof(Libro));
    }
    arreglo->cantidad--;
    memset(&arreglo->datos[arreglo->cantidad], 0, sizeof(Libro));
    return true;
}

void libro_arreglo_liberar(LibroArreglo *arreglo)
{
    if (arreglo == NULL) {
        return;
    }
    free(arreglo->datos);
    arreglo->datos = NULL;
    arreglo->cantidad = 0;
    arreglo->capacidad = 0;
}

bool persona_arreglo_reservar(PersonaArreglo *arreglo, size_t capacidad, Error *error)
{
    size_t nueva_capacidad;
    Persona *memoria;

    if (arreglo == NULL) {
        return error_establecer(error, ERROR_ARGUMENTO, "El arreglo de personas no es valido");
    }
    if (capacidad <= arreglo->capacidad) {
        return true;
    }
    if (!calcular_capacidad(arreglo->capacidad, capacidad, sizeof(Persona), &nueva_capacidad)) {
        return error_establecer(error, ERROR_MEMORIA, "No fue posible reservar memoria para personas");
    }

    memoria = realloc(arreglo->datos, nueva_capacidad * sizeof(Persona));
    if (memoria == NULL) {
        return error_establecer(error, ERROR_MEMORIA, "No fue posible reservar memoria para personas");
    }

    arreglo->datos = memoria;
    arreglo->capacidad = nueva_capacidad;
    return true;
}

bool persona_arreglo_agregar(PersonaArreglo *arreglo, Persona persona, Error *error)
{
    if (arreglo == NULL) {
        return error_establecer(error, ERROR_ARGUMENTO, "El arreglo de personas no es valido");
    }
    if (arreglo->cantidad == SIZE_MAX || !persona_arreglo_reservar(arreglo, arreglo->cantidad + 1, error)) {
        return false;
    }

    arreglo->datos[arreglo->cantidad] = persona;
    arreglo->cantidad++;
    return true;
}

bool persona_arreglo_eliminar(PersonaArreglo *arreglo, size_t indice, Error *error)
{
    size_t restantes;

    if (arreglo == NULL || indice >= arreglo->cantidad) {
        return error_establecer(error, ERROR_ARGUMENTO, "El indice de persona no es valido");
    }

    restantes = arreglo->cantidad - indice - 1;
    if (restantes > 0) {
        memmove(&arreglo->datos[indice], &arreglo->datos[indice + 1], restantes * sizeof(Persona));
    }
    arreglo->cantidad--;
    memset(&arreglo->datos[arreglo->cantidad], 0, sizeof(Persona));
    return true;
}

void persona_arreglo_liberar(PersonaArreglo *arreglo)
{
    if (arreglo == NULL) {
        return;
    }
    free(arreglo->datos);
    arreglo->datos = NULL;
    arreglo->cantidad = 0;
    arreglo->capacidad = 0;
}

bool prestamo_arreglo_reservar(PrestamoArreglo *arreglo, size_t capacidad, Error *error)
{
    size_t nueva_capacidad;
    Prestamo *memoria;

    if (arreglo == NULL) {
        return error_establecer(error, ERROR_ARGUMENTO, "El arreglo de prestamos no es valido");
    }
    if (capacidad <= arreglo->capacidad) {
        return true;
    }
    if (!calcular_capacidad(arreglo->capacidad, capacidad, sizeof(Prestamo), &nueva_capacidad)) {
        return error_establecer(error, ERROR_MEMORIA, "No fue posible reservar memoria para prestamos");
    }

    memoria = realloc(arreglo->datos, nueva_capacidad * sizeof(Prestamo));
    if (memoria == NULL) {
        return error_establecer(error, ERROR_MEMORIA, "No fue posible reservar memoria para prestamos");
    }

    arreglo->datos = memoria;
    arreglo->capacidad = nueva_capacidad;
    return true;
}

bool prestamo_arreglo_agregar(PrestamoArreglo *arreglo, Prestamo prestamo, Error *error)
{
    if (arreglo == NULL) {
        return error_establecer(error, ERROR_ARGUMENTO, "El arreglo de prestamos no es valido");
    }
    if (arreglo->cantidad == SIZE_MAX ||
        !prestamo_arreglo_reservar(arreglo, arreglo->cantidad + 1, error)) {
        return false;
    }

    arreglo->datos[arreglo->cantidad] = prestamo;
    arreglo->cantidad++;
    return true;
}

bool prestamo_arreglo_eliminar(PrestamoArreglo *arreglo, size_t indice, Error *error)
{
    size_t restantes;

    if (arreglo == NULL || indice >= arreglo->cantidad) {
        return error_establecer(error, ERROR_ARGUMENTO, "El indice de prestamo no es valido");
    }

    restantes = arreglo->cantidad - indice - 1;
    if (restantes > 0) {
        memmove(&arreglo->datos[indice], &arreglo->datos[indice + 1], restantes * sizeof(Prestamo));
    }
    arreglo->cantidad--;
    memset(&arreglo->datos[arreglo->cantidad], 0, sizeof(Prestamo));
    return true;
}

void prestamo_arreglo_liberar(PrestamoArreglo *arreglo)
{
    if (arreglo == NULL) {
        return;
    }
    free(arreglo->datos);
    arreglo->datos = NULL;
    arreglo->cantidad = 0;
    arreglo->capacidad = 0;
}
