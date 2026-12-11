#include "biblioteca/tui.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "biblioteca/catalogo.h"
#include "biblioteca/personas.h"
#include "biblioteca/persistencia.h"
#include "plataforma.h"

#define TUI_MENU_SEPARADOR 26
#define TUI_CUERPO_INICIO 3
#define TUI_CUERPO_FIN 10
#define TUI_FILA_TECLAS 12
#define TUI_FILA_MENSAJE_TITULO 14
#define TUI_FILA_MENSAJE 15

#define TUI_SEC_TITULO 1
#define TUI_SEC_SEPARADOR 2
#define TUI_SEC_BUSQUEDA 3
#define TUI_SEC_ENCABEZADO 4
#define TUI_SEC_SEPARADOR_TABLA 5
#define TUI_SEC_FILA_INICIO 6
#define TUI_SEC_FILA_FIN 16
#define TUI_SEC_SEPARADOR_INFERIOR 17
#define TUI_SEC_TECLAS 18
#define TUI_SEC_TECLAS_2 19
#define TUI_SEC_MENSAJE_TITULO 21
#define TUI_SEC_MENSAJE 22
#define TUI_SEC_FORM_INICIO 5
#define TUI_SEC_FORM_PASO 2
#define TUI_SEC_FILAS_VISIBLES (TUI_SEC_FILA_FIN - TUI_SEC_FILA_INICIO + 1)

static const char *const TUI_MENU[TUI_MENU_ITEMS] = {
    "1. Libros",
    "2. Estudiantes",
    "3. Empleados",
    "4. Prestamos",
    "5. Guardar/Salir",
};

static const char *const TUI_TECLAS =
    "[Arriba/Abajo] Mover  [Enter] Entrar  [S] Guardar  [Q] Salir";

static const char *const TUI_TECLAS_LIBROS =
    "[N] Nuevo  [E] Editar  [X] Eliminar  [B] Buscar";

static const char *const TUI_TECLAS_PERSONAS =
    "[N] Nuevo  [E] Editar  [A] Activar/Desactivar  [B] Buscar";

bool tecla_es_texto(Tecla tecla)
{
    return tecla >= 32 && tecla < TECLA_ARRIBA;
}

char tecla_texto(Tecla tecla)
{
    return (char)tecla;
}

void tui_buffer_inicializar(TuiBuffer *buffer)
{
    int fila;

    if (buffer == NULL) {
        return;
    }
    for (fila = 0; fila < TUI_FILAS; fila++) {
        memset(buffer->lineas[fila], ' ', TUI_COLUMNAS);
        buffer->lineas[fila][TUI_COLUMNAS] = '\0';
    }
}

void tui_buffer_escribir(TuiBuffer *buffer, int fila, int columna, const char *texto)
{
    int col;
    size_t i;

    if (buffer == NULL || texto == NULL || fila < 0 || fila >= TUI_FILAS) {
        return;
    }
    if (columna >= TUI_COLUMNAS) {
        return;
    }
    col = columna < 0 ? 0 : columna;
    for (i = 0; texto[i] != '\0' && col < TUI_COLUMNAS; i++, col++) {
        buffer->lineas[fila][col] = texto[i];
    }
}

const char *tui_buffer_linea(const TuiBuffer *buffer, int fila)
{
    if (buffer == NULL || fila < 0 || fila >= TUI_FILAS) {
        return "";
    }
    return buffer->lineas[fila];
}

void app_inicializar(App *app)
{
    if (app == NULL) {
        return;
    }
    memset(app, 0, sizeof *app);
    biblioteca_inicializar(&app->biblioteca);
    app->pantalla = PANTALLA_PRINCIPAL;
    app->filtro_personas = FILTRO_PERSONAS_TODOS;
    app->filtro_prestamos = FILTRO_PRESTAMOS_TODOS;
    app->modo = MODO_NORMAL;
    snprintf(app->ruta_datos, sizeof app->ruta_datos, "%s", BIBLIOTECA_RUTA_DATOS);
}

void app_destruir(App *app)
{
    if (app == NULL) {
        return;
    }
    biblioteca_destruir(&app->biblioteca);
}

void app_establecer_mensaje(App *app, const char *mensaje)
{
    if (app == NULL) {
        return;
    }
    if (mensaje == NULL) {
        app->mensaje[0] = '\0';
        return;
    }
    snprintf(app->mensaje, sizeof app->mensaje, "%s", mensaje);
}

static bool archivo_existe(const char *ruta)
{
    FILE *archivo;

    if (ruta == NULL) {
        return false;
    }
    archivo = fopen(ruta, "rb");
    if (archivo == NULL) {
        return false;
    }
    fclose(archivo);
    return true;
}

bool app_cargar(App *app, Error *error)
{
    Error local;
    bool existia;

    if (app == NULL) {
        return error_establecer(error, ERROR_ARGUMENTO, "La aplicacion no es valida");
    }
    if (error == NULL) {
        error = &local;
    }
    error_limpiar(error);

    existia = archivo_existe(app->ruta_datos);
    if (persistencia_cargar(&app->biblioteca, app->ruta_datos, error)) {
        app->cambios_pendientes = false;
        app->guardar_bloqueado = false;
        if (!existia) {
            app_establecer_mensaje(app, "Archivo de datos no encontrado; se inicia una biblioteca vacia");
        }
        return true;
    }

    app->guardar_bloqueado = true;
    app_establecer_mensaje(app, error->mensaje);
    return false;
}

bool app_guardar(App *app, Error *error)
{
    Error local;

    if (app == NULL) {
        return error_establecer(error, ERROR_ARGUMENTO, "La aplicacion no es valida");
    }
    if (error == NULL) {
        error = &local;
    }
    error_limpiar(error);

    if (app->guardar_bloqueado) {
        app_establecer_mensaje(app, "No se guarda: el archivo de datos existente es invalido");
        return error_establecer(error, ERROR_ARCHIVO,
                                "El archivo de datos existente es invalido y no se sobrescribe");
    }
    if (!persistencia_guardar(&app->biblioteca, app->ruta_datos, error)) {
        app_establecer_mensaje(app, error->mensaje);
        return false;
    }
    app->cambios_pendientes = false;
    app_establecer_mensaje(app, "Datos guardados");
    return true;
}

void tui_resumen_calcular(const App *app, Fecha hoy, ResumenBiblioteca *resumen)
{
    size_t i;
    Error error;

    if (resumen == NULL) {
        return;
    }
    memset(resumen, 0, sizeof *resumen);
    if (app == NULL) {
        return;
    }

    resumen->libros = (int)app->biblioteca.libros.cantidad;
    error_limpiar(&error);
    for (i = 0; i < app->biblioteca.libros.cantidad; i++) {
        int disponibles = 0;

        if (catalogo_disponibilidad(&app->biblioteca, app->biblioteca.libros.datos[i].id, &disponibles,
                                    &error)) {
            resumen->ejemplares_disponibles += disponibles;
        }
        error_limpiar(&error);
    }

    for (i = 0; i < app->biblioteca.prestamos.cantidad; i++) {
        const Prestamo *prestamo = &app->biblioteca.prestamos.datos[i];
        bool vencido = false;

        if (prestamo->tiene_devolucion) {
            continue;
        }
        resumen->prestamos_activos++;
        if (prestamos_esta_vencido(prestamo, hoy, &vencido, &error) && vencido) {
            resumen->prestamos_vencidos++;
        }
        error_limpiar(&error);
    }
}

bool tui_tamano_suficiente(int columnas, int filas)
{
    return columnas >= TUI_COLUMNAS && filas >= TUI_FILAS;
}

static void dibujar_horizontal(TuiBuffer *buffer, int fila, int desde, int hasta, char caracter)
{
    int col;

    if (fila < 0 || fila >= TUI_FILAS) {
        return;
    }
    for (col = desde; col <= hasta && col < TUI_COLUMNAS; col++) {
        if (col >= 0) {
            buffer->lineas[fila][col] = caracter;
        }
    }
}

static void escribir_recortado(TuiBuffer *buffer, int fila, int columna, const char *texto, int ancho)
{
    int i;

    if (buffer == NULL || texto == NULL || ancho <= 0) {
        return;
    }
    for (i = 0; i < ancho && texto[i] != '\0'; i++) {
        int col = columna + i;

        if (col >= 0 && col < TUI_COLUMNAS) {
            buffer->lineas[fila][col] = texto[i];
        }
    }
}

