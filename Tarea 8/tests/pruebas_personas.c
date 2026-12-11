#include "pruebas.h"

#include <string.h>

#include "biblioteca/personas.h"

static void agregar_prestamo_prueba(Biblioteca *biblioteca, int id, int persona_id, bool devuelto)
{
    Prestamo prestamo = {0};
    Error error;

    error_limpiar(&error);
    prestamo.id = id;
    prestamo.libro_id = 1;
    prestamo.persona_id = persona_id;
    prestamo.tiene_devolucion = devuelto;
    AFIRMAR(prestamo_arreglo_agregar(&biblioteca->prestamos, prestamo, &error));
}

static void caso_registro_estudiante(void)
{
    Biblioteca biblioteca;
    Error error;
    Persona persona;

    error_limpiar(&error);
    biblioteca_inicializar(&biblioteca);

    AFIRMAR(personas_registrar_estudiante(&biblioteca, "2024-001", "Ana Perez", &persona, &error));
    AFIRMAR_IGUAL_INT(1, persona.id);
    AFIRMAR_IGUAL_INT(PERSONA_ESTUDIANTE, persona.tipo);
    AFIRMAR_TEXTO("2024-001", persona.identificador);
    AFIRMAR_TEXTO("Ana Perez", persona.nombre);
    AFIRMAR(persona.activo);
    AFIRMAR_IGUAL_INT(2, biblioteca.siguiente_id_persona);

    biblioteca_destruir(&biblioteca);
}

static void caso_registro_empleado(void)
{
    Biblioteca biblioteca;
    Error error;
    Persona persona;

    error_limpiar(&error);
    biblioteca_inicializar(&biblioteca);

    AFIRMAR(personas_registrar_empleado(&biblioteca, "EMP-001", "Luis Gomez", &persona, &error));
    AFIRMAR_IGUAL_INT(PERSONA_EMPLEADO, persona.tipo);
    AFIRMAR_TEXTO("EMP-001", persona.identificador);
    AFIRMAR(persona.activo);

    biblioteca_destruir(&biblioteca);
}

static void caso_identificador_duplicado(void)
{
    Biblioteca biblioteca;
    Error error;

    error_limpiar(&error);
    biblioteca_inicializar(&biblioteca);
    AFIRMAR(personas_registrar_estudiante(&biblioteca, "2024-001", "Ana", NULL, &error));

    error_limpiar(&error);
    AFIRMAR(!personas_registrar_estudiante(&biblioteca, "2024-001", "Otra", NULL, &error));
    AFIRMAR_IGUAL_INT(ERROR_IDENTIFICADOR_DUPLICADO, error.codigo);
    AFIRMAR_IGUAL_INT(1, biblioteca.personas.cantidad);

    error_limpiar(&error);
    AFIRMAR(!personas_registrar_empleado(&biblioteca, "2024-001", "Empleado", NULL, &error));
    AFIRMAR_IGUAL_INT(ERROR_IDENTIFICADOR_DUPLICADO, error.codigo);

    biblioteca_destruir(&biblioteca);
}

static void caso_registro_invalido(void)
{
    Biblioteca biblioteca;
    Error error;
    char nombre[97];

    memset(nombre, 'a', 96);
    nombre[96] = '\0';

    error_limpiar(&error);
    biblioteca_inicializar(&biblioteca);

    AFIRMAR(!personas_registrar_estudiante(&biblioteca, "", "Ana", NULL, &error));
    AFIRMAR_IGUAL_INT(ERROR_TEXTO_VACIO, error.codigo);

    error_limpiar(&error);
    AFIRMAR(!personas_registrar_estudiante(&biblioteca, "2024-001", "", NULL, &error));
    AFIRMAR_IGUAL_INT(ERROR_TEXTO_VACIO, error.codigo);

    error_limpiar(&error);
    AFIRMAR(!personas_registrar_estudiante(&biblioteca, "2024-001", nombre, NULL, &error));
    AFIRMAR_IGUAL_INT(ERROR_TEXTO_LARGO, error.codigo);

    AFIRMAR_IGUAL_INT(0, biblioteca.personas.cantidad);
    AFIRMAR_IGUAL_INT(1, biblioteca.siguiente_id_persona);

    biblioteca_destruir(&biblioteca);
}

