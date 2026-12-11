#include "pruebas.h"

#include <string.h>

#include "biblioteca/catalogo.h"

static void agregar_prestamo_prueba(Biblioteca *biblioteca, int id, int libro_id, bool devuelto)
{
    Prestamo prestamo = {0};
    Error error;

    error_limpiar(&error);
    prestamo.id = id;
    prestamo.libro_id = libro_id;
    prestamo.persona_id = 1;
    prestamo.tiene_devolucion = devuelto;
    AFIRMAR(prestamo_arreglo_agregar(&biblioteca->prestamos, prestamo, &error));
}

static void caso_registro_valido(void)
{
    Biblioteca biblioteca;
    Error error;
    Libro libro;

    error_limpiar(&error);
    biblioteca_inicializar(&biblioteca);

    AFIRMAR(catalogo_registrar(&biblioteca, "Cien anios de soledad", "Gabriel Garcia Marquez", "978-0307474728", 3,
                               &libro, &error));
    AFIRMAR_IGUAL_INT(1, libro.id);
    AFIRMAR_TEXTO("Cien anios de soledad", libro.titulo);
    AFIRMAR_TEXTO("Gabriel Garcia Marquez", libro.autor);
    AFIRMAR_TEXTO("978-0307474728", libro.isbn);
    AFIRMAR_IGUAL_INT(3, libro.ejemplares_totales);
    AFIRMAR_IGUAL_INT(1, biblioteca.libros.cantidad);
    AFIRMAR_IGUAL_INT(2, biblioteca.siguiente_id_libro);

    biblioteca_destruir(&biblioteca);
}

static void caso_registro_invalido(void)
{
    Biblioteca biblioteca;
    Error error;
    char titulo[129];
    char titulo_largo[129];

    memset(titulo, 'a', 127);
    titulo[127] = '\0';
    memset(titulo_largo, 'a', 128);
    titulo_largo[128] = '\0';

    error_limpiar(&error);
    biblioteca_inicializar(&biblioteca);

    AFIRMAR(!catalogo_registrar(&biblioteca, "", "Autor", "ISBN-1", 1, NULL, &error));
    AFIRMAR_IGUAL_INT(ERROR_TEXTO_VACIO, error.codigo);

    error_limpiar(&error);
    AFIRMAR(!catalogo_registrar(&biblioteca, "Titulo", "", "ISBN-2", 1, NULL, &error));
    AFIRMAR_IGUAL_INT(ERROR_TEXTO_VACIO, error.codigo);

    error_limpiar(&error);
    AFIRMAR(!catalogo_registrar(&biblioteca, "Titulo", "Autor", "", 1, NULL, &error));
    AFIRMAR_IGUAL_INT(ERROR_TEXTO_VACIO, error.codigo);

    error_limpiar(&error);
    AFIRMAR(!catalogo_registrar(&biblioteca, "Titulo", "Autor", "ISBN-3", 0, NULL, &error));
    AFIRMAR_IGUAL_INT(ERROR_CANTIDAD_INVALIDA, error.codigo);

    error_limpiar(&error);
    AFIRMAR(!catalogo_registrar(&biblioteca, "Titulo", "Autor", "ISBN-4", -5, NULL, &error));
    AFIRMAR_IGUAL_INT(ERROR_CANTIDAD_INVALIDA, error.codigo);

    error_limpiar(&error);
    AFIRMAR(!catalogo_registrar(&biblioteca, titulo_largo, "Autor", "ISBN-5", 1, NULL, &error));
    AFIRMAR_IGUAL_INT(ERROR_TEXTO_LARGO, error.codigo);

    AFIRMAR_IGUAL_INT(0, biblioteca.libros.cantidad);
    AFIRMAR_IGUAL_INT(1, biblioteca.siguiente_id_libro);

    AFIRMAR(catalogo_registrar(&biblioteca, titulo, "Autor", "ISBN-6", 1, NULL, &error));
    AFIRMAR_IGUAL_INT(1, biblioteca.libros.cantidad);

    biblioteca_destruir(&biblioteca);
}

