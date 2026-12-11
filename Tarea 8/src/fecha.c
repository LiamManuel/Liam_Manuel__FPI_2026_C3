#include "biblioteca/fecha.h"

#include <string.h>

#define FECHA_TEXTO_LARGO 10
#define FECHA_TEXTO_CAPACIDAD 11

static bool es_digito(char caracter)
{
    return caracter >= '0' && caracter <= '9';
}

static int valor_digito(char caracter)
{
    return (int)(caracter - '0');
}

bool fecha_es_bisiesto(int anio)
{
    return (anio % 4 == 0 && anio % 100 != 0) || (anio % 400 == 0);
}

int fecha_dias_en_mes(int anio, int mes)
{
    static const int dias_por_mes[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};

    if (mes < 1 || mes > 12) {
        return 0;
    }
    if (mes == 2 && fecha_es_bisiesto(anio)) {
        return 29;
    }
    return dias_por_mes[mes - 1];
}

bool fecha_valida(Fecha fecha)
{
    if (fecha.anio < 1 || fecha.anio > 9999) {
        return false;
    }
    if (fecha.mes < 1 || fecha.mes > 12) {
        return false;
    }
    if (fecha.dia < 1 || fecha.dia > fecha_dias_en_mes(fecha.anio, fecha.mes)) {
        return false;
    }
    return true;
}

bool fecha_parsear(const char *texto, Fecha *salida, Error *error)
{
    Fecha fecha;

    if (texto == NULL || salida == NULL) {
        return error_establecer(error, ERROR_ARGUMENTO, "La fecha de entrada no es valida");
    }
    if (strlen(texto) != FECHA_TEXTO_LARGO) {
        return error_establecer(error, ERROR_FECHA_INVALIDA, "La fecha debe usar el formato YYYY-MM-DD");
    }
    if (texto[4] != '-' || texto[7] != '-') {
        return error_establecer(error, ERROR_FECHA_INVALIDA, "La fecha debe usar el formato YYYY-MM-DD");
    }
    if (!es_digito(texto[0]) || !es_digito(texto[1]) || !es_digito(texto[2]) ||
        !es_digito(texto[3]) || !es_digito(texto[5]) || !es_digito(texto[6]) ||
        !es_digito(texto[8]) || !es_digito(texto[9])) {
        return error_establecer(error, ERROR_FECHA_INVALIDA, "La fecha contiene caracteres no numericos");
    }

    fecha.anio = valor_digito(texto[0]) * 1000 + valor_digito(texto[1]) * 100 +
                 valor_digito(texto[2]) * 10 + valor_digito(texto[3]);
    fecha.mes = valor_digito(texto[5]) * 10 + valor_digito(texto[6]);
    fecha.dia = valor_digito(texto[8]) * 10 + valor_digito(texto[9]);

    if (!fecha_valida(fecha)) {
        return error_establecer(error, ERROR_FECHA_INVALIDA, "La fecha no existe en el calendario");
    }

    *salida = fecha;
    return true;
}

bool fecha_formatear(Fecha fecha, char *destino, size_t capacidad, Error *error)
{
    if (destino == NULL || capacidad < FECHA_TEXTO_CAPACIDAD) {
        return error_establecer(error, ERROR_ARGUMENTO, "El destino de la fecha es demasiado pequeno");
    }
    if (!fecha_valida(fecha)) {
        return error_establecer(error, ERROR_FECHA_INVALIDA, "La fecha no existe en el calendario");
    }

    destino[0] = (char)('0' + (fecha.anio / 1000) % 10);
    destino[1] = (char)('0' + (fecha.anio / 100) % 10);
    destino[2] = (char)('0' + (fecha.anio / 10) % 10);
    destino[3] = (char)('0' + fecha.anio % 10);
    destino[4] = '-';
    destino[5] = (char)('0' + (fecha.mes / 10) % 10);
    destino[6] = (char)('0' + fecha.mes % 10);
    destino[7] = '-';
    destino[8] = (char)('0' + (fecha.dia / 10) % 10);
    destino[9] = (char)('0' + fecha.dia % 10);
    destino[10] = '\0';

    return true;
}

int fecha_comparar(Fecha a, Fecha b)
{
    if (a.anio != b.anio) {
        return a.anio < b.anio ? -1 : 1;
    }
    if (a.mes != b.mes) {
        return a.mes < b.mes ? -1 : 1;
    }
    if (a.dia != b.dia) {
        return a.dia < b.dia ? -1 : 1;
    }
    return 0;
}

bool fecha_igual(Fecha a, Fecha b)
{
    return fecha_comparar(a, b) == 0;
}