static char minuscula(char caracter)
{
    if (caracter >= 'A' && caracter <= 'Z') {
        return (char)(caracter - 'A' + 'a');
    }
    return caracter;
}

static bool contiene_ignorando_mayusculas(const char *texto, const char *aguja)
{
    size_t longitud;
    size_t i;

    if (texto == NULL || aguja == NULL) {
        return false;
    }
    longitud = strlen(aguja);
    if (longitud == 0) {
        return true;
    }
    for (; *texto != '\0'; texto++) {
        i = 0;
        while (i < longitud && texto[i] != '\0' && minuscula(texto[i]) == minuscula(aguja[i])) {
            i++;
        }
        if (i == longitud) {
            return true;
        }
    }
    return false;
}

static bool libro_coincide(const Libro *libro, const char *busqueda)
{
    if (busqueda[0] == '\0') {
        return true;
    }
    return contiene_ignorando_mayusculas(libro->titulo, busqueda) ||
           contiene_ignorando_mayusculas(libro->autor, busqueda) ||
           contiene_ignorando_mayusculas(libro->isbn, busqueda);
}

static size_t contar_libros_visibles(const App *app)
{
    size_t i;
    size_t total = 0;

    for (i = 0; i < app->biblioteca.libros.cantidad; i++) {
        if (libro_coincide(&app->biblioteca.libros.datos[i], app->busqueda)) {
            total++;
        }
    }
    return total;
}

static const Libro *libro_visible_en(const App *app, size_t indice)
{
    size_t i;
    size_t vistos = 0;

    for (i = 0; i < app->biblioteca.libros.cantidad; i++) {
        const Libro *libro = &app->biblioteca.libros.datos[i];

        if (!libro_coincide(libro, app->busqueda)) {
            continue;
        }
        if (vistos == indice) {
            return libro;
        }
        vistos++;
    }
    return NULL;
}

static bool persona_coincide(const App *app, const Persona *persona)
{
    if (app->filtro_personas == FILTRO_PERSONAS_ESTUDIANTES && persona->tipo != PERSONA_ESTUDIANTE) {
        return false;
    }
    if (app->filtro_personas == FILTRO_PERSONAS_EMPLEADOS && persona->tipo != PERSONA_EMPLEADO) {
        return false;
    }
    if (app->busqueda[0] == '\0') {
        return true;
    }
    return contiene_ignorando_mayusculas(persona->identificador, app->busqueda) ||
           contiene_ignorando_mayusculas(persona->nombre, app->busqueda);
}

static size_t contar_personas_visibles(const App *app)
{
    size_t i;
    size_t total = 0;

    for (i = 0; i < app->biblioteca.personas.cantidad; i++) {
        if (persona_coincide(app, &app->biblioteca.personas.datos[i])) {
            total++;
        }
    }
    return total;
}

static const Persona *persona_visible_en(const App *app, size_t indice)
{
    size_t i;
    size_t vistos = 0;

    for (i = 0; i < app->biblioteca.personas.cantidad; i++) {
        const Persona *persona = &app->biblioteca.personas.datos[i];

        if (!persona_coincide(app, persona)) {
            continue;
        }
        if (vistos == indice) {
            return persona;
        }
        vistos++;
    }
    return NULL;
}

static Fecha fecha_hoy_actual(void)
{
    Fecha hoy = {0, 0, 0};

    if (!plataforma_fecha_hoy(&hoy)) {
        hoy.anio = 0;
        hoy.mes = 0;
        hoy.dia = 0;
    }
    return hoy;
}

static bool prestamo_coincide(const App *app, const Prestamo *prestamo, Fecha hoy)
{
    bool vencido = false;
    Error error;

    if (prestamo == NULL) {
        return false;
    }
    switch (app->filtro_prestamos) {
    case FILTRO_PRESTAMOS_ACTIVOS:
        return !prestamo->tiene_devolucion;
    case FILTRO_PRESTAMOS_VENCIDOS:
        error_limpiar(&error);
        return prestamos_esta_vencido(prestamo, hoy, &vencido, &error) && vencido;
    case FILTRO_PRESTAMOS_TODOS:
    default:
        return true;
    }
}

static size_t contar_prestamos_visibles(const App *app)
{
    size_t i;
    size_t total = 0;
    Fecha hoy = fecha_hoy_actual();

    for (i = 0; i < app->biblioteca.prestamos.cantidad; i++) {
        if (prestamo_coincide(app, &app->biblioteca.prestamos.datos[i], hoy)) {
            total++;
        }
    }
    return total;
}

static const Prestamo *prestamo_visible_en(const App *app, size_t indice)
{
    size_t i;
    size_t vistos = 0;
    Fecha hoy = fecha_hoy_actual();

    for (i = 0; i < app->biblioteca.prestamos.cantidad; i++) {
        const Prestamo *prestamo = &app->biblioteca.prestamos.datos[i];

        if (!prestamo_coincide(app, prestamo, hoy)) {
            continue;
        }
        if (vistos == indice) {
            return prestamo;
        }
        vistos++;
    }
    return NULL;
}

static const char *etiqueta_estado_prestamo(const Prestamo *prestamo, Fecha hoy)
{
    bool vencido = false;
    Error error;

    if (prestamo == NULL) {
        return "";
    }
    if (prestamo->tiene_devolucion) {
        return "DEVUELTO";
    }
    error_limpiar(&error);
    if (prestamos_esta_vencido(prestamo, hoy, &vencido, &error) && vencido) {
        return "VENCIDO";
    }
    return "ACTIVO";
}

static void ajustar_seleccion(App *app)
{
    size_t total = 0;

    switch (app->pantalla) {
    case PANTALLA_LIBROS:
        total = contar_libros_visibles(app);
        break;
    case PANTALLA_PERSONAS:
        total = contar_personas_visibles(app);
        break;
    case PANTALLA_PRESTAMOS:
        total = contar_prestamos_visibles(app);
        break;
    case PANTALLA_PRINCIPAL:
    case PANTALLA_NUEVO_PRESTAMO:
    default:
        total = 0;
        break;
    }

    if (total == 0) {
        app->fila_seleccion = 0;
    } else if (app->fila_seleccion >= total) {
        app->fila_seleccion = total - 1;
    }
}

static const char *nombre_filtro(FiltroPersonas filtro)
{
    switch (filtro) {
    case FILTRO_PERSONAS_ESTUDIANTES:
        return "Estudiantes";
    case FILTRO_PERSONAS_EMPLEADOS:
        return "Empleados";
    case FILTRO_PERSONAS_TODOS:
    default:
        return "Todos";
    }
}

static const char *nombre_filtro_prestamos(FiltroPrestamos filtro)
{
    switch (filtro) {
    case FILTRO_PRESTAMOS_ACTIVOS:
        return "Activos";
    case FILTRO_PRESTAMOS_VENCIDOS:
        return "Vencidos";
    case FILTRO_PRESTAMOS_TODOS:
    default:
        return "Todos";
    }
}

static void dibujar_marco(TuiBuffer *buffer)
{
    int fila;

    for (fila = 0; fila < TUI_FILAS; fila++) {
        buffer->lineas[fila][0] = '|';
        buffer->lineas[fila][TUI_COLUMNAS - 1] = '|';
    }
    dibujar_horizontal(buffer, 0, 0, TUI_COLUMNAS - 1, '-');
    buffer->lineas[0][0] = '+';
    buffer->lineas[0][TUI_COLUMNAS - 1] = '+';

    dibujar_horizontal(buffer, 2, 0, TUI_COLUMNAS - 1, '-');
    buffer->lineas[2][0] = '+';
    buffer->lineas[2][TUI_MENU_SEPARADOR] = '+';
    buffer->lineas[2][TUI_COLUMNAS - 1] = '+';

    for (fila = TUI_CUERPO_INICIO; fila <= TUI_CUERPO_FIN; fila++) {
        buffer->lineas[fila][TUI_MENU_SEPARADOR] = '|';
    }

    dibujar_horizontal(buffer, TUI_CUERPO_FIN + 1, 0, TUI_COLUMNAS - 1, '-');
    buffer->lineas[TUI_CUERPO_FIN + 1][0] = '+';
    buffer->lineas[TUI_CUERPO_FIN + 1][TUI_MENU_SEPARADOR] = '+';
    buffer->lineas[TUI_CUERPO_FIN + 1][TUI_COLUMNAS - 1] = '+';

    dibujar_horizontal(buffer, TUI_FILA_TECLAS + 1, 0, TUI_COLUMNAS - 1, '-');
    buffer->lineas[TUI_FILA_TECLAS + 1][0] = '+';
    buffer->lineas[TUI_FILA_TECLAS + 1][TUI_COLUMNAS - 1] = '+';

    dibujar_horizontal(buffer, TUI_FILAS - 1, 0, TUI_COLUMNAS - 1, '-');
    buffer->lineas[TUI_FILAS - 1][0] = '+';
    buffer->lineas[TUI_FILAS - 1][TUI_COLUMNAS - 1] = '+';
}

