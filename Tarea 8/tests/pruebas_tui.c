#include "pruebas.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "biblioteca/catalogo.h"
#include "biblioteca/personas.h"
#include "biblioteca/prestamos.h"
#include "biblioteca/tui.h"

#define RUTA_PRUEBA_CAPACIDAD TUI_RUTA_MAX

static bool buffer_contiene(const TuiBuffer *buffer, const char *texto)
{
    int fila;

    for (fila = 0; fila < TUI_FILAS; fila++) {
        if (strstr(buffer->lineas[fila], texto) != NULL) {
            return true;
        }
    }
    return false;
}

static void preparar_app(App *app)
{
    Libro libro1;
    Libro libro2;
    Persona persona;
    Prestamo prestamo;
    Error error;
    Fecha fecha_prestamo = {2026, 1, 1};
    Fecha fecha_vencimiento = {2026, 1, 15};

    error_limpiar(&error);
    app_inicializar(app);
    AFIRMAR(catalogo_registrar(&app->biblioteca, "Algoritmos", "Sedgewick", "ISBN-1", 2, &libro1, &error));
    AFIRMAR(catalogo_registrar(&app->biblioteca, "Compiladores", "Aho", "ISBN-2", 3, &libro2, &error));
    AFIRMAR(personas_registrar_estudiante(&app->biblioteca, "MAT-1", "Ana", &persona, &error));
    AFIRMAR(prestamos_registrar(&app->biblioteca, libro1.id, persona.id, fecha_prestamo, fecha_vencimiento,
                                &prestamo, &error));
}

static void escribir_texto(App *app, const char *texto)
{
    size_t i;

    for (i = 0; texto[i] != '\0'; i++) {
        tui_manejar_tecla(app, (Tecla)(unsigned char)texto[i]);
    }
}

static void borrar_campo(App *app)
{
    size_t longitud = strlen(app->formulario.campos[app->formulario.indice]);

    while (longitud > 0) {
        tui_manejar_tecla(app, TECLA_RETROCESO);
        longitud--;
    }
}

static void llenar_libro(App *app, const char *titulo, const char *autor, const char *isbn,
                         const char *ejemplares)
{
    escribir_texto(app, titulo);
    tui_manejar_tecla(app, TECLA_TAB);
    escribir_texto(app, autor);
    tui_manejar_tecla(app, TECLA_TAB);
    escribir_texto(app, isbn);
    tui_manejar_tecla(app, TECLA_TAB);
    escribir_texto(app, ejemplares);
    tui_manejar_tecla(app, TECLA_ENTER);
}

static void llenar_persona(App *app, const char *tipo, const char *codigo, const char *nombre)
{
    escribir_texto(app, tipo);
    tui_manejar_tecla(app, TECLA_TAB);
    escribir_texto(app, codigo);
    tui_manejar_tecla(app, TECLA_TAB);
    escribir_texto(app, nombre);
    tui_manejar_tecla(app, TECLA_ENTER);
}

static void llenar_prestamo(App *app, const char *libro, const char *estudiante, const char *empleado,
                            const char *fecha_prestamo, const char *fecha_vence)
{
    escribir_texto(app, libro);
    tui_manejar_tecla(app, TECLA_TAB);
    escribir_texto(app, estudiante);
    tui_manejar_tecla(app, TECLA_TAB);
    escribir_texto(app, empleado);
    tui_manejar_tecla(app, TECLA_TAB);
    escribir_texto(app, fecha_prestamo);
    tui_manejar_tecla(app, TECLA_TAB);
    escribir_texto(app, fecha_vence);
    tui_manejar_tecla(app, TECLA_ENTER);
}

static void preparar_prestamos(App *app)
{
    Persona empleado;
    Prestamo prestamo;
    Error error;
    Fecha activo_desde = {2026, 12, 1};
    Fecha activo_hasta = {2026, 12, 20};
    Fecha devuelto_desde = {2025, 11, 1};
    Fecha devuelto_hasta = {2025, 11, 15};
    Fecha devuelto_el = {2025, 11, 10};

    error_limpiar(&error);
    preparar_app(app);
    AFIRMAR(personas_registrar_empleado(&app->biblioteca, "EMP-1", "Luis", &empleado, &error));
    AFIRMAR(prestamos_registrar(&app->biblioteca, 2, empleado.id, activo_desde, activo_hasta, &prestamo,
                                &error));
    AFIRMAR(prestamos_registrar(&app->biblioteca, 2, 1, devuelto_desde, devuelto_hasta, &prestamo, &error));
    AFIRMAR(prestamos_devolver(&app->biblioteca, prestamo.id, devuelto_el, &error));
}

static void ruta_prueba(char *destino, size_t capacidad, const char *nombre)
{
    const char *base = getenv("TEMP");
    static int contador = 0;

    if (base == NULL || base[0] == '\0') {
        base = ".";
    }
    snprintf(destino, capacidad, "%s/tui_%s_%d.json", base, nombre, contador++);
}

static void escribir_archivo(const char *ruta, const char *contenido)
{
    FILE *archivo = fopen(ruta, "wb");

    AFIRMAR_NO_NULO(archivo);
    if (archivo != NULL) {
        fputs(contenido, archivo);
        fclose(archivo);
    }
}

static bool leer_archivo(const char *ruta, char *destino, size_t capacidad)
{
    FILE *archivo = fopen(ruta, "rb");
    size_t leidos;

    if (archivo == NULL || capacidad == 0) {
        return false;
    }
    leidos = fread(destino, 1, capacidad - 1, archivo);
    fclose(archivo);
    destino[leidos] = '\0';
    return true;
}

