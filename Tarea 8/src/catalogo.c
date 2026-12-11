#include "biblioteca/catalogo.h"

#include <stddef.h>
#include <string.h>

static const Libro *buscar_libro(const Biblioteca *biblioteca, int id)
{
    size_t i;

    if (biblioteca == NULL) {
        return NULL;
    }
    for (i = 0; i < biblioteca->libros.cantidad; i++) {
        if (biblioteca->libros.datos[i].id == id) {
            return &biblioteca->libros.datos[i];
        }
    }
    return NULL;
}

static Libro *buscar_libro_mutable(Biblioteca *biblioteca, int id)
{
    size_t i;

    if (biblioteca == NULL) {
        return NULL;
    }
    for (i = 0; i < biblioteca->libros.cantidad; i++) {
        if (biblioteca->libros.datos[i].id == id) {
            return &biblioteca->libros.datos[i];
        }
    }
    return NULL;
}

static const Libro *buscar_libro_por_isbn(const Biblioteca *biblioteca, const char *isbn)
{
    size_t i;

    if (biblioteca == NULL || isbn == NULL) {
        return NULL;
    }
    for (i = 0; i < biblioteca->libros.cantidad; i++) {
        if (texto_igual(biblioteca->libros.datos[i].isbn, isbn)) {
            return &biblioteca->libros.datos[i];
        }
    }
    return NULL;
}

static bool preparar_libro(const char *titulo, const char *autor, const char *isbn, int ejemplares_totales,
                           Libro *destino, Error *error)
{
    Libro libro;

    if (!texto_validar(titulo, BIBLIOTECA_TITULO_MAX, error)) {
        return false;
    }
    if (!texto_validar(autor, BIBLIOTECA_AUTOR_MAX, error)) {
        return false;
    }
    if (!texto_validar(isbn, BIBLIOTECA_ISBN_MAX, error)) {
        return false;
    }
    if (ejemplares_totales < 1) {
        return error_establecer(error, ERROR_CANTIDAD_INVALIDA, "Los ejemplares totales deben ser al menos 1");
    }

    libro.id = 0;
    libro.ejemplares_totales = ejemplares_totales;
    if (!texto_copiar(libro.titulo, sizeof libro.titulo, titulo, error) ||
        !texto_copiar(libro.autor, sizeof libro.autor, autor, error) ||
        !texto_copiar(libro.isbn, sizeof libro.isbn, isbn, error)) {
        return false;
    }

    *destino = libro;
    return true;
}

static size_t contar_prestamos_activos(const Biblioteca *biblioteca, int libro_id)
{
    size_t activos = 0;
    size_t i;

    if (biblioteca == NULL) {
        return 0;
    }
    for (i = 0; i < biblioteca->prestamos.cantidad; i++) {
        const Prestamo *prestamo = &biblioteca->prestamos.datos[i];
        if (prestamo->libro_id == libro_id && !prestamo->tiene_devolucion) {
            activos++;
        }
    }
    return activos;
}

static bool libro_tiene_prestamos(const Biblioteca *biblioteca, int libro_id)
{
    size_t i;

    if (biblioteca == NULL) {
        return false;
    }
    for (i = 0; i < biblioteca->prestamos.cantidad; i++) {
        if (biblioteca->prestamos.datos[i].libro_id == libro_id) {
            return true;
        }
    }
    return false;
}

bool catalogo_registrar(Biblioteca *biblioteca, const char *titulo, const char *autor, const char *isbn,
                        int ejemplares_totales, Libro *salida, Error *error)
{
    Libro libro;

    if (biblioteca == NULL) {
        return error_establecer(error, ERROR_ARGUMENTO, "La biblioteca no es valida");
    }
    if (!preparar_libro(titulo, autor, isbn, ejemplares_totales, &libro, error)) {
        return false;
    }
    if (buscar_libro_por_isbn(biblioteca, isbn) != NULL) {
        return error_establecer(error, ERROR_ISBN_DUPLICADO, "Ya existe un libro con ese ISBN");
    }

    libro.id = biblioteca_nuevo_id_libro(biblioteca, error);
    if (libro.id == 0) {
        return false;
    }
    if (!libro_arreglo_agregar(&biblioteca->libros, libro, error)) {
        return false;
    }
    if (salida != NULL) {
        *salida = libro;
    }
    return true;
}