static void dibujar_marco_secundaria(TuiBuffer *buffer)
{
    int fila;

    for (fila = 0; fila < TUI_FILAS; fila++) {
        buffer->lineas[fila][0] = '|';
        buffer->lineas[fila][TUI_COLUMNAS - 1] = '|';
    }

    dibujar_horizontal(buffer, 0, 0, TUI_COLUMNAS - 1, '-');
    buffer->lineas[0][0] = '+';
    buffer->lineas[0][TUI_COLUMNAS - 1] = '+';

    dibujar_horizontal(buffer, TUI_SEC_SEPARADOR, 0, TUI_COLUMNAS - 1, '-');
    buffer->lineas[TUI_SEC_SEPARADOR][0] = '+';
    buffer->lineas[TUI_SEC_SEPARADOR][TUI_COLUMNAS - 1] = '+';

    dibujar_horizontal(buffer, TUI_SEC_SEPARADOR_INFERIOR, 1, TUI_COLUMNAS - 2, '-');

    dibujar_horizontal(buffer, TUI_FILAS - 1, 0, TUI_COLUMNAS - 1, '-');
    buffer->lineas[TUI_FILAS - 1][0] = '+';
    buffer->lineas[TUI_FILAS - 1][TUI_COLUMNAS - 1] = '+';
}

static void dibujar_principal(const App *app, TuiBuffer *buffer)
{
    char fecha_texto[32] = "Hoy: ---- -- --";
    char valor[32];
    Fecha hoy = {0, 0, 0};
    ResumenBiblioteca resumen;
    Error error;
    int i;

    error_limpiar(&error);
    if (plataforma_fecha_hoy(&hoy)) {
        char solo_fecha[16];

        if (fecha_formatear(hoy, solo_fecha, sizeof solo_fecha, &error)) {
            snprintf(fecha_texto, sizeof fecha_texto, "Hoy: %s", solo_fecha);
        }
    }

    dibujar_marco(buffer);
    tui_buffer_escribir(buffer, 1, 2, "Sistema de biblioteca");
    tui_buffer_escribir(buffer, 1, TUI_COLUMNAS - 2 - (int)strlen(fecha_texto), fecha_texto);

    tui_buffer_escribir(buffer, 3, 2, "MENU");
    for (i = 0; i < TUI_MENU_ITEMS; i++) {
        char opcion[32];

        snprintf(opcion, sizeof opcion, "%c %s", app->seleccion == (size_t)i ? '>' : ' ', TUI_MENU[i]);
        tui_buffer_escribir(buffer, 5 + i, 2, opcion);
    }

    tui_resumen_calcular(app, hoy, &resumen);
    tui_buffer_escribir(buffer, 3, 30, "Resumen General");

    tui_buffer_escribir(buffer, 5, 30, "Libros registrados:");
    snprintf(valor, sizeof valor, "[ %3d ]", resumen.libros);
    tui_buffer_escribir(buffer, 5, 58, valor);

    tui_buffer_escribir(buffer, 6, 30, "Ejemplares disponibles:");
    snprintf(valor, sizeof valor, "[ %3d ]", resumen.ejemplares_disponibles);
    tui_buffer_escribir(buffer, 6, 58, valor);

    tui_buffer_escribir(buffer, 7, 30, "Prestamos activos:");
    snprintf(valor, sizeof valor, "[ %3d ]", resumen.prestamos_activos);
    tui_buffer_escribir(buffer, 7, 58, valor);

    tui_buffer_escribir(buffer, 8, 30, "Prestamos vencidos:");
    snprintf(valor, sizeof valor, "[ %3d ]", resumen.prestamos_vencidos);
    tui_buffer_escribir(buffer, 8, 58, valor);

    tui_buffer_escribir(buffer, 10, 30, "Archivo: " BIBLIOTECA_RUTA_DATOS);

    tui_buffer_escribir(buffer, TUI_FILA_TECLAS, 2, TUI_TECLAS);
    tui_buffer_escribir(buffer, TUI_FILA_MENSAJE_TITULO, 2, "Estado / mensajes:");
    if (app->mensaje[0] != '\0') {
        tui_buffer_escribir(buffer, TUI_FILA_MENSAJE, 2, app->mensaje);
    }
}

static void dibujar_mensaje(const App *app, TuiBuffer *buffer)
{
    tui_buffer_escribir(buffer, TUI_SEC_MENSAJE_TITULO, 2, "Estado / mensajes:");
    if (app->mensaje[0] != '\0') {
        tui_buffer_escribir(buffer, TUI_SEC_MENSAJE, 2, app->mensaje);
    }
}

static void dibujar_barra_busqueda(const App *app, TuiBuffer *buffer)
{
    int columna;

    tui_buffer_escribir(buffer, TUI_SEC_BUSQUEDA, 2, "Buscar [B]: [");
    columna = 2 + (int)strlen("Buscar [B]: [");
    tui_buffer_escribir(buffer, TUI_SEC_BUSQUEDA, columna, app->busqueda);
    columna += (int)strlen(app->busqueda);
    tui_buffer_escribir(buffer, TUI_SEC_BUSQUEDA, columna, app->modo == MODO_BUSQUEDA ? "_]" : "]");
}

static void dibujar_tabla_libros(const App *app, TuiBuffer *buffer)
{
    size_t total = contar_libros_visibles(app);
    size_t maximo = (size_t)TUI_SEC_FILAS_VISIBLES;
    size_t inicio = 0;
    size_t i;
    int fila = TUI_SEC_FILA_INICIO;

    tui_buffer_escribir(buffer, TUI_SEC_ENCABEZADO, 3, "ID");
    tui_buffer_escribir(buffer, TUI_SEC_ENCABEZADO, 8, "Titulo");
    tui_buffer_escribir(buffer, TUI_SEC_ENCABEZADO, 33, "Autor");
    tui_buffer_escribir(buffer, TUI_SEC_ENCABEZADO, 52, "ISBN");
    tui_buffer_escribir(buffer, TUI_SEC_ENCABEZADO, 65, "Ejemp");
    tui_buffer_escribir(buffer, TUI_SEC_ENCABEZADO, 71, "Disp");
    dibujar_horizontal(buffer, TUI_SEC_SEPARADOR_TABLA, 1, TUI_COLUMNAS - 2, '-');

    if (total == 0) {
        tui_buffer_escribir(buffer, TUI_SEC_FILA_INICIO, 3, "sin registros");
        return;
    }

    if (app->fila_seleccion >= maximo) {
        inicio = app->fila_seleccion - (maximo - 1);
    }
    for (i = inicio; i < total && fila <= TUI_SEC_FILA_FIN; i++, fila++) {
        const Libro *libro = libro_visible_en(app, i);
        char numero[16];
        int disponibles = 0;
        Error error;

        if (libro == NULL) {
            continue;
        }
        error_limpiar(&error);
        if (!catalogo_disponibilidad(&app->biblioteca, libro->id, &disponibles, &error)) {
            disponibles = 0;
        }
        if (i == app->fila_seleccion) {
            buffer->lineas[fila][1] = '>';
        }
        snprintf(numero, sizeof numero, "%d", libro->id);
        escribir_recortado(buffer, fila, 3, numero, 4);
        escribir_recortado(buffer, fila, 8, libro->titulo, 24);
        escribir_recortado(buffer, fila, 33, libro->autor, 18);
        escribir_recortado(buffer, fila, 52, libro->isbn, 12);
        snprintf(numero, sizeof numero, "%d", libro->ejemplares_totales);
        escribir_recortado(buffer, fila, 66, numero, 4);
        snprintf(numero, sizeof numero, "%d", disponibles);
        escribir_recortado(buffer, fila, 72, numero, 6);
    }
}

