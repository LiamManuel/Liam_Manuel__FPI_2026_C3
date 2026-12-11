#include "biblioteca/personas.h"

#include <stddef.h>

static const Persona *buscar_persona(const Biblioteca *biblioteca, int id)
{
    size_t i;

    if (biblioteca == NULL) {
        return NULL;
    }
    for (i = 0; i < biblioteca->personas.cantidad; i++) {
        if (biblioteca->personas.datos[i].id == id) {
            return &biblioteca->personas.datos[i];
        }
    }
    return NULL;
}

static Persona *buscar_persona_mutable(Biblioteca *biblioteca, int id)
{
    size_t i;

    if (biblioteca == NULL) {
        return NULL;
    }
    for (i = 0; i < biblioteca->personas.cantidad; i++) {
        if (biblioteca->personas.datos[i].id == id) {
            return &biblioteca->personas.datos[i];
        }
    }
    return NULL;
}

static const Persona *buscar_persona_por_identificador(const Biblioteca *biblioteca, const char *identificador)
{
    size_t i;

    if (biblioteca == NULL || identificador == NULL) {
        return NULL;
    }
    for (i = 0; i < biblioteca->personas.cantidad; i++) {
        if (texto_igual(biblioteca->personas.datos[i].identificador, identificador)) {
            return &biblioteca->personas.datos[i];
        }
    }
    return NULL;
}

static bool persona_tiene_prestamos(const Biblioteca *biblioteca, int persona_id)
{
    size_t i;

    if (biblioteca == NULL) {
        return false;
    }
    for (i = 0; i < biblioteca->prestamos.cantidad; i++) {
        if (biblioteca->prestamos.datos[i].persona_id == persona_id) {
            return true;
        }
    }
    return false;
}

static bool registrar_persona(Biblioteca *biblioteca, TipoPersona tipo, const char *identificador, const char *nombre,
                              Persona *salida, Error *error)
{
    Persona persona;

    if (biblioteca == NULL) {
        return error_establecer(error, ERROR_ARGUMENTO, "La biblioteca no es valida");
    }
    if (!texto_validar(identificador, BIBLIOTECA_IDENTIFICADOR_MAX, error)) {
        return false;
    }
    if (!texto_validar(nombre, BIBLIOTECA_NOMBRE_MAX, error)) {
        return false;
    }
    if (buscar_persona_por_identificador(biblioteca, identificador) != NULL) {
        return error_establecer(error, ERROR_IDENTIFICADOR_DUPLICADO,
                                "Ya existe una persona con ese identificador");
    }

    persona.id = 0;
    persona.tipo = tipo;
    persona.activo = true;
    if (!texto_copiar(persona.identificador, sizeof persona.identificador, identificador, error) ||
        !texto_copiar(persona.nombre, sizeof persona.nombre, nombre, error)) {
        return false;
    }

    persona.id = biblioteca_nuevo_id_persona(biblioteca, error);
    if (persona.id == 0) {
        return false;
    }
    if (!persona_arreglo_agregar(&biblioteca->personas, persona, error)) {
        return false;
    }
    if (salida != NULL) {
        *salida = persona;
    }
    return true;
}

bool personas_registrar_estudiante(Biblioteca *biblioteca, const char *matricula, const char *nombre,
                                   Persona *salida, Error *error)
{
    return registrar_persona(biblioteca, PERSONA_ESTUDIANTE, matricula, nombre, salida, error);
}

bool personas_registrar_empleado(Biblioteca *biblioteca, const char *codigo, const char *nombre, Persona *salida,
                                 Error *error)
{
    return registrar_persona(biblioteca, PERSONA_EMPLEADO, codigo, nombre, salida, error);
}

const Persona *personas_buscar_por_id(const Biblioteca *biblioteca, int id, Error *error)
{
    const Persona *persona = buscar_persona(biblioteca, id);

    if (persona == NULL) {
        error_establecer(error, ERROR_NO_ENCONTRADO, "No existe una persona con ese identificador");
    }
    return persona;
}

const PersonaArreglo *personas_listar(const Biblioteca *biblioteca)
{
    if (biblioteca == NULL) {
        return NULL;
    }
    return &biblioteca->personas;
}

bool personas_modificar(Biblioteca *biblioteca, int id, const char *identificador, const char *nombre, bool activo,
                        Error *error)
{
    Persona persona;
    Persona *actual;
    const Persona *conflicto;

    if (biblioteca == NULL) {
        return error_establecer(error, ERROR_ARGUMENTO, "La biblioteca no es valida");
    }
    actual = buscar_persona_mutable(biblioteca, id);
    if (actual == NULL) {
        return error_establecer(error, ERROR_NO_ENCONTRADO, "No existe una persona con ese identificador");
    }
    if (!texto_validar(identificador, BIBLIOTECA_IDENTIFICADOR_MAX, error)) {
        return false;
    }
    if (!texto_validar(nombre, BIBLIOTECA_NOMBRE_MAX, error)) {
        return false;
    }

    conflicto = buscar_persona_por_identificador(biblioteca, identificador);
    if (conflicto != NULL && conflicto->id != id) {
        return error_establecer(error, ERROR_IDENTIFICADOR_DUPLICADO,
                                "Ya existe otra persona con ese identificador");
    }

    persona.id = id;
    persona.tipo = actual->tipo;
    persona.activo = activo;
    if (!texto_copiar(persona.identificador, sizeof persona.identificador, identificador, error) ||
        !texto_copiar(persona.nombre, sizeof persona.nombre, nombre, error)) {
        return false;
    }

    *actual = persona;
    return true;
}

bool personas_eliminar(Biblioteca *biblioteca, int id, Error *error)
{
    size_t indice;
    bool encontrado = false;

    if (biblioteca == NULL) {
        return error_establecer(error, ERROR_ARGUMENTO, "La biblioteca no es valida");
    }
    for (indice = 0; indice < biblioteca->personas.cantidad; indice++) {
        if (biblioteca->personas.datos[indice].id == id) {
            encontrado = true;
            break;
        }
    }
    if (!encontrado) {
        return error_establecer(error, ERROR_NO_ENCONTRADO, "No existe una persona con ese identificador");
    }
    if (persona_tiene_prestamos(biblioteca, id)) {
        return error_establecer(error, ERROR_CON_REFERENCIAS, "La persona tiene prestamos asociados");
    }
    return persona_arreglo_eliminar(&biblioteca->personas, indice, error);
}