static void caso_buffer_recorta(void)
{
    TuiBuffer buffer;
    char largo[TUI_COLUMNAS + 20];

    tui_buffer_inicializar(&buffer);
    AFIRMAR_IGUAL_INT(' ', buffer.lineas[0][0]);
    AFIRMAR_IGUAL_INT(TUI_COLUMNAS, (long)strlen(buffer.lineas[0]));
    AFIRMAR_IGUAL_INT('\0', buffer.lineas[0][TUI_COLUMNAS]);

    tui_buffer_escribir(&buffer, -1, 0, "fuera");
    tui_buffer_escribir(&buffer, TUI_FILAS, 0, "fuera");
    tui_buffer_escribir(&buffer, 0, TUI_COLUMNAS, "fuera");
    AFIRMAR(!buffer_contiene(&buffer, "fuera"));

    tui_buffer_escribir(&buffer, 0, TUI_COLUMNAS - 2, "abc");
    AFIRMAR_IGUAL_INT('a', buffer.lineas[0][TUI_COLUMNAS - 2]);
    AFIRMAR_IGUAL_INT('b', buffer.lineas[0][TUI_COLUMNAS - 1]);

    memset(largo, 'x', sizeof largo - 1);
    largo[sizeof largo - 1] = '\0';
    tui_buffer_escribir(&buffer, 1, 0, largo);
    AFIRMAR_IGUAL_INT(TUI_COLUMNAS, (long)strlen(buffer.lineas[1]));
    AFIRMAR_IGUAL_INT('x', buffer.lineas[1][TUI_COLUMNAS - 1]);
}

static void caso_resumen(void)
{
    App app;
    ResumenBiblioteca resumen;
    Fecha hoy = {2026, 12, 11};

    preparar_app(&app);
    tui_resumen_calcular(&app, hoy, &resumen);
    AFIRMAR_IGUAL_INT(2, resumen.libros);
    AFIRMAR_IGUAL_INT(4, resumen.ejemplares_disponibles);
    AFIRMAR_IGUAL_INT(1, resumen.prestamos_activos);
    AFIRMAR_IGUAL_INT(1, resumen.prestamos_vencidos);
    app_destruir(&app);
}

static void caso_principal(void)
{
    App app;
    TuiBuffer buffer;
    Fecha hoy = {2026, 12, 11};

    preparar_app(&app);
    tui_fijar_fecha_hoy(&hoy);
    tui_dibujar(&app, &buffer);
    AFIRMAR(buffer_contiene(&buffer, "Sistema de biblioteca"));
    AFIRMAR(buffer_contiene(&buffer, "Hoy: 2026-12-11"));
    AFIRMAR(buffer_contiene(&buffer, "> 1. Libros"));
    AFIRMAR(buffer_contiene(&buffer, "Libros registrados:"));
    AFIRMAR(buffer_contiene(&buffer, "Archivo: data/biblioteca.json"));
    AFIRMAR(buffer_contiene(&buffer, "[Arriba/Abajo] Mover"));
    tui_fijar_fecha_hoy(NULL);
    app_destruir(&app);
}

static void caso_menu(void)
{
    App app;

    app_inicializar(&app);
    AFIRMAR_IGUAL_INT(0, app.seleccion);
    AFIRMAR(tui_manejar_tecla(&app, TECLA_ABAJO));
    AFIRMAR_IGUAL_INT(1, app.seleccion);
    AFIRMAR(tui_manejar_tecla(&app, TECLA_ARRIBA));
    AFIRMAR_IGUAL_INT(0, app.seleccion);
    AFIRMAR(tui_manejar_tecla(&app, TECLA_ARRIBA));
    AFIRMAR_IGUAL_INT(TUI_MENU_ITEMS - 1, app.seleccion);

    app.seleccion = 0;
    AFIRMAR(tui_manejar_tecla(&app, TECLA_ENTER));
    AFIRMAR_IGUAL_INT(PANTALLA_LIBROS, app.pantalla);
    AFIRMAR(tui_manejar_tecla(&app, TECLA_ESC));
    AFIRMAR_IGUAL_INT(PANTALLA_PRINCIPAL, app.pantalla);

    app.seleccion = 1;
    AFIRMAR(tui_manejar_tecla(&app, TECLA_ENTER));
    AFIRMAR_IGUAL_INT(PANTALLA_PERSONAS, app.pantalla);
    AFIRMAR_IGUAL_INT(FILTRO_PERSONAS_ESTUDIANTES, app.filtro_personas);
    AFIRMAR(tui_manejar_tecla(&app, TECLA_ESC));

    app.seleccion = 2;
    AFIRMAR(tui_manejar_tecla(&app, TECLA_ENTER));
    AFIRMAR_IGUAL_INT(PANTALLA_PERSONAS, app.pantalla);
    AFIRMAR_IGUAL_INT(FILTRO_PERSONAS_EMPLEADOS, app.filtro_personas);
    AFIRMAR(tui_manejar_tecla(&app, TECLA_ESC));

    app.seleccion = 3;
    AFIRMAR(tui_manejar_tecla(&app, TECLA_ENTER));
    AFIRMAR_IGUAL_INT(PANTALLA_PRESTAMOS, app.pantalla);
    AFIRMAR(tui_manejar_tecla(&app, TECLA_ESC));

    AFIRMAR(tui_manejar_tecla(&app, (Tecla)'q'));
    AFIRMAR(app.salir);
    app_destruir(&app);
}

static void caso_tamano_minimo(void)
{
    App app;
    TuiBuffer buffer;

    app_inicializar(&app);
    AFIRMAR(tui_tamano_suficiente(80, 24));
    AFIRMAR(tui_tamano_suficiente(120, 40));
    AFIRMAR(!tui_tamano_suficiente(79, 24));
    AFIRMAR(!tui_tamano_suficiente(80, 23));

    tui_dibujar_con_tamano(&app, &buffer, 79, 23);
    AFIRMAR(buffer_contiene(&buffer, "80x24"));
    AFIRMAR(buffer_contiene(&buffer, "79x23"));
    AFIRMAR(!buffer_contiene(&buffer, "Sistema de biblioteca"));
    app_destruir(&app);
}