static void dibujar_tabla_personas(const App *app, TuiBuffer *buffer)
{
    size_t total = contar_personas_visibles(app);
    size_t maximo = (size_t)TUI_SEC_FILAS_VISIBLES;
    size_t inicio = 0;
    size_t i;
    int fila = TUI_SEC_FILA_INICIO;

    tui_buffer_escribir(buffer, TUI_SEC_ENCABEZADO, 3, "ID");
    tui_buffer_escribir(buffer, TUI_SEC_ENCABEZADO, 8, "Codigo");
    tui_buffer_escribir(buffer, TUI_SEC_ENCABEZADO, 25, "Nombre");
    tui_buffer_escribir(buffer, TUI_SEC_ENCABEZADO, 50, "Estado/Cargo");
    dibujar_horizontal(buffer, TUI_SEC_SEPARADOR_TABLA, 1, TUI_COLUMNAS - 2, '-');

    if (total == 0) {
        tui_buffer_escribir(buffer, TUI_SEC_FILA_INICIO, 3, "sin registros");
        return;
    }

    if (app->fila_seleccion >= maximo) {
        inicio = app->fila_seleccion - (maximo - 1);
    }
    for (i = inicio; i < total && fila <= TUI_SEC_FILA_FIN; i++, fila++) {
        const Persona *persona = persona_visible_en(app, i);
        char numero[16];
        const char *estado;

        if (persona == NULL) {
            continue;
        }
        if (persona->tipo == PERSONA_EMPLEADO) {
            estado = persona->activo ? "Empleado" : "Empleado (inactivo)";
        } else {
            estado = persona->activo ? "ACTIVO" : "INACTIVO";
        }
        if (i == app->fila_seleccion) {
            buffer->lineas[fila][1] = '>';
        }
        snprintf(numero, sizeof numero, "%d", persona->id);
        escribir_recortado(buffer, fila, 3, numero, 4);
        escribir_recortado(buffer, fila, 8, persona->identificador, 16);
        escribir_recortado(buffer, fila, 25, persona->nombre, 24);
        escribir_recortado(buffer, fila, 50, estado, 22);
    }
}

static const char *etiqueta_campo(AccionFormulario accion, size_t indice)
{
    static const char *const etiquetas_libro[] = {"Titulo:", "Autor:", "ISBN:", "Ejemplares:"};
    static const char *const etiquetas_alta_persona[] = {"Tipo (E/M):", "Codigo:", "Nombre:"};
    static const char *const etiquetas_edicion_persona[] = {"Codigo:", "Nombre:", "Activo (S/N):"};
    static const char *const etiquetas_prestamo[] = {"ID Libro:", "ID Estudiante:", "ID Empleado:",
                                                     "Fecha prestamo:", "Fecha vence:"};
    static const char *const etiquetas_devolucion[] = {"ID prestamo:", "Fecha devolucion:"};

    switch (accion) {
    case ACCION_LIBRO_ALTA:
    case ACCION_LIBRO_EDICION:
        return indice < 4 ? etiquetas_libro[indice] : "";
    case ACCION_PERSONA_ALTA:
        return indice < 3 ? etiquetas_alta_persona[indice] : "";
    case ACCION_PERSONA_EDICION:
        return indice < 3 ? etiquetas_edicion_persona[indice] : "";
    case ACCION_PRESTAMO_ALTA:
        return indice < 5 ? etiquetas_prestamo[indice] : "";
    case ACCION_DEVOLUCION:
        return indice < 2 ? etiquetas_devolucion[indice] : "";
    default:
        return "";
    }
}

static const char *titulo_formulario(AccionFormulario accion)
{
    switch (accion) {
    case ACCION_LIBRO_ALTA:
        return "Nuevo libro";
    case ACCION_LIBRO_EDICION:
        return "Editar libro";
    case ACCION_PERSONA_ALTA:
        return "Nueva persona";
    case ACCION_PERSONA_EDICION:
        return "Editar persona";
    case ACCION_PRESTAMO_ALTA:
        return "Nuevo prestamo";
    case ACCION_DEVOLUCION:
        return "Registrar devolucion";
    default:
        return "Formulario";
    }
}

static void dibujar_formulario(const App *app, TuiBuffer *buffer)
{
    const Formulario *formulario = &app->formulario;
    size_t i;
    int fila = TUI_SEC_FORM_INICIO;

    tui_buffer_escribir(buffer, TUI_SEC_BUSQUEDA, 2, titulo_formulario(formulario->accion));
    for (i = 0; i < formulario->cantidad && fila < TUI_SEC_SEPARADOR_INFERIOR; i++, fila += TUI_SEC_FORM_PASO) {
        const char *etiqueta = etiqueta_campo(formulario->accion, i);
        int columna;

        tui_buffer_escribir(buffer, fila, 3, i == formulario->indice ? ">" : " ");
        tui_buffer_escribir(buffer, fila, 5, etiqueta);
        columna = 5 + (int)strlen(etiqueta) + 1;
        tui_buffer_escribir(buffer, fila, columna, "[");
        columna += 1;
        tui_buffer_escribir(buffer, fila, columna, formulario->campos[i]);
        columna += (int)strlen(formulario->campos[i]);
        tui_buffer_escribir(buffer, fila, columna, i == formulario->indice ? "_]" : "]");
    }
    tui_buffer_escribir(buffer, TUI_SEC_TECLAS, 2,
                        "[Tab/Flechas] Campo  [Enter] Guardar  [Esc] Cancelar");
}

static void dibujar_confirmacion(const App *app, TuiBuffer *buffer)
{
    const int izquierda = 14;
    const int derecha = 66;
    const int superior = 8;
    const int inferior = 14;
    int fila;

    dibujar_horizontal(buffer, superior, izquierda, derecha, '-');
    dibujar_horizontal(buffer, inferior, izquierda, derecha, '-');
    for (fila = superior; fila <= inferior; fila++) {
        buffer->lineas[fila][izquierda] = '|';
        buffer->lineas[fila][derecha] = '|';
    }
    buffer->lineas[superior][izquierda] = '+';
    buffer->lineas[superior][derecha] = '+';
    buffer->lineas[inferior][izquierda] = '+';
    buffer->lineas[inferior][derecha] = '+';

    escribir_recortado(buffer, superior + 1, izquierda + 2,
                       app->confirmacion_accion == ACCION_SALIR ? "Cambios sin guardar"
                                                                 : "Confirmar eliminacion",
                       derecha - izquierda - 3);
    escribir_recortado(buffer, superior + 3, izquierda + 2, app->confirmacion_texto, derecha - izquierda - 3);
    escribir_recortado(buffer, inferior - 1, izquierda + 2, "[S] Si   [N] No", derecha - izquierda - 3);
}

static void dibujar_pie_libros(TuiBuffer *buffer)
{
    tui_buffer_escribir(buffer, TUI_SEC_TECLAS, 2, TUI_TECLAS_LIBROS);
    tui_buffer_escribir(buffer, TUI_SEC_TECLAS_2, 2, "[Esc] Volver");
}

static void dibujar_pie_personas(const App *app, TuiBuffer *buffer)
{
    tui_buffer_escribir(buffer, TUI_SEC_TECLAS, 2, TUI_TECLAS_PERSONAS);
    tui_buffer_escribir(buffer, TUI_SEC_TECLAS_2, 2, "[X] Eliminar   [F] Filtrar: ");
    tui_buffer_escribir(buffer, TUI_SEC_TECLAS_2, 30, nombre_filtro(app->filtro_personas));
    tui_buffer_escribir(buffer, TUI_SEC_TECLAS_2, 60, "[Esc] Volver");
}

static void dibujar_libros(const App *app, TuiBuffer *buffer)
{
    dibujar_marco_secundaria(buffer);
    tui_buffer_escribir(buffer, TUI_SEC_TITULO, 2, "Gestion de libros");
    tui_buffer_escribir(buffer, TUI_SEC_TITULO, TUI_COLUMNAS - 2 - (int)strlen("[Esc] Volver"), "[Esc] Volver");

    if (app->modo == MODO_FORMULARIO) {
        dibujar_formulario(app, buffer);
        dibujar_mensaje(app, buffer);
        return;
    }

    dibujar_barra_busqueda(app, buffer);
    dibujar_tabla_libros(app, buffer);
    dibujar_pie_libros(buffer);
    dibujar_mensaje(app, buffer);
    if (app->modo == MODO_CONFIRMACION) {
        dibujar_confirmacion(app, buffer);
    }
}

