#include "biblioteca/comun.h"

#include <string.h>

void error_limpiar(Error *error)
{
    if (error == NULL) {
        return;
    }
    error->codigo = ERROR_NINGUNO;
    error->mensaje[0] = '\0';
}

bool error_establecer(Error *error, CodigoError codigo, const char *mensaje)
{
    const char *texto;

    if (error == NULL) {
        return false;
    }

    error->codigo = codigo;
    texto = (mensaje != NULL && mensaje[0] != '\0') ? mensaje : error_codigo_nombre(codigo);

    {
        size_t longitud = strlen(texto);
        if (longitud >= sizeof(error->mensaje)) {
            longitud = sizeof(error->mensaje) - 1;
        }
        memcpy(error->mensaje, texto, longitud);
        error->mensaje[longitud] = '\0';
    }

    return false;
}

const char *error_codigo_nombre(CodigoError codigo)
{
    switch (codigo) {
    case ERROR_NINGUNO:
        return "sin error";
    case ERROR_MEMORIA:
        return "memoria insuficiente";
    case ERROR_ARGUMENTO:
        return "argumento invalido";
    case ERROR_TEXTO_VACIO:
        return "texto obligatorio";
    case ERROR_TEXTO_LARGO:
        return "texto demasiado largo";
    case ERROR_ID_INVALIDO:
        return "identificador invalido";
    case ERROR_NO_ENCONTRADO:
        return "registro no encontrado";
    case ERROR_ISBN_DUPLICADO:
        return "ISBN duplicado";
    case ERROR_IDENTIFICADOR_DUPLICADO:
        return "identificador duplicado";
    case ERROR_CANTIDAD_INVALIDA:
        return "cantidad invalida";
    case ERROR_SIN_DISPONIBILIDAD:
        return "sin disponibilidad";
    case ERROR_PERSONA_INACTIVA:
        return "persona inactiva";
    case ERROR_FECHA_INVALIDA:
        return "fecha invalida";
    case ERROR_VENCIMIENTO_INVALIDO:
        return "vencimiento invalido";
    case ERROR_PRESTAMO_YA_DEVUELTO:
        return "prestamo ya devuelto";
    case ERROR_CON_REFERENCIAS:
        return "registro con referencias";
    case ERROR_INTEGRIDAD:
        return "error de integridad";
    case ERROR_ARCHIVO:
        return "error de archivo";
    case ERROR_JSON:
        return "error de JSON";
    default:
        return "error desconocido";
    }
}

bool texto_copiar(char *destino, size_t capacidad, const char *origen, Error *error)
{
    size_t longitud;

    if (destino == NULL || capacidad == 0) {
        return error_establecer(error, ERROR_ARGUMENTO, "El destino de texto no es valido");
    }
    if (origen == NULL) {
        return error_establecer(error, ERROR_ARGUMENTO, "El texto de origen no es valido");
    }

    longitud = strlen(origen);
    if (longitud >= capacidad) {
        return error_establecer(error, ERROR_TEXTO_LARGO, "El texto excede la longitud permitida");
    }

    memcpy(destino, origen, longitud + 1);
    return true;
}

bool texto_validar(const char *texto, size_t maximo, Error *error)
{
    if (texto == NULL || texto[0] == '\0') {
        return error_establecer(error, ERROR_TEXTO_VACIO, "El texto es obligatorio");
    }
    if (strlen(texto) > maximo) {
        return error_establecer(error, ERROR_TEXTO_LARGO, "El texto excede la longitud permitida");
    }
    return true;
}

bool texto_igual(const char *a, const char *b)
{
    if (a == b) {
        return true;
    }
    if (a == NULL || b == NULL) {
        return false;
    }
    return strcmp(a, b) == 0;
}
