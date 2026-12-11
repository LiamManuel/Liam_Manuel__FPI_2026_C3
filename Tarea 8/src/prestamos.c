#include "biblioteca/prestamos.h"

#include <stddef.h>

#include "biblioteca/catalogo.h"
#include "biblioteca/personas.h"

static const Prestamo *buscar_prestamo(const Biblioteca *biblioteca, int id)
{
    size_t i;

    if (biblioteca == NULL) {
        return NULL;
    }
    for (i = 0; i < biblioteca->prestamos.cantidad; i++) {
        if (biblioteca->prestamos.datos[i].id == id) {
            return &biblioteca->prestamos.datos[i];
        }
    }
    return NULL;
}

static Prestamo *buscar_prestamo_mutable(Biblioteca *biblioteca, int id)
{
    size_t i;

    if (biblioteca == NULL) {
        return NULL;
    }
    for (i = 0; i < biblioteca->prestamos.cantidad; i++) {
        if (biblioteca->prestamos.datos[i].id == id) {
            return &biblioteca->prestamos.datos[i];
        }
    }
    return NULL;
}

static bool validar_fecha(Fecha fecha, const char *mensaje, Error *error)
{
    if (!fecha_valida(fecha)) {
        return error_establecer(error, ERROR_FECHA_INVALIDA, mensaje);
    }
    return true;
}

static bool preparar_salida(PrestamoArreglo *salida, Error *error)
{
    if (salida == NULL) {
        return error_establecer(error, ERROR_ARGUMENTO, "El arreglo de salida no es valido");
    }
    salida->datos = NULL;
    salida->cantidad = 0;
    salida->capacidad = 0;
    return true;
}

static bool copiar_si(PrestamoArreglo *salida, const Prestamo *prestamo, bool incluir, Error *error)
{
    if (!incluir) {
        return true;
    }
    return prestamo_arreglo_agregar(salida, *prestamo, error);
}

bool prestamos_registrar(Biblioteca *biblioteca, int libro_id, int persona_id, Fecha fecha_prestamo,
                         Fecha fecha_vencimiento, Prestamo *salida, Error *error)
{
    const Persona *persona;
    Prestamo prestamo;
    int disponibles = 0;
    int nuevo_id;

    if (biblioteca == NULL) {
        return error_establecer(error, ERROR_ARGUMENTO, "La biblioteca no es valida");
    }
    if (!validar_fecha(fecha_prestamo, "La fecha de prestamo no existe en el calendario", error)) {
        return false;
    }
    if (!validar_fecha(fecha_vencimiento, "La fecha de vencimiento no existe en el calendario", error)) {
        return false;
    }
    if (fecha_comparar(fecha_vencimiento, fecha_prestamo) <= 0) {
        return error_establecer(error, ERROR_VENCIMIENTO_INVALIDO,
                                "El vencimiento debe ser posterior a la fecha de prestamo");
    }
    if (catalogo_buscar_por_id(biblioteca, libro_id, error) == NULL) {
        return false;
    }
    persona = personas_buscar_por_id(biblioteca, persona_id, error);
    if (persona == NULL) {
        return false;
    }
    if (!persona->activo) {
        return error_establecer(error, ERROR_PERSONA_INACTIVA, "La persona esta desactivada");
    }
    if (!catalogo_disponibilidad(biblioteca, libro_id, &disponibles, error)) {
        return false;
    }
    if (disponibles <= 0) {
        return error_establecer(error, ERROR_SIN_DISPONIBILIDAD, "No hay ejemplares disponibles del libro");
    }

    if (!prestamo_arreglo_reservar(&biblioteca->prestamos, biblioteca->prestamos.cantidad + 1, error)) {
        return false;
    }
    nuevo_id = biblioteca_nuevo_id_prestamo(biblioteca, error);
    if (nuevo_id == 0) {
        return false;
    }

    prestamo.id = nuevo_id;
    prestamo.libro_id = libro_id;
    prestamo.persona_id = persona_id;
    prestamo.fecha_prestamo = fecha_prestamo;
    prestamo.fecha_vencimiento = fecha_vencimiento;
    prestamo.tiene_devolucion = false;
    prestamo.fecha_devolucion.anio = 0;
    prestamo.fecha_devolucion.mes = 0;
    prestamo.fecha_devolucion.dia = 0;

    if (!prestamo_arreglo_agregar(&biblioteca->prestamos, prestamo, error)) {
        return false;
    }
    if (salida != NULL) {
        *salida = prestamo;
    }
    return true;
}

bool prestamos_devolver(Biblioteca *biblioteca, int prestamo_id, Fecha fecha_devolucion, Error *error)
{
    Prestamo *prestamo;

    if (biblioteca == NULL) {
        return error_establecer(error, ERROR_ARGUMENTO, "La biblioteca no es valida");
    }
    if (!validar_fecha(fecha_devolucion, "La fecha de devolucion no existe en el calendario", error)) {
        return false;
    }
    prestamo = buscar_prestamo_mutable(biblioteca, prestamo_id);
    if (prestamo == NULL) {
        return error_establecer(error, ERROR_NO_ENCONTRADO, "No existe un prestamo con ese identificador");
    }
    if (prestamo->tiene_devolucion) {
        return error_establecer(error, ERROR_PRESTAMO_YA_DEVUELTO, "El prestamo ya fue devuelto");
    }
    if (fecha_comparar(fecha_devolucion, prestamo->fecha_prestamo) < 0) {
        return error_establecer(error, ERROR_FECHA_INVALIDA,
                                "La devolucion no puede ser anterior a la fecha de prestamo");
    }

    prestamo->tiene_devolucion = true;
    prestamo->fecha_devolucion = fecha_devolucion;
    return true;
}