static void dibujar_personas(const App *app, TuiBuffer *buffer)
{
    dibujar_marco_secundaria(buffer);
    tui_buffer_escribir(buffer, TUI_SEC_TITULO, 2, "Gestion de personas");
    tui_buffer_escribir(buffer, TUI_SEC_TITULO, TUI_COLUMNAS - 2 - (int)strlen("[Esc] Volver"), "[Esc] Volver");

    if (app->modo == MODO_FORMULARIO) {
        dibujar_formulario(app, buffer);
        dibujar_mensaje(app, buffer);
        return;
    }

    dibujar_barra_busqueda(app, buffer);
    dibujar_tabla_personas(app, buffer);
    dibujar_pie_personas(app, buffer);
    dibujar_mensaje(app, buffer);
    if (app->modo == MODO_CONFIRMACION) {
        dibujar_confirmacion(app, buffer);
    }
}

static void dibujar_tabla_prestamos(const App *app, TuiBuffer *buffer)
{
    size_t total = contar_prestamos_visibles(app);
    size_t maximo = (size_t)TUI_SEC_FILAS_VISIBLES;
    size_t inicio = 0;
    size_t i;
    int fila = TUI_SEC_FILA_INICIO;
    Fecha hoy = fecha_hoy_actual();

    tui_buffer_escribir(buffer, TUI_SEC_ENCABEZADO, 2, "ID");
    tui_buffer_escribir(buffer, TUI_SEC_ENCABEZADO, 7, "Libro");
    tui_buffer_escribir(buffer, TUI_SEC_ENCABEZADO, 30, "Estudiante");
    tui_buffer_escribir(buffer, TUI_SEC_ENCABEZADO, 49, "Prestamo");
    tui_buffer_escribir(buffer, TUI_SEC_ENCABEZADO, 60, "Vence");
    tui_buffer_escribir(buffer, TUI_SEC_ENCABEZADO, 71, "Estado");
    dibujar_horizontal(buffer, TUI_SEC_SEPARADOR_TABLA, 1, TUI_COLUMNAS - 2, '-');

    if (total == 0) {
        tui_buffer_escribir(buffer, TUI_SEC_FILA_INICIO, 3, "sin registros");
        return;
    }

    if (app->fila_seleccion >= maximo) {
        inicio = app->fila_seleccion - (maximo - 1);
    }
    for (i = inicio; i < total && fila <= TUI_SEC_FILA_FIN; i++, fila++) {
        const Prestamo *prestamo = prestamo_visible_en(app, i);
        const Libro *libro;
        const Persona *persona;
        char numero[16];
        char fecha_prestamo[16] = "---- -- --";
        char fecha_vence[16] = "---- -- --";
        Error error;

        if (prestamo == NULL) {
            continue;
        }
        error_limpiar(&error);
        libro = catalogo_buscar_por_id(&app->biblioteca, prestamo->libro_id, &error);
        error_limpiar(&error);
        persona = personas_buscar_por_id(&app->biblioteca, prestamo->persona_id, &error);
        error_limpiar(&error);
        fecha_formatear(prestamo->fecha_prestamo, fecha_prestamo, sizeof fecha_prestamo, &error);
        error_limpiar(&error);
        fecha_formatear(prestamo->fecha_vencimiento, fecha_vence, sizeof fecha_vence, &error);
        error_limpiar(&error);

        if (i == app->fila_seleccion) {
            buffer->lineas[fila][1] = '>';
        }
        snprintf(numero, sizeof numero, "%d", prestamo->id);
        escribir_recortado(buffer, fila, 2, numero, 4);
        if (libro != NULL) {
            escribir_recortado(buffer, fila, 7, libro->titulo, 22);
        } else {
            snprintf(numero, sizeof numero, "#%d", prestamo->libro_id);
            escribir_recortado(buffer, fila, 7, numero, 22);
        }
        if (persona != NULL) {
            escribir_recortado(buffer, fila, 30, persona->nombre, 18);
        } else {
            snprintf(numero, sizeof numero, "#%d", prestamo->persona_id);
            escribir_recortado(buffer, fila, 30, numero, 18);
        }
        escribir_recortado(buffer, fila, 49, fecha_prestamo, 10);
        escribir_recortado(buffer, fila, 60, fecha_vence, 10);
        escribir_recortado(buffer, fila, 71, etiqueta_estado_prestamo(prestamo, hoy), 8);
    }
}

static void dibujar_pie_prestamos(TuiBuffer *buffer)
{
    tui_buffer_escribir(buffer, TUI_SEC_TECLAS, 2,
                        "[N] Nuevo  [D] Devolver  [T] Todos  [A] Activos  [V] Vencidos");
    tui_buffer_escribir(buffer, TUI_SEC_TECLAS_2, 2, "[Esc] Volver");
}

static void dibujar_prestamos(const App *app, TuiBuffer *buffer)
{
    dibujar_marco_secundaria(buffer);
    tui_buffer_escribir(buffer, TUI_SEC_TITULO, 2, "Prestamos y devoluciones");
    tui_buffer_escribir(buffer, TUI_SEC_TITULO, TUI_COLUMNAS - 2 - (int)strlen("[Esc] Volver"), "[Esc] Volver");

    if (app->modo == MODO_FORMULARIO) {
        dibujar_formulario(app, buffer);
        dibujar_mensaje(app, buffer);
        return;
    }

    tui_buffer_escribir(buffer, TUI_SEC_BUSQUEDA, 2, "Filtro: ");
    tui_buffer_escribir(buffer, TUI_SEC_BUSQUEDA, 10, nombre_filtro_prestamos(app->filtro_prestamos));
    dibujar_tabla_prestamos(app, buffer);
    dibujar_pie_prestamos(buffer);
    dibujar_mensaje(app, buffer);
}

static void dibujar_nuevo_prestamo(const App *app, TuiBuffer *buffer)
{
    dibujar_marco_secundaria(buffer);
    tui_buffer_escribir(buffer, TUI_SEC_TITULO, 2, "Nuevo prestamo");
    tui_buffer_escribir(buffer, TUI_SEC_TITULO, TUI_COLUMNAS - 2 - (int)strlen("[Esc] Volver"), "[Esc] Volver");
    dibujar_formulario(app, buffer);
    dibujar_mensaje(app, buffer);
}

void tui_dibujar(const App *app, TuiBuffer *buffer)
{
    if (buffer == NULL) {
        return;
    }
    tui_buffer_inicializar(buffer);
    if (app == NULL) {
        return;
    }

    switch (app->pantalla) {
    case PANTALLA_PRINCIPAL:
        dibujar_principal(app, buffer);
        break;
    case PANTALLA_LIBROS:
        dibujar_libros(app, buffer);
        break;
    case PANTALLA_PERSONAS:
        dibujar_personas(app, buffer);
        break;
    case PANTALLA_PRESTAMOS:
        dibujar_prestamos(app, buffer);
        break;
    case PANTALLA_NUEVO_PRESTAMO:
        dibujar_nuevo_prestamo(app, buffer);
        break;
    }
}

void tui_dibujar_con_tamano(const App *app, TuiBuffer *buffer, int columnas, int filas)
{
    if (buffer == NULL) {
        return;
    }
    tui_buffer_inicializar(buffer);
    if (!tui_tamano_suficiente(columnas, filas)) {
        char aviso[128];
        int longitud;
        int columna;

        snprintf(aviso, sizeof aviso, "Terminal demasiado pequena: se requieren %dx%d (actual %dx%d).",
                 TUI_COLUMNAS, TUI_FILAS, columnas, filas);
        longitud = (int)strlen(aviso);
        columna = (TUI_COLUMNAS - longitud) / 2;
        tui_buffer_escribir(buffer, TUI_FILAS / 2, columna < 0 ? 0 : columna, aviso);
        return;
    }
    tui_dibujar(app, buffer);
}

static void limpiar_formulario(Formulario *formulario)
{
    memset(formulario, 0, sizeof *formulario);
}

