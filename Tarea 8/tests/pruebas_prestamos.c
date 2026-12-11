#include "pruebas.h"

#include <string.h>

#include "biblioteca/catalogo.h"
#include "biblioteca/personas.h"
#include "biblioteca/prestamos.h"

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

static Fecha fecha_invalida(int anio, int mes, int dia)
{
    Fecha fecha;

    fecha.anio = anio;
    fecha.mes = mes;
    fecha.dia = dia;
    AFIRMAR(!fecha_valida(fecha));
    return fecha;
}

static void preparar_ambiente(Biblioteca *biblioteca, Libro *libro, Persona *persona, int ejemplares)
{
    Error error;

    error_limpiar(&error);
    AFIRMAR(catalogo_registrar(biblioteca, "Libro", "Autor", "ISBN-1", ejemplares, libro, &error));
    AFIRMAR(personas_registrar_estudiante(biblioteca, "MAT-1", "Ana Perez", persona, &error));
}

static void caso_registro_exitoso(void)
{
    Biblioteca biblioteca;
    Error error;
    Libro libro;
    Persona persona;
    Prestamo prestamo;
    int disponibles = -1;

    error_limpiar(&error);
    biblioteca_inicializar(&biblioteca);
    preparar_ambiente(&biblioteca, &libro, &persona, 1);

    AFIRMAR(prestamos_registrar(&biblioteca, libro.id, persona.id, fecha_crear("2026-01-10"),
                                fecha_crear("2026-01-24"), &prestamo, &error));
    AFIRMAR_IGUAL_INT(1, prestamo.id);
    AFIRMAR_IGUAL_INT(libro.id, prestamo.libro_id);
    AFIRMAR_IGUAL_INT(persona.id, prestamo.persona_id);
    AFIRMAR(!prestamo.tiene_devolucion);
    AFIRMAR(fecha_igual(fecha_crear("2026-01-10"), prestamo.fecha_prestamo));
    AFIRMAR(fecha_igual(fecha_crear("2026-01-24"), prestamo.fecha_vencimiento));
    AFIRMAR_IGUAL_INT(1, biblioteca.prestamos.cantidad);
    AFIRMAR_IGUAL_INT(2, biblioteca.siguiente_id_prestamo);
    AFIRMAR(catalogo_disponibilidad(&biblioteca, libro.id, &disponibles, &error));
    AFIRMAR_IGUAL_INT(0, disponibles);

    biblioteca_destruir(&biblioteca);
}