static void caso_tabla_libros(void)
{
    App app;
    TuiBuffer buffer;

    preparar_app(&app);
    app.pantalla = PANTALLA_LIBROS;
    tui_dibujar(&app, &buffer);
    AFIRMAR(buffer_contiene(&buffer, "Gestion de libros"));
    AFIRMAR(buffer_contiene(&buffer, "Titulo"));
    AFIRMAR(buffer_contiene(&buffer, "Autor"));
    AFIRMAR(buffer_contiene(&buffer, "ISBN"));
    AFIRMAR(buffer_contiene(&buffer, "Algoritmos"));
    AFIRMAR(buffer_contiene(&buffer, "Sedgewick"));
    AFIRMAR(buffer_contiene(&buffer, "ISBN-1"));
    AFIRMAR(buffer_contiene(&buffer, "Compiladores"));
    AFIRMAR(buffer_contiene(&buffer, "> 1"));

    tui_manejar_tecla(&app, (Tecla)'B');
    escribir_texto(&app, "Aho");
    tui_manejar_tecla(&app, TECLA_ENTER);
    tui_dibujar(&app, &buffer);
    AFIRMAR(buffer_contiene(&buffer, "Compiladores"));
    AFIRMAR(!buffer_contiene(&buffer, "Algoritmos"));
    AFIRMAR(strstr(tui_buffer_linea(&buffer, 3), "Aho") != NULL);

    tui_manejar_tecla(&app, (Tecla)'B');
    tui_manejar_tecla(&app, TECLA_ESC);
    tui_dibujar(&app, &buffer);
    AFIRMAR(buffer_contiene(&buffer, "Algoritmos"));
    app_destruir(&app);
}

static void caso_libros_vacio(void)
{
    App app;
    TuiBuffer buffer;

    app_inicializar(&app);
    app.pantalla = PANTALLA_LIBROS;
    tui_dibujar(&app, &buffer);
    AFIRMAR(buffer_contiene(&buffer, "sin registros"));
    app_destruir(&app);
}

static void caso_alta_libro(void)
{
    App app;
    TuiBuffer buffer;
    Error error;

    preparar_app(&app);
    app.pantalla = PANTALLA_LIBROS;
    tui_manejar_tecla(&app, (Tecla)'N');
    AFIRMAR_IGUAL_INT(MODO_FORMULARIO, app.modo);
    llenar_libro(&app, "Redes", "Tanenbaum", "ISBN-3", "4");
    AFIRMAR_IGUAL_INT(3, app.biblioteca.libros.cantidad);
    AFIRMAR_IGUAL_INT(MODO_NORMAL, app.modo);
    AFIRMAR(strstr(app.mensaje, "registrado") != NULL);
    error_limpiar(&error);
    AFIRMAR_NO_NULO(catalogo_buscar_por_isbn(&app.biblioteca, "ISBN-3", &error));
    tui_dibujar(&app, &buffer);
    AFIRMAR(buffer_contiene(&buffer, "Redes"));
    AFIRMAR(buffer_contiene(&buffer, "Tanenbaum"));

    tui_manejar_tecla(&app, (Tecla)'N');
    llenar_libro(&app, "Duplicado", "Nadie", "ISBN-3", "1");
    AFIRMAR_IGUAL_INT(3, app.biblioteca.libros.cantidad);
    AFIRMAR(strstr(app.mensaje, "ISBN") != NULL);
    app_destruir(&app);
}

static void caso_edicion_libro(void)
{
    App app;
    const Libro *libro;
    Error error;

    preparar_app(&app);
    app.pantalla = PANTALLA_LIBROS;
    app.fila_seleccion = 1;
    tui_manejar_tecla(&app, (Tecla)'E');
    AFIRMAR_IGUAL_INT(MODO_FORMULARIO, app.modo);
    AFIRMAR_TEXTO("Compiladores", app.formulario.campos[0]);
    borrar_campo(&app);
    escribir_texto(&app, "Compiladores II");
    tui_manejar_tecla(&app, TECLA_TAB);
    tui_manejar_tecla(&app, TECLA_TAB);
    tui_manejar_tecla(&app, TECLA_TAB);
    borrar_campo(&app);
    escribir_texto(&app, "5");
    tui_manejar_tecla(&app, TECLA_ENTER);

    AFIRMAR_IGUAL_INT(MODO_NORMAL, app.modo);
    AFIRMAR(strstr(app.mensaje, "modificado") != NULL);
    error_limpiar(&error);
    libro = catalogo_buscar_por_id(&app.biblioteca, 2, &error);
    AFIRMAR_NO_NULO(libro);
    if (libro != NULL) {
        AFIRMAR_TEXTO("Compiladores II", libro->titulo);
        AFIRMAR_IGUAL_INT(5, libro->ejemplares_totales);
    }
    app_destruir(&app);
}

static void caso_baja_libro(void)
{
    App app;
    TuiBuffer buffer;
    Error error;

    preparar_app(&app);
    app.pantalla = PANTALLA_LIBROS;
    tui_manejar_tecla(&app, (Tecla)'X');
    AFIRMAR_IGUAL_INT(MODO_CONFIRMACION, app.modo);
    tui_dibujar(&app, &buffer);
    AFIRMAR(buffer_contiene(&buffer, "Confirmar eliminacion"));
    AFIRMAR(buffer_contiene(&buffer, "Eliminar libro #1?"));
    tui_manejar_tecla(&app, (Tecla)'s');
    AFIRMAR_IGUAL_INT(2, app.biblioteca.libros.cantidad);
    AFIRMAR(strstr(app.mensaje, "prestamos") != NULL);

    tui_manejar_tecla(&app, TECLA_ABAJO);
    tui_manejar_tecla(&app, (Tecla)'X');
    tui_manejar_tecla(&app, (Tecla)'s');
    AFIRMAR_IGUAL_INT(1, app.biblioteca.libros.cantidad);
    error_limpiar(&error);
    AFIRMAR_NULO(catalogo_buscar_por_id(&app.biblioteca, 2, &error));
    app_destruir(&app);
}