static void abrir_alta_libro(App *app)
{
    Formulario *formulario = &app->formulario;

    limpiar_formulario(formulario);
    formulario->accion = ACCION_LIBRO_ALTA;
    formulario->cantidad = 4;
    app->modo = MODO_FORMULARIO;
    app_establecer_mensaje(app, "");
}

static void abrir_edicion_libro(App *app)
{
    const Libro *libro = libro_visible_en(app, app->fila_seleccion);
    Formulario *formulario = &app->formulario;

    if (libro == NULL) {
        app_establecer_mensaje(app, "No hay un libro seleccionado");
        return;
    }
    limpiar_formulario(formulario);
    formulario->accion = ACCION_LIBRO_EDICION;
    formulario->cantidad = 4;
    formulario->objetivo_id = libro->id;
    snprintf(formulario->campos[0], TUI_CAMPO_MAX, "%s", libro->titulo);
    snprintf(formulario->campos[1], TUI_CAMPO_MAX, "%s", libro->autor);
    snprintf(formulario->campos[2], TUI_CAMPO_MAX, "%s", libro->isbn);
    snprintf(formulario->campos[3], TUI_CAMPO_MAX, "%d", libro->ejemplares_totales);
    app->modo = MODO_FORMULARIO;
    app_establecer_mensaje(app, "");
}

static void abrir_alta_persona(App *app)
{
    Formulario *formulario = &app->formulario;

    limpiar_formulario(formulario);
    formulario->accion = ACCION_PERSONA_ALTA;
    formulario->cantidad = 3;
    snprintf(formulario->campos[0], TUI_CAMPO_MAX, "%s",
             app->filtro_personas == FILTRO_PERSONAS_EMPLEADOS ? "M" : "E");
    app->modo = MODO_FORMULARIO;
    app_establecer_mensaje(app, "");
}

static void abrir_edicion_persona(App *app)
{
    const Persona *persona = persona_visible_en(app, app->fila_seleccion);
    Formulario *formulario = &app->formulario;

    if (persona == NULL) {
        app_establecer_mensaje(app, "No hay una persona seleccionada");
        return;
    }
    limpiar_formulario(formulario);
    formulario->accion = ACCION_PERSONA_EDICION;
    formulario->cantidad = 3;
    formulario->objetivo_id = persona->id;
    snprintf(formulario->campos[0], TUI_CAMPO_MAX, "%s", persona->identificador);
    snprintf(formulario->campos[1], TUI_CAMPO_MAX, "%s", persona->nombre);
    snprintf(formulario->campos[2], TUI_CAMPO_MAX, "%s", persona->activo ? "S" : "N");
    app->modo = MODO_FORMULARIO;
    app_establecer_mensaje(app, "");
}

static void abrir_nuevo_prestamo(App *app)
{
    Formulario *formulario = &app->formulario;

    limpiar_formulario(formulario);
    formulario->accion = ACCION_PRESTAMO_ALTA;
    formulario->cantidad = 5;
    app->pantalla = PANTALLA_NUEVO_PRESTAMO;
    app->fila_seleccion = 0;
    app->modo = MODO_FORMULARIO;
    app_establecer_mensaje(app, "");
}

static void abrir_devolucion(App *app)
{
    Formulario *formulario = &app->formulario;

    limpiar_formulario(formulario);
    formulario->accion = ACCION_DEVOLUCION;
    formulario->cantidad = 2;
    app->modo = MODO_FORMULARIO;
    app_establecer_mensaje(app, "");
}

static void abrir_confirmacion(App *app, AccionFormulario accion, int id, const char *texto)
{
    app->confirmacion_accion = accion;
    app->confirmacion_id = id;
    snprintf(app->confirmacion_texto, sizeof app->confirmacion_texto, "%s", texto);
    app->modo = MODO_CONFIRMACION;
    app_establecer_mensaje(app, "");
}

static void abrir_baja_libro(App *app)
{
    const Libro *libro = libro_visible_en(app, app->fila_seleccion);
    char texto[TUI_CONFIRMACION_MAX];

    if (libro == NULL) {
        app_establecer_mensaje(app, "No hay un libro seleccionado");
        return;
    }
    snprintf(texto, sizeof texto, "Eliminar libro #%d?", libro->id);
    abrir_confirmacion(app, ACCION_LIBRO_BAJA, libro->id, texto);
}

static void abrir_baja_persona(App *app)
{
    const Persona *persona = persona_visible_en(app, app->fila_seleccion);
    char texto[TUI_CONFIRMACION_MAX];

    if (persona == NULL) {
        app_establecer_mensaje(app, "No hay una persona seleccionada");
        return;
    }
    snprintf(texto, sizeof texto, "Eliminar persona #%d?", persona->id);
    abrir_confirmacion(app, ACCION_PERSONA_BAJA, persona->id, texto);
}

static bool parsear_entero_positivo(const char *texto, int *salida)
{
    char *fin = NULL;
    long valor;

    if (texto == NULL || texto[0] == '\0') {
        return false;
    }
    valor = strtol(texto, &fin, 10);
    if (fin == NULL || *fin != '\0' || valor < 1 || valor > 1000000) {
        return false;
    }
    *salida = (int)valor;
    return true;
}

static bool formulario_confirmar(App *app)
{
    Formulario *formulario = &app->formulario;
    Error error;

    error_limpiar(&error);

    switch (formulario->accion) {
    case ACCION_LIBRO_ALTA: {
        Libro libro;
        int ejemplares;

        if (!parsear_entero_positivo(formulario->campos[3], &ejemplares)) {
            app_establecer_mensaje(app, "Ejemplares invalidos");
            return true;
        }
        if (catalogo_registrar(&app->biblioteca, formulario->campos[0], formulario->campos[1],
                               formulario->campos[2], ejemplares, &libro, &error)) {
            app->modo = MODO_NORMAL;
            app->cambios_pendientes = true;
            app_establecer_mensaje(app, "Libro registrado");
        } else {
            app_establecer_mensaje(app, error.mensaje);
        }
        return true;
    }
    case ACCION_LIBRO_EDICION: {
        int ejemplares;

        if (!parsear_entero_positivo(formulario->campos[3], &ejemplares)) {
            app_establecer_mensaje(app, "Ejemplares invalidos");
            return true;
        }
        if (catalogo_modificar(&app->biblioteca, formulario->objetivo_id, formulario->campos[0],
                               formulario->campos[1], formulario->campos[2], ejemplares, &error)) {
            app->modo = MODO_NORMAL;
            app->cambios_pendientes = true;
            app_establecer_mensaje(app, "Libro modificado");
        } else {
            app_establecer_mensaje(app, error.mensaje);
        }
        return true;
    }
    case ACCION_PERSONA_ALTA: {
        Persona persona;
        char tipo = formulario->campos[0][0];
        bool registrada;

        if (tipo == 'E' || tipo == 'e') {
            registrada = personas_registrar_estudiante(&app->biblioteca, formulario->campos[1],
                                                       formulario->campos[2], &persona, &error);
        } else if (tipo == 'M' || tipo == 'm') {
            registrada = personas_registrar_empleado(&app->biblioteca, formulario->campos[1],
                                                     formulario->campos[2], &persona, &error);
        } else {
            app_establecer_mensaje(app, "Tipo invalido: use E (estudiante) o M (empleado)");
            return true;
        }
        if (registrada) {
            app->modo = MODO_NORMAL;
            app->cambios_pendientes = true;
            app_establecer_mensaje(app, "Persona registrada");
        } else {
            app_establecer_mensaje(app, error.mensaje);
        }
        return true;
    }
    case ACCION_PERSONA_EDICION: {
        char activo = formulario->campos[2][0];
        bool nuevo_estado;

        if (activo != 'S' && activo != 's' && activo != 'N' && activo != 'n') {
            app_establecer_mensaje(app, "Valor de activo invalido: use S o N");
            return true;
        }
        nuevo_estado = activo == 'S' || activo == 's';
        if (personas_modificar(&app->biblioteca, formulario->objetivo_id, formulario->campos[0],
                               formulario->campos[1], nuevo_estado, &error)) {
            app->modo = MODO_NORMAL;
            app->cambios_pendientes = true;
            app_establecer_mensaje(app, "Persona modificada");
        } else {
            app_establecer_mensaje(app, error.mensaje);
        }
        return true;
    }
    case ACCION_PRESTAMO_ALTA: {
        int libro_id;
        int persona_id;
        bool hay_estudiante = formulario->campos[1][0] != '\0';
        bool hay_empleado = formulario->campos[2][0] != '\0';
        Fecha fecha_prestamo;
        Fecha fecha_vencimiento;
        Prestamo prestamo;

        if (hay_estudiante == hay_empleado) {
            app_establecer_mensaje(app, "Informe solo un ID de estudiante o de empleado");
            return true;
        }
        if (!parsear_entero_positivo(formulario->campos[0], &libro_id)) {
            app_establecer_mensaje(app, "ID de libro invalido");
            return true;
        }
        if (hay_estudiante) {
            if (!parsear_entero_positivo(formulario->campos[1], &persona_id)) {
                app_establecer_mensaje(app, "ID de estudiante invalido");
                return true;
            }
        } else if (!parsear_entero_positivo(formulario->campos[2], &persona_id)) {
            app_establecer_mensaje(app, "ID de empleado invalido");
            return true;
        }

        error_limpiar(&error);
        if (!fecha_parsear(formulario->campos[3], &fecha_prestamo, &error)) {
            app_establecer_mensaje(app, error.mensaje);
            return true;
        }
        error_limpiar(&error);
        if (!fecha_parsear(formulario->campos[4], &fecha_vencimiento, &error)) {
            app_establecer_mensaje(app, error.mensaje);
            return true;
        }
        error_limpiar(&error);
        if (prestamos_registrar(&app->biblioteca, libro_id, persona_id, fecha_prestamo, fecha_vencimiento,
                                &prestamo, &error)) {
            app->modo = MODO_NORMAL;
            app->pantalla = PANTALLA_PRESTAMOS;
            app->fila_seleccion = 0;
            app->cambios_pendientes = true;
            app_establecer_mensaje(app, "Prestamo registrado");
        } else {
            app_establecer_mensaje(app, error.mensaje);
        }
        return true;
    }
    case ACCION_DEVOLUCION: {
        int prestamo_id;
        Fecha fecha_devolucion;

        if (!parsear_entero_positivo(formulario->campos[0], &prestamo_id)) {
            app_establecer_mensaje(app, "ID de prestamo invalido");
            return true;
        }
        error_limpiar(&error);
        if (!fecha_parsear(formulario->campos[1], &fecha_devolucion, &error)) {
            app_establecer_mensaje(app, error.mensaje);
            return true;
        }
        error_limpiar(&error);
        if (prestamos_devolver(&app->biblioteca, prestamo_id, fecha_devolucion, &error)) {
            app->modo = MODO_NORMAL;
            app->pantalla = PANTALLA_PRESTAMOS;
            app->cambios_pendientes = true;
            app_establecer_mensaje(app, "Prestamo devuelto");
        } else {
            app_establecer_mensaje(app, error.mensaje);
        }
        return true;
    }
    default:
        app->modo = MODO_NORMAL;
        return true;
    }
}