static void caso_listado_y_consulta(void)
{
    Biblioteca biblioteca;
    Error error;
    const PersonaArreglo *personas;
    const Persona *persona;
    Persona estudiante;

    error_limpiar(&error);
    biblioteca_inicializar(&biblioteca);

    personas = personas_listar(&biblioteca);
    AFIRMAR_NO_NULO(personas);
    AFIRMAR_IGUAL_INT(0, personas->cantidad);
    AFIRMAR_NULO(personas_listar(NULL));

    AFIRMAR(personas_registrar_estudiante(&biblioteca, "2024-001", "Ana", &estudiante, &error));
    AFIRMAR(personas_registrar_empleado(&biblioteca, "EMP-001", "Luis", NULL, &error));

    personas = personas_listar(&biblioteca);
    AFIRMAR_IGUAL_INT(2, personas->cantidad);
    AFIRMAR_IGUAL_INT(PERSONA_ESTUDIANTE, personas->datos[0].tipo);
    AFIRMAR_IGUAL_INT(PERSONA_EMPLEADO, personas->datos[1].tipo);

    persona = personas_buscar_por_id(&biblioteca, estudiante.id, &error);
    AFIRMAR_NO_NULO(persona);
    AFIRMAR_TEXTO("Ana", persona->nombre);
    AFIRMAR_IGUAL_INT(PERSONA_ESTUDIANTE, persona->tipo);
    AFIRMAR(persona->activo);

    error_limpiar(&error);
    AFIRMAR_NULO(personas_buscar_por_id(&biblioteca, 99, &error));
    AFIRMAR_IGUAL_INT(ERROR_NO_ENCONTRADO, error.codigo);

    biblioteca_destruir(&biblioteca);
}

static void caso_modificacion(void)
{
    Biblioteca biblioteca;
    Error error;
    Persona persona;

    error_limpiar(&error);
    biblioteca_inicializar(&biblioteca);
    AFIRMAR(personas_registrar_estudiante(&biblioteca, "2024-001", "Ana", &persona, &error));
    AFIRMAR(personas_registrar_empleado(&biblioteca, "EMP-001", "Luis", NULL, &error));

    AFIRMAR(personas_modificar(&biblioteca, persona.id, "2024-002", "Ana Maria", true, &error));
    persona = *personas_buscar_por_id(&biblioteca, persona.id, &error);
    AFIRMAR_IGUAL_INT(1, persona.id);
    AFIRMAR_TEXTO("2024-002", persona.identificador);
    AFIRMAR_TEXTO("Ana Maria", persona.nombre);
    AFIRMAR_IGUAL_INT(PERSONA_ESTUDIANTE, persona.tipo);

    AFIRMAR(personas_modificar(&biblioteca, persona.id, "2024-002", "Ana Maria", true, &error));

    error_limpiar(&error);
    AFIRMAR(!personas_modificar(&biblioteca, persona.id, "EMP-001", "Ana Maria", true, &error));
    AFIRMAR_IGUAL_INT(ERROR_IDENTIFICADOR_DUPLICADO, error.codigo);
    AFIRMAR_TEXTO("2024-002", personas_buscar_por_id(&biblioteca, persona.id, &error)->identificador);

    error_limpiar(&error);
    AFIRMAR(!personas_modificar(&biblioteca, 99, "2024-003", "Nadie", true, &error));
    AFIRMAR_IGUAL_INT(ERROR_NO_ENCONTRADO, error.codigo);

    biblioteca_destruir(&biblioteca);
}