static void caso_tabla_personas(void)
{
    App app;
    Persona empleado;
    TuiBuffer buffer;
    Error error;

    error_limpiar(&error);
    preparar_app(&app);
    AFIRMAR(personas_registrar_empleado(&app.biblioteca, "EMP-1", "Luis", &empleado, &error));

    app.pantalla = PANTALLA_PERSONAS;
    app.filtro_personas = FILTRO_PERSONAS_ESTUDIANTES;
    tui_dibujar(&app, &buffer);
    AFIRMAR(buffer_contiene(&buffer, "Gestion de personas"));
    AFIRMAR(buffer_contiene(&buffer, "Codigo"));
    AFIRMAR(buffer_contiene(&buffer, "Estado/Cargo"));
    AFIRMAR(buffer_contiene(&buffer, "Ana"));
    AFIRMAR(buffer_contiene(&buffer, "ACTIVO"));
    AFIRMAR(!buffer_contiene(&buffer, "Luis"));
    AFIRMAR(buffer_contiene(&buffer, "Filtrar: Estudiantes"));

    app.filtro_personas = FILTRO_PERSONAS_EMPLEADOS;
    app.fila_seleccion = 0;
    tui_dibujar(&app, &buffer);
    AFIRMAR(buffer_contiene(&buffer, "Luis"));
    AFIRMAR(buffer_contiene(&buffer, "Empleado"));
    AFIRMAR(!buffer_contiene(&buffer, "Ana"));
    AFIRMAR(buffer_contiene(&buffer, "Filtrar: Empleados"));

    app.filtro_personas = FILTRO_PERSONAS_TODOS;
    app.fila_seleccion = 0;
    tui_dibujar(&app, &buffer);
    AFIRMAR(buffer_contiene(&buffer, "Ana"));
    AFIRMAR(buffer_contiene(&buffer, "Luis"));

    tui_manejar_tecla(&app, (Tecla)'B');
    escribir_texto(&app, "Luis");
    tui_manejar_tecla(&app, TECLA_ENTER);
    tui_dibujar(&app, &buffer);
    AFIRMAR(buffer_contiene(&buffer, "Luis"));
    AFIRMAR(!buffer_contiene(&buffer, "Ana"));

    tui_manejar_tecla(&app, (Tecla)'B');
    tui_manejar_tecla(&app, TECLA_ESC);
    tui_dibujar(&app, &buffer);
    AFIRMAR(buffer_contiene(&buffer, "Ana"));

    app_destruir(&app);

    app_inicializar(&app);
    app.pantalla = PANTALLA_PERSONAS;
    app.filtro_personas = FILTRO_PERSONAS_ESTUDIANTES;
    tui_dibujar(&app, &buffer);
    AFIRMAR(buffer_contiene(&buffer, "sin registros"));
    app_destruir(&app);
}

static void caso_alta_persona(void)
{
    App app;

    app_inicializar(&app);
    app.pantalla = PANTALLA_PERSONAS;
    app.filtro_personas = FILTRO_PERSONAS_ESTUDIANTES;

    tui_manejar_tecla(&app, (Tecla)'N');
    AFIRMAR_IGUAL_INT(MODO_FORMULARIO, app.modo);
    AFIRMAR_TEXTO("E", app.formulario.campos[0]);
    llenar_persona(&app, "", "MAT-9", "Maria");
    AFIRMAR_IGUAL_INT(1, app.biblioteca.personas.cantidad);
    AFIRMAR_IGUAL_INT(PERSONA_ESTUDIANTE, app.biblioteca.personas.datos[0].tipo);
    AFIRMAR(app.biblioteca.personas.datos[0].activo);
    AFIRMAR(strstr(app.mensaje, "registrada") != NULL);

    tui_manejar_tecla(&app, (Tecla)'F');
    AFIRMAR_IGUAL_INT(FILTRO_PERSONAS_EMPLEADOS, app.filtro_personas);
    tui_manejar_tecla(&app, (Tecla)'N');
    AFIRMAR_TEXTO("M", app.formulario.campos[0]);
    llenar_persona(&app, "", "EMP-9", "Pedro");
    AFIRMAR_IGUAL_INT(2, app.biblioteca.personas.cantidad);
    AFIRMAR_IGUAL_INT(PERSONA_EMPLEADO, app.biblioteca.personas.datos[1].tipo);

    tui_manejar_tecla(&app, (Tecla)'N');
    llenar_persona(&app, "", "EMP-9", "Otro");
    AFIRMAR_IGUAL_INT(2, app.biblioteca.personas.cantidad);
    AFIRMAR(strstr(app.mensaje, "existe") != NULL);
    app_destruir(&app);
}