const Libro *catalogo_buscar_por_id(const Biblioteca *biblioteca, int id, Error *error)
{
    const Libro *libro = buscar_libro(biblioteca, id);

    if (libro == NULL) {
        error_establecer(error, ERROR_NO_ENCONTRADO, "No existe un libro con ese identificador");
    }
    return libro;
}

const Libro *catalogo_buscar_por_isbn(const Biblioteca *biblioteca, const char *isbn, Error *error)
{
    const Libro *libro;

    if (isbn == NULL || isbn[0] == '\0') {
        error_establecer(error, ERROR_ARGUMENTO, "El ISBN de busqueda no es valido");
        return NULL;
    }
    libro = buscar_libro_por_isbn(biblioteca, isbn);
    if (libro == NULL) {
        error_establecer(error, ERROR_NO_ENCONTRADO, "No existe un libro con ese ISBN");
    }
    return libro;
}

const LibroArreglo *catalogo_listar(const Biblioteca *biblioteca)
{
    if (biblioteca == NULL) {
        return NULL;
    }
    return &biblioteca->libros;
}

bool catalogo_modificar(Biblioteca *biblioteca, int id, const char *titulo, const char *autor, const char *isbn,
                        int ejemplares_totales, Error *error)
{
    Libro libro;
    Libro *actual;
    const Libro *conflicto;
    size_t activos;

    if (biblioteca == NULL) {
        return error_establecer(error, ERROR_ARGUMENTO, "La biblioteca no es valida");
    }
    actual = buscar_libro_mutable(biblioteca, id);
    if (actual == NULL) {
        return error_establecer(error, ERROR_NO_ENCONTRADO, "No existe un libro con ese identificador");
    }
    if (!preparar_libro(titulo, autor, isbn, ejemplares_totales, &libro, error)) {
        return false;
    }

    conflicto = buscar_libro_por_isbn(biblioteca, isbn);
    if (conflicto != NULL && conflicto->id != id) {
        return error_establecer(error, ERROR_ISBN_DUPLICADO, "Ya existe otro libro con ese ISBN");
    }

    activos = contar_prestamos_activos(biblioteca, id);
    if ((size_t)ejemplares_totales < activos) {
        return error_establecer(error, ERROR_CANTIDAD_INVALIDA,
                                "No se puede reducir por debajo de los prestamos activos");
    }

    libro.id = id;
    *actual = libro;
    return true;
}

bool catalogo_eliminar(Biblioteca *biblioteca, int id, Error *error)
{
    size_t indice;
    bool encontrado = false;

    if (biblioteca == NULL) {
        return error_establecer(error, ERROR_ARGUMENTO, "La biblioteca no es valida");
    }
    for (indice = 0; indice < biblioteca->libros.cantidad; indice++) {
        if (biblioteca->libros.datos[indice].id == id) {
            encontrado = true;
            break;
        }
    }
    if (!encontrado) {
        return error_establecer(error, ERROR_NO_ENCONTRADO, "No existe un libro con ese identificador");
    }
    if (libro_tiene_prestamos(biblioteca, id)) {
        return error_establecer(error, ERROR_CON_REFERENCIAS, "El libro tiene prestamos asociados");
    }
    return libro_arreglo_eliminar(&biblioteca->libros, indice, error);
}

bool catalogo_disponibilidad(const Biblioteca *biblioteca, int id, int *disponibles, Error *error)
{
    const Libro *libro;
    size_t activos;

    if (biblioteca == NULL || disponibles == NULL) {
        return error_establecer(error, ERROR_ARGUMENTO, "Los datos de disponibilidad no son validos");
    }
    libro = buscar_libro(biblioteca, id);
    if (libro == NULL) {
        return error_establecer(error, ERROR_NO_ENCONTRADO, "No existe un libro con ese identificador");
    }

    activos = contar_prestamos_activos(biblioteca, id);
    if (activos >= (size_t)libro->ejemplares_totales) {
        *disponibles = 0;
    } else {
        *disponibles = libro->ejemplares_totales - (int)activos;
    }
    return true;
}