static void caso_desactivacion(void)
{
    Biblioteca biblioteca;
    Error error;
    Persona persona;

    error_limpiar(&error);
    biblioteca_inicializar(&biblioteca);
    AFIRMAR(personas_registrar_estudiante(&biblioteca, "2024-001", "Ana", &persona, &error));
    agregar_prestamo_prueba(&biblioteca, 1, persona.id, false);

    AFIRMAR(personas_modificar(&biblioteca, persona.id, "2024-001", "Ana", false, &error));
    persona = *personas_buscar_por_id(&biblioteca, persona.id, &error);
    AFIRMAR(!persona.activo);
    AFIRMAR_TEXTO("Ana", persona.nombre);

    AFIRMAR(personas_modificar(&biblioteca, persona.id, "2024-001", "Ana", true, &error));
    AFIRMAR(personas_buscar_por_id(&biblioteca, persona.id, &error)->activo);

    biblioteca_destruir(&biblioteca);
}

static void caso_eliminacion(void)
{
    Biblioteca biblioteca;
    Error error;
    Persona estudiante;
    Persona empleado;

    error_limpiar(&error);
    biblioteca_inicializar(&biblioteca);
    AFIRMAR(personas_registrar_estudiante(&biblioteca, "2024-001", "Ana", &estudiante, &error));
    AFIRMAR(personas_registrar_empleado(&biblioteca, "EMP-001", "Luis", &empleado, &error));

    AFIRMAR(personas_eliminar(&biblioteca, estudiante.id, &error));
    AFIRMAR_IGUAL_INT(1, biblioteca.personas.cantidad);
    AFIRMAR_IGUAL_INT(empleado.id, biblioteca.personas.datos[0].id);

    error_limpiar(&error);
    AFIRMAR(!personas_eliminar(&biblioteca, 99, &error));
    AFIRMAR_IGUAL_INT(ERROR_NO_ENCONTRADO, error.codigo);

    agregar_prestamo_prueba(&biblioteca, 1, empleado.id, true);
    error_limpiar(&error);
    AFIRMAR(!personas_eliminar(&biblioteca, empleado.id, &error));
    AFIRMAR_IGUAL_INT(ERROR_CON_REFERENCIAS, error.codigo);
    AFIRMAR_IGUAL_INT(1, biblioteca.personas.cantidad);

    biblioteca_destruir(&biblioteca);
}

static void caso_eliminacion_con_prestamo_activo(void)
{
    Biblioteca biblioteca;
    Error error;
    Persona persona;

    error_limpiar(&error);
    biblioteca_inicializar(&biblioteca);
    AFIRMAR(personas_registrar_estudiante(&biblioteca, "2024-001", "Ana", &persona, &error));
    agregar_prestamo_prueba(&biblioteca, 1, persona.id, false);

    error_limpiar(&error);
    AFIRMAR(!personas_eliminar(&biblioteca, persona.id, &error));
    AFIRMAR_IGUAL_INT(ERROR_CON_REFERENCIAS, error.codigo);

    biblioteca_destruir(&biblioteca);
}

void pruebas_personas_ejecutar(void)
{
    pruebas_ejecutar("personas: registro de estudiante", caso_registro_estudiante);
    pruebas_ejecutar("personas: registro de empleado", caso_registro_empleado);
    pruebas_ejecutar("personas: identificador duplicado", caso_identificador_duplicado);
    pruebas_ejecutar("personas: registro invalido", caso_registro_invalido);
    pruebas_ejecutar("personas: listado y consulta", caso_listado_y_consulta);
    pruebas_ejecutar("personas: modificacion", caso_modificacion);
    pruebas_ejecutar("personas: desactivacion", caso_desactivacion);
    pruebas_ejecutar("personas: eliminacion", caso_eliminacion);
    pruebas_ejecutar("personas: eliminacion con prestamo activo", caso_eliminacion_con_prestamo_activo);
}