static void caso_edicion_y_activacion_persona(void)
{
    App app;
    Persona empleado;
    const Persona *persona;
    TuiBuffer buffer;
    Error error;

    error_limpiar(&error);
    preparar_app(&app);
    AFIRMAR(personas_registrar_empleado(&app.biblioteca, "EMP-1", "Luis", &empleado, &error));
    app.pantalla = PANTALLA_PERSONAS;

    app.filtro_personas = FILTRO_PERSONAS_EMPLEADOS;
    app.fila_seleccion = 0;
    tui_manejar_tecla(&app, (Tecla)'A');
    error_limpiar(&error);
    persona = personas_buscar_por_id(&app.biblioteca, empleado.id, &error);
    AFIRMAR_NO_NULO(persona);
    if (persona != NULL) {
        AFIRMAR(!persona->activo);
    }
    tui_dibujar(&app, &buffer);
    AFIRMAR(buffer_contiene(&buffer, "inactivo"));

    tui_manejar_tecla(&app, (Tecla)'A');
    error_limpiar(&error);
    persona = personas_buscar_por_id(&app.biblioteca, empleado.id, &error);
    AFIRMAR_NO_NULO(persona);
    if (persona != NULL) {
        AFIRMAR(persona->activo);
    }

    app.filtro_personas = FILTRO_PERSONAS_ESTUDIANTES;
    app.fila_seleccion = 0;
    tui_manejar_tecla(&app, (Tecla)'E');
    AFIRMAR_IGUAL_INT(MODO_FORMULARIO, app.modo);
    AFIRMAR_TEXTO("MAT-1", app.formulario.campos[0]);
    tui_manejar_tecla(&app, TECLA_TAB);
    borrar_campo(&app);
    escribir_texto(&app, "Ana Maria");
    tui_manejar_tecla(&app, TECLA_ENTER);
    AFIRMAR_IGUAL_INT(MODO_NORMAL, app.modo);
    AFIRMAR(strstr(app.mensaje, "modificada") != NULL);
    error_limpiar(&error);
    persona = personas_buscar_por_id(&app.biblioteca, 1, &error);
    AFIRMAR_NO_NULO(persona);
    if (persona != NULL) {
        AFIRMAR_TEXTO("Ana Maria", persona->nombre);
        AFIRMAR(persona->activo);
    }
    app_destruir(&app);
}

static void caso_baja_persona(void)
{
    App app;
    Persona empleado;
    Error error;

    error_limpiar(&error);
    preparar_app(&app);
    AFIRMAR(personas_registrar_empleado(&app.biblioteca, "EMP-2", "Luis", &empleado, &error));
    app.pantalla = PANTALLA_PERSONAS;
    app.filtro_personas = FILTRO_PERSONAS_ESTUDIANTES;

    tui_manejar_tecla(&app, (Tecla)'X');
    AFIRMAR_IGUAL_INT(MODO_CONFIRMACION, app.modo);
    tui_manejar_tecla(&app, (Tecla)'s');
    AFIRMAR_IGUAL_INT(2, app.biblioteca.personas.cantidad);
    AFIRMAR(strstr(app.mensaje, "prestamos") != NULL);

    tui_manejar_tecla(&app, (Tecla)'F');
    AFIRMAR_IGUAL_INT(FILTRO_PERSONAS_EMPLEADOS, app.filtro_personas);
    tui_manejar_tecla(&app, (Tecla)'X');
    tui_manejar_tecla(&app, (Tecla)'s');
    AFIRMAR_IGUAL_INT(1, app.biblioteca.personas.cantidad);
    error_limpiar(&error);
    AFIRMAR_NULO(personas_buscar_por_id(&app.biblioteca, empleado.id, &error));
    error_limpiar(&error);
    AFIRMAR_NO_NULO(personas_buscar_por_id(&app.biblioteca, 1, &error));
    app_destruir(&app);
}

static void caso_tabla_prestamos(void)
{
    App app;
    TuiBuffer buffer;
    Fecha hoy = {2026, 12, 11};

    preparar_prestamos(&app);
    tui_fijar_fecha_hoy(&hoy);
    app.pantalla = PANTALLA_PRESTAMOS;
    tui_dibujar(&app, &buffer);
    AFIRMAR(buffer_contiene(&buffer, "Prestamos y devoluciones"));
    AFIRMAR(buffer_contiene(&buffer, "Libro"));
    AFIRMAR(buffer_contiene(&buffer, "Estudiante"));
    AFIRMAR(buffer_contiene(&buffer, "Prestamo"));
    AFIRMAR(buffer_contiene(&buffer, "Vence"));
    AFIRMAR(buffer_contiene(&buffer, "Estado"));
    AFIRMAR(buffer_contiene(&buffer, "Algoritmos"));
    AFIRMAR(buffer_contiene(&buffer, "Compiladores"));
    AFIRMAR(buffer_contiene(&buffer, "Ana"));
    AFIRMAR(buffer_contiene(&buffer, "Luis"));
    AFIRMAR(buffer_contiene(&buffer, "2026-01-01"));
    AFIRMAR(buffer_contiene(&buffer, "2026-01-15"));
    AFIRMAR(buffer_contiene(&buffer, "VENCIDO"));
    AFIRMAR(buffer_contiene(&buffer, "DEVUELTO"));
    AFIRMAR(buffer_contiene(&buffer, "ACTIVO"));
    AFIRMAR(buffer_contiene(&buffer, "Filtro: Todos"));
    tui_fijar_fecha_hoy(NULL);
    app_destruir(&app);

    app_inicializar(&app);
    app.pantalla = PANTALLA_PRESTAMOS;
    tui_dibujar(&app, &buffer);
    AFIRMAR(buffer_contiene(&buffer, "sin registros"));
    app_destruir(&app);
}