static void caso_isbn_duplicado(void)
{
    Biblioteca biblioteca;
    Error error;

    error_limpiar(&error);
    biblioteca_inicializar(&biblioteca);
    AFIRMAR(catalogo_registrar(&biblioteca, "Libro uno", "Autor", "ISBN-1", 1, NULL, &error));

    error_limpiar(&error);
    AFIRMAR(!catalogo_registrar(&biblioteca, "Libro dos", "Autor", "ISBN-1", 2, NULL, &error));
    AFIRMAR_IGUAL_INT(ERROR_ISBN_DUPLICADO, error.codigo);
    AFIRMAR_IGUAL_INT(1, biblioteca.libros.cantidad);

    biblioteca_destruir(&biblioteca);
}

static void caso_listado_y_consulta(void)
{
    Biblioteca biblioteca;
    Error error;
    const LibroArreglo *libros;
    const Libro *libro;
    int disponibles = -1;

    error_limpiar(&error);
    biblioteca_inicializar(&biblioteca);

    libros = catalogo_listar(&biblioteca);
    AFIRMAR_NO_NULO(libros);
    AFIRMAR_IGUAL_INT(0, libros->cantidad);
    AFIRMAR_NULO(catalogo_listar(NULL));

    AFIRMAR(catalogo_registrar(&biblioteca, "Uno", "Autor uno", "ISBN-1", 1, NULL, &error));
    AFIRMAR(catalogo_registrar(&biblioteca, "Dos", "Autor dos", "ISBN-2", 2, NULL, &error));

    libros = catalogo_listar(&biblioteca);
    AFIRMAR_IGUAL_INT(2, libros->cantidad);
    AFIRMAR_TEXTO("Uno", libros->datos[0].titulo);
    AFIRMAR_TEXTO("Dos", libros->datos[1].titulo);

    libro = catalogo_buscar_por_id(&biblioteca, 2, &error);
    AFIRMAR_NO_NULO(libro);
    AFIRMAR_TEXTO("Dos", libro->titulo);
    AFIRMAR_IGUAL_INT(2, libro->ejemplares_totales);
    AFIRMAR(catalogo_disponibilidad(&biblioteca, 2, &disponibles, &error));
    AFIRMAR_IGUAL_INT(2, disponibles);

    libro = catalogo_buscar_por_isbn(&biblioteca, "ISBN-1", &error);
    AFIRMAR_NO_NULO(libro);
    AFIRMAR_IGUAL_INT(1, libro->id);

    error_limpiar(&error);
    AFIRMAR_NULO(catalogo_buscar_por_id(&biblioteca, 99, &error));
    AFIRMAR_IGUAL_INT(ERROR_NO_ENCONTRADO, error.codigo);

    error_limpiar(&error);
    AFIRMAR_NULO(catalogo_buscar_por_isbn(&biblioteca, "NO-EXISTE", &error));
    AFIRMAR_IGUAL_INT(ERROR_NO_ENCONTRADO, error.codigo);

    error_limpiar(&error);
    AFIRMAR_NULO(catalogo_buscar_por_isbn(&biblioteca, "", &error));
    AFIRMAR_IGUAL_INT(ERROR_ARGUMENTO, error.codigo);

    biblioteca_destruir(&biblioteca);
}