static void caso_rechazos_registro(void)
{
    Biblioteca biblioteca;
    Error error;
    Libro libro_uno;
    Libro libro_dos;
    Persona persona;
    Persona inactiva;
    int disponibles = -1;

    error_limpiar(&error);
    biblioteca_inicializar(&biblioteca);
    preparar_ambiente(&biblioteca, &libro_uno, &persona, 1);
    AFIRMAR(catalogo_registrar(&biblioteca, "Libro dos", "Autor", "ISBN-2", 2, &libro_dos, &error));
    AFIRMAR(personas_registrar_estudiante(&biblioteca, "MAT-2", "Luis Gomez", &inactiva, &error));
    AFIRMAR(personas_modificar(&biblioteca, inactiva.id, "MAT-2", "Luis Gomez", false, &error));

    AFIRMAR(prestamos_registrar(&biblioteca, libro_uno.id, persona.id, fecha_crear("2026-01-10"),
                                fecha_crear("2026-01-24"), NULL, &error));

    error_limpiar(&error);
    AFIRMAR(!prestamos_registrar(&biblioteca, libro_uno.id, persona.id, fecha_crear("2026-01-11"),
                                 fecha_crear("2026-01-25"), NULL, &error));
    AFIRMAR_IGUAL_INT(ERROR_SIN_DISPONIBILIDAD, error.codigo);
    AFIRMAR_IGUAL_INT(1, biblioteca.prestamos.cantidad);
    AFIRMAR_IGUAL_INT(2, biblioteca.siguiente_id_prestamo);

    error_limpiar(&error);
    AFIRMAR(!prestamos_registrar(&biblioteca, libro_dos.id, inactiva.id, fecha_crear("2026-01-12"),
                                 fecha_crear("2026-01-26"), NULL, &error));
    AFIRMAR_IGUAL_INT(ERROR_PERSONA_INACTIVA, error.codigo);
    AFIRMAR_IGUAL_INT(1, biblioteca.prestamos.cantidad);

    error_limpiar(&error);
    AFIRMAR(!prestamos_registrar(&biblioteca, 99, persona.id, fecha_crear("2026-01-12"),
                                 fecha_crear("2026-01-26"), NULL, &error));
    AFIRMAR_IGUAL_INT(ERROR_NO_ENCONTRADO, error.codigo);

    error_limpiar(&error);
    AFIRMAR(!prestamos_registrar(&biblioteca, libro_dos.id, 99, fecha_crear("2026-01-12"),
                                 fecha_crear("2026-01-26"), NULL, &error));
    AFIRMAR_IGUAL_INT(ERROR_NO_ENCONTRADO, error.codigo);

    error_limpiar(&error);
    AFIRMAR(!prestamos_registrar(&biblioteca, libro_dos.id, persona.id, fecha_crear("2026-01-12"),
                                 fecha_crear("2026-01-12"), NULL, &error));
    AFIRMAR_IGUAL_INT(ERROR_VENCIMIENTO_INVALIDO, error.codigo);

    error_limpiar(&error);
    AFIRMAR(!prestamos_registrar(&biblioteca, libro_dos.id, persona.id, fecha_crear("2026-01-12"),
                                 fecha_crear("2026-01-11"), NULL, &error));
    AFIRMAR_IGUAL_INT(ERROR_VENCIMIENTO_INVALIDO, error.codigo);

    error_limpiar(&error);
    AFIRMAR(!prestamos_registrar(&biblioteca, libro_dos.id, persona.id, fecha_invalida(2026, 2, 30),
                                 fecha_crear("2026-03-10"), NULL, &error));
    AFIRMAR_IGUAL_INT(ERROR_FECHA_INVALIDA, error.codigo);

    error_limpiar(&error);
    AFIRMAR(!prestamos_registrar(&biblioteca, libro_dos.id, persona.id, fecha_crear("2026-01-12"),
                                 fecha_invalida(2025, 2, 29), NULL, &error));
    AFIRMAR_IGUAL_INT(ERROR_FECHA_INVALIDA, error.codigo);

    AFIRMAR_IGUAL_INT(1, biblioteca.prestamos.cantidad);
    AFIRMAR_IGUAL_INT(2, biblioteca.siguiente_id_prestamo);
    AFIRMAR(catalogo_disponibilidad(&biblioteca, libro_dos.id, &disponibles, &error));
    AFIRMAR_IGUAL_INT(2, disponibles);

    biblioteca_destruir(&biblioteca);
}

static void caso_devoluciones(void)
{
    Biblioteca biblioteca;
    Error error;
    Libro libro;
    Persona persona;
    Prestamo prestamo;
    Prestamo segundo;
    int disponibles = -1;

    error_limpiar(&error);
    biblioteca_inicializar(&biblioteca);
    preparar_ambiente(&biblioteca, &libro, &persona, 1);

    AFIRMAR(prestamos_registrar(&biblioteca, libro.id, persona.id, fecha_crear("2026-01-10"),
                                fecha_crear("2026-01-24"), &prestamo, NULL));

    error_limpiar(&error);
    AFIRMAR(!prestamos_devolver(&biblioteca, prestamo.id, fecha_crear("2026-01-09"), &error));
    AFIRMAR_IGUAL_INT(ERROR_FECHA_INVALIDA, error.codigo);
    AFIRMAR(!biblioteca.prestamos.datos[0].tiene_devolucion);
    AFIRMAR(catalogo_disponibilidad(&biblioteca, libro.id, &disponibles, &error));
    AFIRMAR_IGUAL_INT(0, disponibles);

    error_limpiar(&error);
    AFIRMAR(!prestamos_devolver(&biblioteca, prestamo.id, fecha_invalida(2026, 2, 30), &error));
    AFIRMAR_IGUAL_INT(ERROR_FECHA_INVALIDA, error.codigo);
    AFIRMAR(!biblioteca.prestamos.datos[0].tiene_devolucion);

    AFIRMAR(prestamos_devolver(&biblioteca, prestamo.id, fecha_crear("2026-01-20"), &error));
    AFIRMAR(biblioteca.prestamos.datos[0].tiene_devolucion);
    AFIRMAR(fecha_igual(fecha_crear("2026-01-20"), biblioteca.prestamos.datos[0].fecha_devolucion));
    AFIRMAR(catalogo_disponibilidad(&biblioteca, libro.id, &disponibles, &error));
    AFIRMAR_IGUAL_INT(1, disponibles);

    error_limpiar(&error);
    AFIRMAR(!prestamos_devolver(&biblioteca, prestamo.id, fecha_crear("2026-01-21"), &error));
    AFIRMAR_IGUAL_INT(ERROR_PRESTAMO_YA_DEVUELTO, error.codigo);
    AFIRMAR(fecha_igual(fecha_crear("2026-01-20"), biblioteca.prestamos.datos[0].fecha_devolucion));

    error_limpiar(&error);
    AFIRMAR(!prestamos_devolver(&biblioteca, 99, fecha_crear("2026-01-21"), &error));
    AFIRMAR_IGUAL_INT(ERROR_NO_ENCONTRADO, error.codigo);

    AFIRMAR(prestamos_registrar(&biblioteca, libro.id, persona.id, fecha_crear("2026-02-01"),
                                fecha_crear("2026-02-15"), &segundo, &error));
    AFIRMAR(prestamos_devolver(&biblioteca, segundo.id, fecha_crear("2026-02-01"), &error));
    AFIRMAR(biblioteca.prestamos.datos[1].tiene_devolucion);

    biblioteca_destruir(&biblioteca);
}