static void caso_filtros_prestamos(void)
{
    App app;
    TuiBuffer buffer;
    Fecha hoy = {2026, 12, 11};

    preparar_prestamos(&app);
    tui_fijar_fecha_hoy(&hoy);
    app.pantalla = PANTALLA_PRESTAMOS;

    tui_manejar_tecla(&app, (Tecla)'V');
    AFIRMAR_IGUAL_INT(FILTRO_PRESTAMOS_VENCIDOS, app.filtro_prestamos);
    tui_dibujar(&app, &buffer);
    AFIRMAR(buffer_contiene(&buffer, "Filtro: Vencidos"));
    AFIRMAR(buffer_contiene(&buffer, "2026-01-01"));
    AFIRMAR(!buffer_contiene(&buffer, "2026-12-01"));
    AFIRMAR(!buffer_contiene(&buffer, "2025-11-01"));
    AFIRMAR(!buffer_contiene(&buffer, "DEVUELTO"));

    tui_manejar_tecla(&app, (Tecla)'A');
    AFIRMAR_IGUAL_INT(FILTRO_PRESTAMOS_ACTIVOS, app.filtro_prestamos);
    tui_dibujar(&app, &buffer);
    AFIRMAR(buffer_contiene(&buffer, "Filtro: Activos"));
    AFIRMAR(buffer_contiene(&buffer, "2026-01-01"));
    AFIRMAR(buffer_contiene(&buffer, "2026-12-01"));
    AFIRMAR(!buffer_contiene(&buffer, "2025-11-01"));
    AFIRMAR(!buffer_contiene(&buffer, "DEVUELTO"));

    tui_manejar_tecla(&app, (Tecla)'T');
    AFIRMAR_IGUAL_INT(FILTRO_PRESTAMOS_TODOS, app.filtro_prestamos);
    tui_dibujar(&app, &buffer);
    AFIRMAR(buffer_contiene(&buffer, "Filtro: Todos"));
    AFIRMAR(buffer_contiene(&buffer, "2026-01-01"));
    AFIRMAR(buffer_contiene(&buffer, "2026-12-01"));
    AFIRMAR(buffer_contiene(&buffer, "2025-11-01"));
    AFIRMAR(buffer_contiene(&buffer, "DEVUELTO"));

    tui_fijar_fecha_hoy(NULL);
    app_destruir(&app);
}

static void caso_devolucion(void)
{
    App app;
    const Prestamo *prestamo;
    TuiBuffer buffer;
    Error error;

    preparar_app(&app);
    app.pantalla = PANTALLA_PRESTAMOS;

    tui_manejar_tecla(&app, (Tecla)'D');
    AFIRMAR_IGUAL_INT(MODO_FORMULARIO, app.modo);
    AFIRMAR_IGUAL_INT(ACCION_DEVOLUCION, app.formulario.accion);
    AFIRMAR_IGUAL_INT(2, app.formulario.cantidad);
    tui_dibujar(&app, &buffer);
    AFIRMAR(buffer_contiene(&buffer, "Registrar devolucion"));
    AFIRMAR(buffer_contiene(&buffer, "ID prestamo:"));
    AFIRMAR(buffer_contiene(&buffer, "Fecha devolucion:"));
    tui_manejar_tecla(&app, TECLA_ESC);
    AFIRMAR_IGUAL_INT(MODO_NORMAL, app.modo);

    error_limpiar(&error);
    prestamo = prestamos_buscar_por_id(&app.biblioteca, 1, &error);
    AFIRMAR_NO_NULO(prestamo);
    if (prestamo != NULL) {
        AFIRMAR(!prestamo->tiene_devolucion);
    }

    tui_manejar_tecla(&app, (Tecla)'D');
    escribir_texto(&app, "1");
    tui_manejar_tecla(&app, TECLA_TAB);
    escribir_texto(&app, "2026-13-01");
    tui_manejar_tecla(&app, TECLA_ENTER);
    AFIRMAR_IGUAL_INT(MODO_FORMULARIO, app.modo);
    AFIRMAR(strstr(app.mensaje, "calendario") != NULL);
    error_limpiar(&error);
    prestamo = prestamos_buscar_por_id(&app.biblioteca, 1, &error);
    AFIRMAR_NO_NULO(prestamo);
    if (prestamo != NULL) {
        AFIRMAR(!prestamo->tiene_devolucion);
    }

    tui_manejar_tecla(&app, TECLA_ESC);
    tui_manejar_tecla(&app, (Tecla)'D');
    escribir_texto(&app, "1");
    tui_manejar_tecla(&app, TECLA_TAB);
    escribir_texto(&app, "2026-12-10");
    tui_manejar_tecla(&app, TECLA_ENTER);
    AFIRMAR_IGUAL_INT(MODO_NORMAL, app.modo);
    AFIRMAR(strstr(app.mensaje, "devuelto") != NULL);
    AFIRMAR(app.cambios_pendientes);
    error_limpiar(&error);
    prestamo = prestamos_buscar_por_id(&app.biblioteca, 1, &error);
    AFIRMAR_NO_NULO(prestamo);
    if (prestamo != NULL) {
        AFIRMAR(prestamo->tiene_devolucion);
        AFIRMAR_IGUAL_INT(2026, prestamo->fecha_devolucion.anio);
        AFIRMAR_IGUAL_INT(12, prestamo->fecha_devolucion.mes);
        AFIRMAR_IGUAL_INT(10, prestamo->fecha_devolucion.dia);
    }
    app_destruir(&app);
}