static void caso_modificacion(void)
{
    Biblioteca biblioteca;
    Error error;
    Libro libro;

    error_limpiar(&error);
    biblioteca_inicializar(&biblioteca);
    AFIRMAR(catalogo_registrar(&biblioteca, "Original", "Autor original", "ISBN-1", 2, &libro, &error));
    AFIRMAR(catalogo_registrar(&biblioteca, "Otro", "Otro autor", "ISBN-2", 1, NULL, &error));

    AFIRMAR(catalogo_modificar(&biblioteca, libro.id, "Nuevo titulo", "Nuevo autor", "ISBN-1", 5, &error));
    libro = *catalogo_buscar_por_id(&biblioteca, libro.id, &error);
    AFIRMAR_IGUAL_INT(1, libro.id);
    AFIRMAR_TEXTO("Nuevo titulo", libro.titulo);
    AFIRMAR_TEXTO("Nuevo autor", libro.autor);
    AFIRMAR_TEXTO("ISBN-1", libro.isbn);
    AFIRMAR_IGUAL_INT(5, libro.ejemplares_totales);

    error_limpiar(&error);
    AFIRMAR(!catalogo_modificar(&biblioteca, libro.id, "Nuevo titulo", "Nuevo autor", "ISBN-2", 5, &error));
    AFIRMAR_IGUAL_INT(ERROR_ISBN_DUPLICADO, error.codigo);
    AFIRMAR_TEXTO("ISBN-1", catalogo_buscar_por_id(&biblioteca, libro.id, &error)->isbn);

    error_limpiar(&error);
    AFIRMAR(!catalogo_modificar(&biblioteca, 99, "Titulo", "Autor", "ISBN-9", 1, &error));
    AFIRMAR_IGUAL_INT(ERROR_NO_ENCONTRADO, error.codigo);

    biblioteca_destruir(&biblioteca);
}

static void caso_modificacion_limite_prestamos(void)
{
    Biblioteca biblioteca;
    Error error;
    Libro libro;

    error_limpiar(&error);
    biblioteca_inicializar(&biblioteca);
    AFIRMAR(catalogo_registrar(&biblioteca, "Libro", "Autor", "ISBN-1", 3, &libro, &error));
    agregar_prestamo_prueba(&biblioteca, 1, libro.id, false);
    agregar_prestamo_prueba(&biblioteca, 2, libro.id, false);
    agregar_prestamo_prueba(&biblioteca, 3, libro.id, true);

    error_limpiar(&error);
    AFIRMAR(!catalogo_modificar(&biblioteca, libro.id, "Libro", "Autor", "ISBN-1", 1, &error));
    AFIRMAR_IGUAL_INT(ERROR_CANTIDAD_INVALIDA, error.codigo);
    AFIRMAR_IGUAL_INT(3, catalogo_buscar_por_id(&biblioteca, libro.id, &error)->ejemplares_totales);

    AFIRMAR(catalogo_modificar(&biblioteca, libro.id, "Libro", "Autor", "ISBN-1", 2, &error));
    AFIRMAR_IGUAL_INT(2, catalogo_buscar_por_id(&biblioteca, libro.id, &error)->ejemplares_totales);

    biblioteca_destruir(&biblioteca);
}

static void caso_eliminacion(void)
{
    Biblioteca biblioteca;
    Error error;
    Libro primero;
    Libro segundo;

    error_limpiar(&error);
    biblioteca_inicializar(&biblioteca);
    AFIRMAR(catalogo_registrar(&biblioteca, "Primero", "Autor", "ISBN-1", 1, &primero, &error));
    AFIRMAR(catalogo_registrar(&biblioteca, "Segundo", "Autor", "ISBN-2", 1, &segundo, &error));

    AFIRMAR(catalogo_eliminar(&biblioteca, primero.id, &error));
    AFIRMAR_IGUAL_INT(1, biblioteca.libros.cantidad);
    AFIRMAR_IGUAL_INT(segundo.id, biblioteca.libros.datos[0].id);

    error_limpiar(&error);
    AFIRMAR(!catalogo_eliminar(&biblioteca, 99, &error));
    AFIRMAR_IGUAL_INT(ERROR_NO_ENCONTRADO, error.codigo);

    agregar_prestamo_prueba(&biblioteca, 1, segundo.id, true);
    error_limpiar(&error);
    AFIRMAR(!catalogo_eliminar(&biblioteca, segundo.id, &error));
    AFIRMAR_IGUAL_INT(ERROR_CON_REFERENCIAS, error.codigo);
    AFIRMAR_IGUAL_INT(1, biblioteca.libros.cantidad);

    biblioteca_destruir(&biblioteca);
}