static void caso_filtros(void)
{
    Biblioteca biblioteca;
    Error error;
    Libro libro_uno;
    Libro libro_dos;
    Persona persona_uno;
    Persona persona_dos;
    Prestamo uno;
    Prestamo dos;
    Prestamo tres;
    PrestamoArreglo filtrados = {0};
    const PrestamoArreglo *todos;

    error_limpiar(&error);
    biblioteca_inicializar(&biblioteca);
    AFIRMAR(catalogo_registrar(&biblioteca, "Uno", "Autor", "ISBN-1", 2, &libro_uno, &error));
    AFIRMAR(catalogo_registrar(&biblioteca, "Dos", "Autor", "ISBN-2", 2, &libro_dos, &error));
    AFIRMAR(personas_registrar_estudiante(&biblioteca, "MAT-1", "Ana", &persona_uno, &error));
    AFIRMAR(personas_registrar_empleado(&biblioteca, "EMP-2", "Luis", &persona_dos, &error));

    AFIRMAR(prestamos_registrar(&biblioteca, libro_uno.id, persona_uno.id, fecha_crear("2026-01-10"),
                                fecha_crear("2026-01-24"), &uno, &error));
    AFIRMAR(prestamos_registrar(&biblioteca, libro_dos.id, persona_uno.id, fecha_crear("2026-01-11"),
                                fecha_crear("2026-01-25"), &dos, &error));
    AFIRMAR(prestamos_registrar(&biblioteca, libro_uno.id, persona_dos.id, fecha_crear("2026-01-12"),
                                fecha_crear("2026-01-26"), &tres, &error));
    AFIRMAR(prestamos_devolver(&biblioteca, dos.id, fecha_crear("2026-01-20"), &error));

    todos = prestamos_listar(&biblioteca);
    AFIRMAR_NO_NULO(todos);
    AFIRMAR_IGUAL_INT(3, todos->cantidad);
    AFIRMAR_NO_NULO(prestamos_buscar_por_id(&biblioteca, tres.id, &error));
    error_limpiar(&error);
    AFIRMAR_NULO(prestamos_buscar_por_id(&biblioteca, 99, &error));
    AFIRMAR_IGUAL_INT(ERROR_NO_ENCONTRADO, error.codigo);

    AFIRMAR(prestamos_filtrar_por_persona(&biblioteca, persona_uno.id, &filtrados, &error));
    AFIRMAR_IGUAL_INT(2, filtrados.cantidad);
    AFIRMAR_IGUAL_INT(uno.id, filtrados.datos[0].id);
    AFIRMAR_IGUAL_INT(dos.id, filtrados.datos[1].id);
    prestamo_arreglo_liberar(&filtrados);

    AFIRMAR(prestamos_filtrar_por_libro(&biblioteca, libro_uno.id, &filtrados, &error));
    AFIRMAR_IGUAL_INT(2, filtrados.cantidad);
    AFIRMAR_IGUAL_INT(uno.id, filtrados.datos[0].id);
    AFIRMAR_IGUAL_INT(tres.id, filtrados.datos[1].id);
    prestamo_arreglo_liberar(&filtrados);

    AFIRMAR(prestamos_filtrar_por_estado(&biblioteca, PRESTAMO_ACTIVO, &filtrados, &error));
    AFIRMAR_IGUAL_INT(2, filtrados.cantidad);
    prestamo_arreglo_liberar(&filtrados);

    AFIRMAR(prestamos_filtrar_por_estado(&biblioteca, PRESTAMO_CERRADO, &filtrados, &error));
    AFIRMAR_IGUAL_INT(1, filtrados.cantidad);
    AFIRMAR_IGUAL_INT(dos.id, filtrados.datos[0].id);
    prestamo_arreglo_liberar(&filtrados);

    AFIRMAR(prestamos_filtrar_por_estado(&biblioteca, PRESTAMO_TODOS, &filtrados, &error));
    AFIRMAR_IGUAL_INT(3, filtrados.cantidad);
    prestamo_arreglo_liberar(&filtrados);

    error_limpiar(&error);
    AFIRMAR(!prestamos_filtrar_por_persona(&biblioteca, 99, &filtrados, &error));
    AFIRMAR_IGUAL_INT(ERROR_NO_ENCONTRADO, error.codigo);

    error_limpiar(&error);
    AFIRMAR(!prestamos_filtrar_por_libro(&biblioteca, 99, &filtrados, &error));
    AFIRMAR_IGUAL_INT(ERROR_NO_ENCONTRADO, error.codigo);

    error_limpiar(&error);
    AFIRMAR(!prestamos_filtrar_por_estado(&biblioteca, (EstadoPrestamo)99, &filtrados, &error));
    AFIRMAR_IGUAL_INT(ERROR_ARGUMENTO, error.codigo);

    biblioteca_destruir(&biblioteca);
}