const Prestamo *prestamos_buscar_por_id(const Biblioteca *biblioteca, int id, Error *error)
{
    const Prestamo *prestamo = buscar_prestamo(biblioteca, id);

    if (prestamo == NULL) {
        error_establecer(error, ERROR_NO_ENCONTRADO, "No existe un prestamo con ese identificador");
    }
    return prestamo;
}

const PrestamoArreglo *prestamos_listar(const Biblioteca *biblioteca)
{
    if (biblioteca == NULL) {
        return NULL;
    }
    return &biblioteca->prestamos;
}

bool prestamos_filtrar_por_persona(const Biblioteca *biblioteca, int persona_id, PrestamoArreglo *salida,
                                   Error *error)
{
    size_t i;

    if (biblioteca == NULL) {
        return error_establecer(error, ERROR_ARGUMENTO, "La biblioteca no es valida");
    }
    if (personas_buscar_por_id(biblioteca, persona_id, error) == NULL) {
        return false;
    }
    if (!preparar_salida(salida, error)) {
        return false;
    }
    for (i = 0; i < biblioteca->prestamos.cantidad; i++) {
        const Prestamo *prestamo = &biblioteca->prestamos.datos[i];
        if (!copiar_si(salida, prestamo, prestamo->persona_id == persona_id, error)) {
            prestamo_arreglo_liberar(salida);
            return false;
        }
    }
    return true;
}

bool prestamos_filtrar_por_libro(const Biblioteca *biblioteca, int libro_id, PrestamoArreglo *salida, Error *error)
{
    size_t i;

    if (biblioteca == NULL) {
        return error_establecer(error, ERROR_ARGUMENTO, "La biblioteca no es valida");
    }
    if (catalogo_buscar_por_id(biblioteca, libro_id, error) == NULL) {
        return false;
    }
    if (!preparar_salida(salida, error)) {
        return false;
    }
    for (i = 0; i < biblioteca->prestamos.cantidad; i++) {
        const Prestamo *prestamo = &biblioteca->prestamos.datos[i];
        if (!copiar_si(salida, prestamo, prestamo->libro_id == libro_id, error)) {
            prestamo_arreglo_liberar(salida);
            return false;
        }
    }
    return true;
}

bool prestamos_filtrar_por_estado(const Biblioteca *biblioteca, EstadoPrestamo estado, PrestamoArreglo *salida,
                                  Error *error)
{
    size_t i;

    if (biblioteca == NULL) {
        return error_establecer(error, ERROR_ARGUMENTO, "La biblioteca no es valida");
    }
    if (estado != PRESTAMO_ACTIVO && estado != PRESTAMO_CERRADO && estado != PRESTAMO_TODOS) {
        return error_establecer(error, ERROR_ARGUMENTO, "El estado de filtro no es valido");
    }
    if (!preparar_salida(salida, error)) {
        return false;
    }
    for (i = 0; i < biblioteca->prestamos.cantidad; i++) {
        const Prestamo *prestamo = &biblioteca->prestamos.datos[i];
        bool incluir = estado == PRESTAMO_TODOS ||
                       (estado == PRESTAMO_ACTIVO && !prestamo->tiene_devolucion) ||
                       (estado == PRESTAMO_CERRADO && prestamo->tiene_devolucion);
        if (!copiar_si(salida, prestamo, incluir, error)) {
            prestamo_arreglo_liberar(salida);
            return false;
        }
    }
    return true;
}

bool prestamos_esta_vencido(const Prestamo *prestamo, Fecha hoy, bool *vencido, Error *error)
{
    if (prestamo == NULL || vencido == NULL) {
        return error_establecer(error, ERROR_ARGUMENTO, "Los datos de vencimiento no son validos");
    }
    if (!validar_fecha(hoy, "La fecha de consulta no existe en el calendario", error)) {
        return false;
    }

    *vencido = !prestamo->tiene_devolucion && fecha_comparar(prestamo->fecha_vencimiento, hoy) < 0;
    return true;
}

bool prestamos_listar_vencidos(const Biblioteca *biblioteca, Fecha hoy, PrestamoArreglo *salida, Error *error)
{
    size_t i;

    if (biblioteca == NULL) {
        return error_establecer(error, ERROR_ARGUMENTO, "La biblioteca no es valida");
    }
    if (!validar_fecha(hoy, "La fecha de consulta no existe en el calendario", error)) {
        return false;
    }
    if (!preparar_salida(salida, error)) {
        return false;
    }
    for (i = 0; i < biblioteca->prestamos.cantidad; i++) {
        const Prestamo *prestamo = &biblioteca->prestamos.datos[i];
        bool vencido = false;

        if (!prestamos_esta_vencido(prestamo, hoy, &vencido, error)) {
            prestamo_arreglo_liberar(salida);
            return false;
        }
        if (!copiar_si(salida, prestamo, vencido, error)) {
            prestamo_arreglo_liberar(salida);
            return false;
        }
    }
    return true;
}