static void caso_eliminacion_con_prestamo_activo(void)
{
    Biblioteca biblioteca;
    Error error;
    Libro libro;

    error_limpiar(&error);
    biblioteca_inicializar(&biblioteca);
    AFIRMAR(catalogo_registrar(&biblioteca, "Libro", "Autor", "ISBN-1", 2, &libro, &error));
    agregar_prestamo_prueba(&biblioteca, 1, libro.id, false);

    error_limpiar(&error);
    AFIRMAR(!catalogo_eliminar(&biblioteca, libro.id, &error));
    AFIRMAR_IGUAL_INT(ERROR_CON_REFERENCIAS, error.codigo);
    AFIRMAR_IGUAL_INT(1, biblioteca.libros.cantidad);

    biblioteca_destruir(&biblioteca);
}

static void caso_disponibilidad(void)
{
    Biblioteca biblioteca;
    Error error;
    Libro libro;
    int disponibles = -1;

    error_limpiar(&error);
    biblioteca_inicializar(&biblioteca);
    AFIRMAR(catalogo_registrar(&biblioteca, "Libro", "Autor", "ISBN-1", 3, &libro, &error));

    AFIRMAR(catalogo_disponibilidad(&biblioteca, libro.id, &disponibles, &error));
    AFIRMAR_IGUAL_INT(3, disponibles);

    agregar_prestamo_prueba(&biblioteca, 1, libro.id, false);
    AFIRMAR(catalogo_disponibilidad(&biblioteca, libro.id, &disponibles, &error));
    AFIRMAR_IGUAL_INT(2, disponibles);

    agregar_prestamo_prueba(&biblioteca, 2, libro.id, false);
    AFIRMAR(catalogo_disponibilidad(&biblioteca, libro.id, &disponibles, &error));
    AFIRMAR_IGUAL_INT(1, disponibles);

    biblioteca.prestamos.datos[0].tiene_devolucion = true;
    AFIRMAR(catalogo_disponibilidad(&biblioteca, libro.id, &disponibles, &error));
    AFIRMAR_IGUAL_INT(2, disponibles);

    agregar_prestamo_prueba(&biblioteca, 3, libro.id, false);
    agregar_prestamo_prueba(&biblioteca, 4, libro.id, false);
    AFIRMAR(catalogo_disponibilidad(&biblioteca, libro.id, &disponibles, &error));
    AFIRMAR_IGUAL_INT(0, disponibles);

    agregar_prestamo_prueba(&biblioteca, 5, libro.id, false);
    AFIRMAR(catalogo_disponibilidad(&biblioteca, libro.id, &disponibles, &error));
    AFIRMAR_IGUAL_INT(0, disponibles);

    error_limpiar(&error);
    AFIRMAR(!catalogo_disponibilidad(&biblioteca, 99, &disponibles, &error));
    AFIRMAR_IGUAL_INT(ERROR_NO_ENCONTRADO, error.codigo);

    error_limpiar(&error);
    AFIRMAR(!catalogo_disponibilidad(&biblioteca, libro.id, NULL, &error));
    AFIRMAR_IGUAL_INT(ERROR_ARGUMENTO, error.codigo);

    biblioteca_destruir(&biblioteca);
}

void pruebas_catalogo_ejecutar(void)
{
    pruebas_ejecutar("catalogo: registro valido", caso_registro_valido);
    pruebas_ejecutar("catalogo: registro invalido", caso_registro_invalido);
    pruebas_ejecutar("catalogo: ISBN duplicado", caso_isbn_duplicado);
    pruebas_ejecutar("catalogo: listado y consulta", caso_listado_y_consulta);
    pruebas_ejecutar("catalogo: modificacion", caso_modificacion);
    pruebas_ejecutar("catalogo: limite de prestamos al modificar", caso_modificacion_limite_prestamos);
    pruebas_ejecutar("catalogo: eliminacion", caso_eliminacion);
    pruebas_ejecutar("catalogo: eliminacion con prestamo activo", caso_eliminacion_con_prestamo_activo);
    pruebas_ejecutar("catalogo: disponibilidad calculada", caso_disponibilidad);
}