static void caso_nuevo_prestamo(void)
{
    App app;
    Persona empleado;
    Prestamo extra;
    TuiBuffer buffer;
    Error error;
    Fecha desde = {2026, 1, 1};
    Fecha hasta = {2026, 2, 1};
    int antes;

    error_limpiar(&error);
    preparar_app(&app);
    AFIRMAR(personas_registrar_empleado(&app.biblioteca, "EMP-1", "Luis", &empleado, &error));
    app.pantalla = PANTALLA_PRESTAMOS;

    tui_manejar_tecla(&app, (Tecla)'N');
    AFIRMAR_IGUAL_INT(PANTALLA_NUEVO_PRESTAMO, app.pantalla);
    AFIRMAR_IGUAL_INT(MODO_FORMULARIO, app.modo);
    AFIRMAR_IGUAL_INT(ACCION_PRESTAMO_ALTA, app.formulario.accion);
    AFIRMAR_IGUAL_INT(5, app.formulario.cantidad);
    tui_dibujar(&app, &buffer);
    AFIRMAR(buffer_contiene(&buffer, "Nuevo prestamo"));
    AFIRMAR(buffer_contiene(&buffer, "ID Libro:"));
    AFIRMAR(buffer_contiene(&buffer, "ID Estudiante:"));
    AFIRMAR(buffer_contiene(&buffer, "ID Empleado:"));
    AFIRMAR(buffer_contiene(&buffer, "Fecha prestamo:"));
    AFIRMAR(buffer_contiene(&buffer, "Fecha vence:"));

    llenar_prestamo(&app, "2", "", "", "2026-12-10", "2026-12-20");
    AFIRMAR_IGUAL_INT(1, app.biblioteca.prestamos.cantidad);
    AFIRMAR(strstr(app.mensaje, "estudiante") != NULL);
    AFIRMAR_IGUAL_INT(MODO_FORMULARIO, app.modo);
    tui_manejar_tecla(&app, TECLA_ESC);
    AFIRMAR_IGUAL_INT(PANTALLA_PRESTAMOS, app.pantalla);

    tui_manejar_tecla(&app, (Tecla)'N');
    llenar_prestamo(&app, "2", "1", "2", "2026-12-10", "2026-12-20");
    AFIRMAR_IGUAL_INT(1, app.biblioteca.prestamos.cantidad);
    AFIRMAR(strstr(app.mensaje, "solo") != NULL);
    AFIRMAR_IGUAL_INT(MODO_FORMULARIO, app.modo);
    tui_manejar_tecla(&app, TECLA_ESC);

    tui_manejar_tecla(&app, (Tecla)'N');
    llenar_prestamo(&app, "2", "1", "", "2026-12-20", "2026-12-20");
    AFIRMAR_IGUAL_INT(1, app.biblioteca.prestamos.cantidad);
    AFIRMAR(strstr(app.mensaje, "posterior") != NULL);
    AFIRMAR_IGUAL_INT(MODO_FORMULARIO, app.modo);
    tui_manejar_tecla(&app, TECLA_ESC);

    error_limpiar(&error);
    AFIRMAR(prestamos_registrar(&app.biblioteca, 1, 1, desde, hasta, &extra, &error));
    tui_manejar_tecla(&app, (Tecla)'N');
    llenar_prestamo(&app, "1", "1", "", "2026-12-10", "2026-12-20");
    AFIRMAR_IGUAL_INT(2, app.biblioteca.prestamos.cantidad);
    AFIRMAR(strstr(app.mensaje, "disponibles") != NULL);
    tui_manejar_tecla(&app, TECLA_ESC);

    tui_manejar_tecla(&app, (Tecla)'N');
    llenar_prestamo(&app, "99", "1", "", "2026-12-10", "2026-12-20");
    AFIRMAR_IGUAL_INT(2, app.biblioteca.prestamos.cantidad);
    AFIRMAR(strstr(app.mensaje, "No existe") != NULL);
    tui_manejar_tecla(&app, TECLA_ESC);

    antes = (int)app.biblioteca.prestamos.cantidad;
    tui_manejar_tecla(&app, (Tecla)'N');
    llenar_prestamo(&app, "2", "1", "", "2026-12-10", "2026-12-20");
    AFIRMAR_IGUAL_INT(antes + 1, app.biblioteca.prestamos.cantidad);
    AFIRMAR_IGUAL_INT(MODO_NORMAL, app.modo);
    AFIRMAR_IGUAL_INT(PANTALLA_PRESTAMOS, app.pantalla);
    AFIRMAR(strstr(app.mensaje, "registrado") != NULL);
    AFIRMAR(app.cambios_pendientes);

    {
        Fecha hoy = {2026, 12, 11};

        tui_fijar_fecha_hoy(&hoy);
        tui_dibujar(&app, &buffer);
        AFIRMAR(buffer_contiene(&buffer, "2026-12-20"));
        AFIRMAR(buffer_contiene(&buffer, "ACTIVO"));
        tui_fijar_fecha_hoy(NULL);
    }
    app_destruir(&app);
}

static void caso_persistencia_tui(void)
{
    App app;
    Error error;
    Libro libro;
    char ruta[RUTA_PRUEBA_CAPACIDAD];
    char contenido[2048];

    ruta_prueba(ruta, sizeof ruta, "guardar");
    error_limpiar(&error);
    app_inicializar(&app);
    snprintf(app.ruta_datos, sizeof app.ruta_datos, "%s", ruta);
    AFIRMAR(catalogo_registrar(&app.biblioteca, "Persistido", "Autor", "ISBN-P", 1, &libro, &error));
    app.cambios_pendientes = true;
    AFIRMAR(app_guardar(&app, &error));
    AFIRMAR(!app.cambios_pendientes);
    AFIRMAR(strstr(app.mensaje, "guardados") != NULL);
    AFIRMAR(leer_archivo(ruta, contenido, sizeof contenido));
    AFIRMAR(strstr(contenido, "Persistido") != NULL);
    app_destruir(&app);

    app_inicializar(&app);
    snprintf(app.ruta_datos, sizeof app.ruta_datos, "%s", ruta);
    AFIRMAR(app_cargar(&app, &error));
    AFIRMAR_IGUAL_INT(1, app.biblioteca.libros.cantidad);
    AFIRMAR_TEXTO("Persistido", app.biblioteca.libros.datos[0].titulo);
    app_destruir(&app);
    remove(ruta);

    ruta_prueba(ruta, sizeof ruta, "ausente");
    app_inicializar(&app);
    snprintf(app.ruta_datos, sizeof app.ruta_datos, "%s", ruta);
    AFIRMAR(app_cargar(&app, &error));
    AFIRMAR(strstr(app.mensaje, "no encontrado") != NULL);
    AFIRMAR_IGUAL_INT(0, app.biblioteca.libros.cantidad);
    app_destruir(&app);

    ruta_prueba(ruta, sizeof ruta, "corrupto");
    escribir_archivo(ruta, "{no es json");
    app_inicializar(&app);
    snprintf(app.ruta_datos, sizeof app.ruta_datos, "%s", ruta);
    AFIRMAR(!app_cargar(&app, &error));
    AFIRMAR(app.guardar_bloqueado);
    AFIRMAR(strstr(app.mensaje, "JSON") != NULL);
    AFIRMAR(!app_guardar(&app, &error));
    AFIRMAR(strstr(app.mensaje, "invalido") != NULL);
    AFIRMAR(leer_archivo(ruta, contenido, sizeof contenido));
    AFIRMAR_TEXTO("{no es json", contenido);
    app_destruir(&app);
    remove(ruta);
}

