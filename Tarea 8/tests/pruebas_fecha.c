#include "pruebas.h"

#include "biblioteca/fecha.h"

static Fecha crear_fecha(int anio, int mes, int dia)
{
    Fecha fecha;

    fecha.anio = anio;
    fecha.mes = mes;
    fecha.dia = dia;
    return fecha;
}

static void caso_parseo_valido(void)
{
    Fecha fecha;
    Error error;

    error_limpiar(&error);
    AFIRMAR(fecha_parsear("2026-02-28", &fecha, &error));
    AFIRMAR_IGUAL_INT(2026, fecha.anio);
    AFIRMAR_IGUAL_INT(2, fecha.mes);
    AFIRMAR_IGUAL_INT(28, fecha.dia);
    AFIRMAR_IGUAL_INT(ERROR_NINGUNO, error.codigo);
}

static void caso_formateo_valido(void)
{
    char texto[11];
    Error error;
    Fecha fecha = crear_fecha(2026, 2, 8);

    error_limpiar(&error);
    AFIRMAR(fecha_formatear(fecha, texto, sizeof texto, &error));
    AFIRMAR_TEXTO("2026-02-08", texto);

    fecha = crear_fecha(42, 1, 1);
    AFIRMAR(fecha_formatear(fecha, texto, sizeof texto, &error));
    AFIRMAR_TEXTO("0042-01-01", texto);
}

static void caso_formateo_con_buffer_pequeno(void)
{
    char texto[10];
    Error error;
    Fecha fecha = crear_fecha(2026, 1, 1);

    error_limpiar(&error);
    AFIRMAR(!fecha_formatear(fecha, texto, sizeof texto, &error));
    AFIRMAR_IGUAL_INT(ERROR_ARGUMENTO, error.codigo);

    error_limpiar(&error);
    AFIRMAR(!fecha_formatear(fecha, NULL, 11, &error));
    AFIRMAR_IGUAL_INT(ERROR_ARGUMENTO, error.codigo);
}

static void caso_fechas_invalidas(void)
{
    static const char *const entradas[] = {
        "2026-2-8", "08/02/2026", "2026-02-30", "2025-02-29", "2026-13-01", "2026-00-01",
        "2026-01-00", "2026-01-32", "0000-01-01", "2026-02-2a", "", "2026-02-28 "};
    size_t i;

    for (i = 0; i < sizeof entradas / sizeof entradas[0]; i++) {
        Fecha fecha;
        Error error;

        error_limpiar(&error);
        AFIRMAR(!fecha_parsear(entradas[i], &fecha, &error));
        AFIRMAR_IGUAL_INT(ERROR_FECHA_INVALIDA, error.codigo);
    }
}

static void caso_anios_bisiestos(void)
{
    Fecha fecha;
    Error error;

    AFIRMAR(fecha_es_bisiesto(2024));
    AFIRMAR(fecha_es_bisiesto(2000));
    AFIRMAR(!fecha_es_bisiesto(1900));
    AFIRMAR(!fecha_es_bisiesto(2025));

    error_limpiar(&error);
    AFIRMAR(fecha_parsear("2024-02-29", &fecha, &error));
    error_limpiar(&error);
    AFIRMAR(fecha_parsear("2000-02-29", &fecha, &error));
    error_limpiar(&error);
    AFIRMAR(!fecha_parsear("1900-02-29", &fecha, &error));
    error_limpiar(&error);
    AFIRMAR(!fecha_parsear("2025-02-29", &fecha, &error));
}

static void caso_dias_por_mes(void)
{
    AFIRMAR_IGUAL_INT(31, fecha_dias_en_mes(2026, 1));
    AFIRMAR_IGUAL_INT(29, fecha_dias_en_mes(2024, 2));
    AFIRMAR_IGUAL_INT(28, fecha_dias_en_mes(2025, 2));
    AFIRMAR_IGUAL_INT(30, fecha_dias_en_mes(2026, 4));
    AFIRMAR_IGUAL_INT(31, fecha_dias_en_mes(2026, 12));
    AFIRMAR_IGUAL_INT(0, fecha_dias_en_mes(2026, 0));
    AFIRMAR_IGUAL_INT(0, fecha_dias_en_mes(2026, 13));
}

static void caso_comparacion(void)
{
    Fecha anterior = crear_fecha(2026, 1, 31);
    Fecha igual = crear_fecha(2026, 1, 31);
    Fecha posterior = crear_fecha(2026, 2, 1);

    AFIRMAR(fecha_comparar(anterior, igual) == 0);
    AFIRMAR(fecha_comparar(anterior, posterior) < 0);
    AFIRMAR(fecha_comparar(posterior, anterior) > 0);
    AFIRMAR(fecha_comparar(crear_fecha(2025, 12, 31), crear_fecha(2026, 1, 1)) < 0);
    AFIRMAR(fecha_igual(anterior, igual));
    AFIRMAR(!fecha_igual(anterior, posterior));
}

static void caso_fecha_valida(void)
{
    AFIRMAR(fecha_valida(crear_fecha(2026, 2, 28)));
    AFIRMAR(fecha_valida(crear_fecha(2024, 2, 29)));
    AFIRMAR(!fecha_valida(crear_fecha(2025, 2, 29)));
    AFIRMAR(!fecha_valida(crear_fecha(0, 1, 1)));
    AFIRMAR(!fecha_valida(crear_fecha(2026, 0, 1)));
    AFIRMAR(!fecha_valida(crear_fecha(2026, 1, 0)));
}

static void caso_argumentos_invalidos(void)
{
    Fecha fecha;
    Error error;

    error_limpiar(&error);
    AFIRMAR(!fecha_parsear(NULL, &fecha, &error));
    AFIRMAR_IGUAL_INT(ERROR_ARGUMENTO, error.codigo);

    error_limpiar(&error);
    AFIRMAR(!fecha_parsear("2026-01-01", NULL, &error));
    AFIRMAR_IGUAL_INT(ERROR_ARGUMENTO, error.codigo);
}

void pruebas_fecha_ejecutar(void)
{
    pruebas_ejecutar("fecha: parseo valido", caso_parseo_valido);
    pruebas_ejecutar("fecha: formateo valido", caso_formateo_valido);
    pruebas_ejecutar("fecha: buffer pequeno", caso_formateo_con_buffer_pequeno);
    pruebas_ejecutar("fecha: fechas invalidas", caso_fechas_invalidas);
    pruebas_ejecutar("fecha: anios bisiestos", caso_anios_bisiestos);
    pruebas_ejecutar("fecha: dias por mes", caso_dias_por_mes);
    pruebas_ejecutar("fecha: comparacion", caso_comparacion);
    pruebas_ejecutar("fecha: validez de campos", caso_fecha_valida);
    pruebas_ejecutar("fecha: argumentos invalidos", caso_argumentos_invalidos);
}