static bool manejar_formulario(App *app, Tecla tecla)
{
    Formulario *formulario = &app->formulario;
    size_t longitud;

    switch (tecla) {
    case TECLA_ESC:
        if (formulario->accion == ACCION_PRESTAMO_ALTA) {
            app->pantalla = PANTALLA_PRESTAMOS;
        }
        app->modo = MODO_NORMAL;
        app_establecer_mensaje(app, "Operacion cancelada");
        return true;
    case TECLA_ENTER:
        return formulario_confirmar(app);
    case TECLA_TAB:
    case TECLA_ABAJO:
        formulario->indice = (formulario->indice + 1) % formulario->cantidad;
        return true;
    case TECLA_ARRIBA:
        formulario->indice = (formulario->indice + formulario->cantidad - 1) % formulario->cantidad;
        return true;
    case TECLA_RETROCESO:
        longitud = strlen(formulario->campos[formulario->indice]);
        if (longitud > 0) {
            formulario->campos[formulario->indice][longitud - 1] = '\0';
        }
        return true;
    default:
        if (tecla_es_texto(tecla)) {
            longitud = strlen(formulario->campos[formulario->indice]);
            if (longitud + 1 < TUI_CAMPO_MAX) {
                formulario->campos[formulario->indice][longitud] = (char)tecla;
                formulario->campos[formulario->indice][longitud + 1] = '\0';
            }
            return true;
        }
        return false;
    }
}

static bool manejar_busqueda(App *app, Tecla tecla)
{
    size_t longitud;

    switch (tecla) {
    case TECLA_ESC:
        app->busqueda[0] = '\0';
        app->modo = MODO_NORMAL;
        app->fila_seleccion = 0;
        app_establecer_mensaje(app, "Busqueda cancelada");
        return true;
    case TECLA_ENTER:
        app->modo = MODO_NORMAL;
        app->fila_seleccion = 0;
        return true;
    case TECLA_RETROCESO:
        longitud = strlen(app->busqueda);
        if (longitud > 0) {
            app->busqueda[longitud - 1] = '\0';
        }
        return true;
    default:
        if (tecla_es_texto(tecla)) {
            longitud = strlen(app->busqueda);
            if (longitud + 1 < TUI_BUSQUEDA_MAX) {
                app->busqueda[longitud] = (char)tecla;
                app->busqueda[longitud + 1] = '\0';
            }
            return true;
        }
        return false;
    }
}

static bool manejar_confirmacion(App *app, Tecla tecla)
{
    Error error;

    if (tecla == TECLA_ESC || tecla == (Tecla)'n' || tecla == (Tecla)'N') {
        app->modo = MODO_NORMAL;
        app_establecer_mensaje(app, "Operacion cancelada");
        return true;
    }
    if (tecla != (Tecla)'s' && tecla != (Tecla)'S') {
        return false;
    }

    if (app->confirmacion_accion == ACCION_SALIR) {
        app->modo = MODO_NORMAL;
        app->salir = true;
        return true;
    }

    error_limpiar(&error);
    if (app->confirmacion_accion == ACCION_LIBRO_BAJA) {
        if (catalogo_eliminar(&app->biblioteca, app->confirmacion_id, &error)) {
            app->cambios_pendientes = true;
            app_establecer_mensaje(app, "Libro eliminado");
        } else {
            app_establecer_mensaje(app, error.mensaje);
        }
    } else if (app->confirmacion_accion == ACCION_PERSONA_BAJA) {
        if (personas_eliminar(&app->biblioteca, app->confirmacion_id, &error)) {
            app->cambios_pendientes = true;
            app_establecer_mensaje(app, "Persona eliminada");
        } else {
            app_establecer_mensaje(app, error.mensaje);
        }
    }
    app->modo = MODO_NORMAL;
    ajustar_seleccion(app);
    return true;
}

static bool manejar_principal(App *app, Tecla tecla)
{
    Error error;

    app_establecer_mensaje(app, "");

    switch (tecla) {
    case TECLA_ARRIBA:
        app->seleccion = (app->seleccion + (size_t)TUI_MENU_ITEMS - 1) % (size_t)TUI_MENU_ITEMS;
        return true;
    case TECLA_ABAJO:
        app->seleccion = (app->seleccion + 1) % (size_t)TUI_MENU_ITEMS;
        return true;
    case TECLA_ENTER:
        switch (app->seleccion) {
        case 0:
            app->pantalla = PANTALLA_LIBROS;
            app->fila_seleccion = 0;
            app->busqueda[0] = '\0';
            app->modo = MODO_NORMAL;
            break;
        case 1:
            app->filtro_personas = FILTRO_PERSONAS_ESTUDIANTES;
            app->pantalla = PANTALLA_PERSONAS;
            app->fila_seleccion = 0;
            app->busqueda[0] = '\0';
            app->modo = MODO_NORMAL;
            break;
        case 2:
            app->filtro_personas = FILTRO_PERSONAS_EMPLEADOS;
            app->pantalla = PANTALLA_PERSONAS;
            app->fila_seleccion = 0;
            app->busqueda[0] = '\0';
            app->modo = MODO_NORMAL;
            break;
        case 3:
            app->pantalla = PANTALLA_PRESTAMOS;
            app->fila_seleccion = 0;
            app->modo = MODO_NORMAL;
            break;
        case 4:
        default:
            error_limpiar(&error);
            app_guardar(app, &error);
            break;
        }
        return true;
    default:
        return false;
    }
}