static void caso_guardar_y_salir(void)
{
    App app;
    char ruta[RUTA_PRUEBA_CAPACIDAD];
    char contenido[2048];

    ruta_prueba(ruta, sizeof ruta, "tui_guardar");
    preparar_app(&app);
    snprintf(app.ruta_datos, sizeof app.ruta_datos, "%s", ruta);
    app.pantalla = PANTALLA_LIBROS;

    tui_manejar_tecla(&app, (Tecla)'N');
    llenar_libro(&app, "Persistido", "Autor", "ISBN-9", "1");
    AFIRMAR(app.cambios_pendientes);
    AFIRMAR(tui_manejar_tecla(&app, (Tecla)'S'));
    AFIRMAR(!app.cambios_pendientes);
    AFIRMAR(strstr(app.mensaje, "guardados") != NULL);
    AFIRMAR(leer_archivo(ruta, contenido, sizeof contenido));
    AFIRMAR(strstr(contenido, "Persistido") != NULL);

    tui_manejar_tecla(&app, (Tecla)'N');
    llenar_libro(&app, "Pendiente", "Autor", "ISBN-10", "1");
    AFIRMAR(app.cambios_pendientes);
    AFIRMAR(tui_manejar_tecla(&app, (Tecla)'Q'));
    AFIRMAR_IGUAL_INT(MODO_CONFIRMACION, app.modo);
    AFIRMAR(!app.salir);
    AFIRMAR(strstr(app.confirmacion_texto, "cambios") != NULL);
    AFIRMAR(tui_manejar_tecla(&app, (Tecla)'n'));
    AFIRMAR(!app.salir);
    AFIRMAR_IGUAL_INT(MODO_NORMAL, app.modo);

    AFIRMAR(tui_manejar_tecla(&app, (Tecla)'Q'));
    AFIRMAR_IGUAL_INT(MODO_CONFIRMACION, app.modo);
    AFIRMAR(tui_manejar_tecla(&app, (Tecla)'s'));
    AFIRMAR(app.salir);
    app_destruir(&app);
    remove(ruta);

    app_inicializar(&app);
    AFIRMAR(tui_manejar_tecla(&app, (Tecla)'Q'));
    AFIRMAR(app.salir);
    app_destruir(&app);

    ruta_prueba(ruta, sizeof ruta, "menu_guardar");
    app_inicializar(&app);
    snprintf(app.ruta_datos, sizeof app.ruta_datos, "%s", ruta);
    app.cambios_pendientes = true;
    app.seleccion = 4;
    AFIRMAR(tui_manejar_tecla(&app, TECLA_ENTER));
    AFIRMAR(!app.cambios_pendientes);
    AFIRMAR(strstr(app.mensaje, "guardados") != NULL);
    AFIRMAR(leer_archivo(ruta, contenido, sizeof contenido));
    app_destruir(&app);
    remove(ruta);
}

void pruebas_tui_ejecutar(void)
{
    pruebas_ejecutar("tui: buffer recorta fuera de rango", caso_buffer_recorta);
    pruebas_ejecutar("tui: resumen general", caso_resumen);
    pruebas_ejecutar("tui: pantalla principal", caso_principal);
    pruebas_ejecutar("tui: navegacion del menu", caso_menu);
    pruebas_ejecutar("tui: tamano minimo", caso_tamano_minimo);
    pruebas_ejecutar("tui: tabla de libros", caso_tabla_libros);
    pruebas_ejecutar("tui: catalogo de libros vacio", caso_libros_vacio);
    pruebas_ejecutar("tui: alta de libro", caso_alta_libro);
    pruebas_ejecutar("tui: edicion de libro", caso_edicion_libro);
    pruebas_ejecutar("tui: baja de libro con confirmacion", caso_baja_libro);
    pruebas_ejecutar("tui: tabla de personas y filtros", caso_tabla_personas);
    pruebas_ejecutar("tui: alta de persona", caso_alta_persona);
    pruebas_ejecutar("tui: edicion y activacion de persona", caso_edicion_y_activacion_persona);
    pruebas_ejecutar("tui: baja de persona", caso_baja_persona);
    pruebas_ejecutar("tui: tabla de prestamos y estados", caso_tabla_prestamos);
    pruebas_ejecutar("tui: filtros de prestamos", caso_filtros_prestamos);
    pruebas_ejecutar("tui: devolucion de prestamo", caso_devolucion);
    pruebas_ejecutar("tui: nuevo prestamo", caso_nuevo_prestamo);
    pruebas_ejecutar("tui: persistencia y carga inicial", caso_persistencia_tui);
    pruebas_ejecutar("tui: guardar y salir con confirmacion", caso_guardar_y_salir);
}