static void caso_vencidos(void)
{
    Biblioteca biblioteca;
    Error error;
    Libro libro;
    Persona persona;
    Prestamo vencido;
    Prestamo vigente;
    Prestamo devuelto;
    PrestamoArreglo lista = {0};
    bool esta = false;

    error_limpiar(&error);
    biblioteca_inicializar(&biblioteca);
    preparar_ambiente(&biblioteca, &libro, &persona, 3);

    AFIRMAR(prestamos_registrar(&biblioteca, libro.id, persona.id, fecha_crear("2026-01-05"),
                                fecha_crear("2026-01-20"), &vencido, &error));
    AFIRMAR(prestamos_registrar(&biblioteca, libro.id, persona.id, fecha_crear("2026-01-10"),
                                fecha_crear("2026-02-10"), &vigente, &error));
    AFIRMAR(prestamos_registrar(&biblioteca, libro.id, persona.id, fecha_crear("2026-01-01"),
                                fecha_crear("2026-01-15"), &devuelto, &error));
    AFIRMAR(prestamos_devolver(&biblioteca, devuelto.id, fecha_crear("2026-01-25"), &error));

    AFIRMAR(prestamos_esta_vencido(&vencido, fecha_crear("2026-02-01"), &esta, &error));
    AFIRMAR(esta);
    AFIRMAR(prestamos_esta_vencido(&vigente, fecha_crear("2026-02-01"), &esta, &error));
    AFIRMAR(!esta);
    AFIRMAR(prestamos_esta_vencido(&biblioteca.prestamos.datos[2], fecha_crear("2026-02-01"), &esta, &error));
    AFIRMAR(!esta);
    AFIRMAR(prestamos_esta_vencido(&vigente, fecha_crear("2026-02-10"), &esta, &error));
    AFIRMAR(!esta);

    AFIRMAR(prestamos_listar_vencidos(&biblioteca, fecha_crear("2026-02-01"), &lista, &error));
    AFIRMAR_IGUAL_INT(1, lista.cantidad);
    AFIRMAR_IGUAL_INT(vencido.id, lista.datos[0].id);
    prestamo_arreglo_liberar(&lista);

    error_limpiar(&error);
    AFIRMAR(!prestamos_esta_vencido(&vigente, fecha_invalida(2026, 2, 30), &esta, &error));
    AFIRMAR_IGUAL_INT(ERROR_FECHA_INVALIDA, error.codigo);

    error_limpiar(&error);
    AFIRMAR(!prestamos_listar_vencidos(&biblioteca, fecha_invalida(2026, 13, 1), &lista, &error));
    AFIRMAR_IGUAL_INT(ERROR_FECHA_INVALIDA, error.codigo);

    biblioteca_destruir(&biblioteca);
}

void pruebas_prestamos_ejecutar(void)
{
    pruebas_ejecutar("prestamos: registro exitoso", caso_registro_exitoso);
    pruebas_ejecutar("prestamos: rechazos de registro", caso_rechazos_registro);
    pruebas_ejecutar("prestamos: devoluciones", caso_devoluciones);
    pruebas_ejecutar("prestamos: filtros y consulta", caso_filtros);
    pruebas_ejecutar("prestamos: deteccion de vencidos", caso_vencidos);
}