static bool manejar_libros(App *app, Tecla tecla)
{
    size_t total = contar_libros_visibles(app);

    ajustar_seleccion(app);
    app_establecer_mensaje(app, "");

    if (tecla == TECLA_ARRIBA) {
        if (total > 0) {
            app->fila_seleccion = (app->fila_seleccion + total - 1) % total;
        }
        return true;
    }
    if (tecla == TECLA_ABAJO) {
        if (total > 0) {
            app->fila_seleccion = (app->fila_seleccion + 1) % total;
        }
        return true;
    }
    if (tecla == (Tecla)'n' || tecla == (Tecla)'N') {
        abrir_alta_libro(app);
        return true;
    }
    if (tecla == (Tecla)'e' || tecla == (Tecla)'E') {
        abrir_edicion_libro(app);
        return true;
    }
    if (tecla == (Tecla)'x' || tecla == (Tecla)'X') {
        abrir_baja_libro(app);
        return true;
    }
    if (tecla == (Tecla)'b' || tecla == (Tecla)'B') {
        app->busqueda[0] = '\0';
        app->fila_seleccion = 0;
        app->modo = MODO_BUSQUEDA;
        return true;
    }
    return false;
}

static bool manejar_personas(App *app, Tecla tecla)
{
    size_t total = contar_personas_visibles(app);

    ajustar_seleccion(app);
    app_establecer_mensaje(app, "");

    if (tecla == TECLA_ARRIBA) {
        if (total > 0) {
            app->fila_seleccion = (app->fila_seleccion + total - 1) % total;
        }
        return true;
    }
    if (tecla == TECLA_ABAJO) {
        if (total > 0) {
            app->fila_seleccion = (app->fila_seleccion + 1) % total;
        }
        return true;
    }
    if (tecla == (Tecla)'n' || tecla == (Tecla)'N') {
        abrir_alta_persona(app);
        return true;
    }
    if (tecla == (Tecla)'e' || tecla == (Tecla)'E') {
        abrir_edicion_persona(app);
        return true;
    }
    if (tecla == (Tecla)'a' || tecla == (Tecla)'A') {
        const Persona *persona = persona_visible_en(app, app->fila_seleccion);
        Error error;

        if (persona == NULL) {
            app_establecer_mensaje(app, "No hay una persona seleccionada");
            return true;
        }
        error_limpiar(&error);
        {
            bool activar = !persona->activo;

            if (personas_modificar(&app->biblioteca, persona->id, persona->identificador, persona->nombre,
                                   activar, &error)) {
                app->cambios_pendientes = true;
                app_establecer_mensaje(app, activar ? "Persona activada" : "Persona desactivada");
            } else {
                app_establecer_mensaje(app, error.mensaje);
            }
        }
        return true;
    }
    if (tecla == (Tecla)'x' || tecla == (Tecla)'X') {
        abrir_baja_persona(app);
        return true;
    }
    if (tecla == (Tecla)'f' || tecla == (Tecla)'F') {
        app->filtro_personas = (FiltroPersonas)(((int)app->filtro_personas + 1) % 3);
        app->fila_seleccion = 0;
        return true;
    }
    if (tecla == (Tecla)'b' || tecla == (Tecla)'B') {
        app->busqueda[0] = '\0';
        app->fila_seleccion = 0;
        app->modo = MODO_BUSQUEDA;
        return true;
    }
    return false;
}

static bool manejar_prestamos(App *app, Tecla tecla)
{
    size_t total;

    ajustar_seleccion(app);
    app_establecer_mensaje(app, "");
    total = contar_prestamos_visibles(app);

    if (tecla == TECLA_ARRIBA) {
        if (total > 0) {
            app->fila_seleccion = (app->fila_seleccion + total - 1) % total;
        }
        return true;
    }
    if (tecla == TECLA_ABAJO) {
        if (total > 0) {
            app->fila_seleccion = (app->fila_seleccion + 1) % total;
        }
        return true;
    }
    if (tecla == (Tecla)'n' || tecla == (Tecla)'N') {
        abrir_nuevo_prestamo(app);
        return true;
    }
    if (tecla == (Tecla)'d' || tecla == (Tecla)'D') {
        abrir_devolucion(app);
        return true;
    }
    if (tecla == (Tecla)'t' || tecla == (Tecla)'T') {
        app->filtro_prestamos = FILTRO_PRESTAMOS_TODOS;
        app->fila_seleccion = 0;
        return true;
    }
    if (tecla == (Tecla)'a' || tecla == (Tecla)'A') {
        app->filtro_prestamos = FILTRO_PRESTAMOS_ACTIVOS;
        app->fila_seleccion = 0;
        return true;
    }
    if (tecla == (Tecla)'v' || tecla == (Tecla)'V') {
        app->filtro_prestamos = FILTRO_PRESTAMOS_VENCIDOS;
        app->fila_seleccion = 0;
        return true;
    }
    return false;
}

bool tui_manejar_tecla(App *app, Tecla tecla)
{
    if (app == NULL) {
        return false;
    }

    if (app->modo == MODO_FORMULARIO) {
        return manejar_formulario(app, tecla);
    }
    if (app->modo == MODO_CONFIRMACION) {
        return manejar_confirmacion(app, tecla);
    }
    if (app->modo == MODO_BUSQUEDA) {
        return manejar_busqueda(app, tecla);
    }

    if (tecla == (Tecla)'q' || tecla == (Tecla)'Q') {
        if (app->cambios_pendientes) {
            abrir_confirmacion(app, ACCION_SALIR, 0,
                               "Hay cambios sin guardar. Descartar y salir?");
        } else {
            app->salir = true;
        }
        return true;
    }
    if (tecla == (Tecla)'s' || tecla == (Tecla)'S') {
        Error error;

        error_limpiar(&error);
        app_guardar(app, &error);
        return true;
    }
    if (tecla == TECLA_ESC && app->pantalla != PANTALLA_PRINCIPAL) {
        app->pantalla = PANTALLA_PRINCIPAL;
        app->modo = MODO_NORMAL;
        return true;
    }

    switch (app->pantalla) {
    case PANTALLA_PRINCIPAL:
        return manejar_principal(app, tecla);
    case PANTALLA_LIBROS:
        return manejar_libros(app, tecla);
    case PANTALLA_PERSONAS:
        return manejar_personas(app, tecla);
    case PANTALLA_PRESTAMOS:
        return manejar_prestamos(app, tecla);
    case PANTALLA_NUEVO_PRESTAMO:
        app->pantalla = PANTALLA_PRESTAMOS;
        app->modo = MODO_NORMAL;
        return false;
    default:
        return false;
    }
}

static void tui_presentar(const TuiBuffer *buffer)
{
    int fila;

    fputs("\x1b[H", stdout);
    for (fila = 0; fila < TUI_FILAS; fila++) {
        fputs(buffer->lineas[fila], stdout);
        if (fila < TUI_FILAS - 1) {
            fputs("\r\n", stdout);
        }
    }
    fflush(stdout);
}

int tui_ejecutar(App *app, Error *error)
{
    Error local;
    int resultado = 0;

    if (error == NULL) {
        error = &local;
    }
    error_limpiar(error);
    if (app == NULL) {
        error_establecer(error, ERROR_ARGUMENTO, "La aplicacion no es valida");
        return 1;
    }

    if (!app_cargar(app, error)) {
        error_limpiar(error);
    }

    if (!plataforma_terminal_activar(error)) {
        return 1;
    }
    plataforma_cursor_visible(false);

    while (!app->salir) {
        TuiBuffer buffer;
        Tecla tecla = TECLA_NINGUNA;
        int columnas = TUI_COLUMNAS;
        int filas = TUI_FILAS;

        if (!plataforma_terminal_tamano(&columnas, &filas, error)) {
            columnas = TUI_COLUMNAS;
            filas = TUI_FILAS;
            error_limpiar(error);
        }
        tui_dibujar_con_tamano(app, &buffer, columnas, filas);
        tui_presentar(&buffer);

        if (!plataforma_leer_tecla(&tecla, error)) {
            resultado = 1;
            break;
        }
        tui_manejar_tecla(app, tecla);
    }

    plataforma_cursor_visible(true);
    plataforma_terminal_restaurar();
    return resultado;
}

void tui_fijar_fecha_hoy(const Fecha *fecha)
{
    plataforma_fijar_fecha_hoy(fecha);
}
