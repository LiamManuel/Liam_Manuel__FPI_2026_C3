#include "pruebas.h"

#include "biblioteca/comun.h"

static void caso_copia_texto(void)
{
    char destino[8];
    Error error;

    error_limpiar(&error);
    AFIRMAR(texto_copiar(destino, sizeof destino, "hola", &error));
    AFIRMAR_TEXTO("hola", destino);
    AFIRMAR_IGUAL_INT(ERROR_NINGUNO, error.codigo);
}

static void caso_copia_demasiado_larga(void)
{
    char destino[4] = "abc";
    Error error;

    error_limpiar(&error);
    AFIRMAR(!texto_copiar(destino, sizeof destino, "abcd", &error));
    AFIRMAR_IGUAL_INT(ERROR_TEXTO_LARGO, error.codigo);
    AFIRMAR_TEXTO("abc", destino);
}

static void caso_destino_invalido(void)
{
    Error error;

    error_limpiar(&error);
    AFIRMAR(!texto_copiar(NULL, 8, "hola", &error));
    AFIRMAR_IGUAL_INT(ERROR_ARGUMENTO, error.codigo);

    error_limpiar(&error);
    AFIRMAR(!texto_copiar(NULL, 0, "hola", &error));
    AFIRMAR_IGUAL_INT(ERROR_ARGUMENTO, error.codigo);

    error_limpiar(&error);
    AFIRMAR(!texto_copiar((char[1]){0}, 1, NULL, &error));
    AFIRMAR_IGUAL_INT(ERROR_ARGUMENTO, error.codigo);
}

static void caso_validar_texto(void)
{
    Error error;

    error_limpiar(&error);
    AFIRMAR(!texto_validar(NULL, 10, &error));
    AFIRMAR_IGUAL_INT(ERROR_TEXTO_VACIO, error.codigo);

    error_limpiar(&error);
    AFIRMAR(!texto_validar("", 10, &error));
    AFIRMAR_IGUAL_INT(ERROR_TEXTO_VACIO, error.codigo);

    error_limpiar(&error);
    AFIRMAR(!texto_validar("12345", 4, &error));
    AFIRMAR_IGUAL_INT(ERROR_TEXTO_LARGO, error.codigo);

    error_limpiar(&error);
    AFIRMAR(texto_validar("1234", 4, &error));
    AFIRMAR_IGUAL_INT(ERROR_NINGUNO, error.codigo);
}

static void caso_error_establecer(void)
{
    Error error;

    error_limpiar(&error);
    AFIRMAR(!error_establecer(&error, ERROR_ARCHIVO, "No se pudo abrir el archivo"));
    AFIRMAR_IGUAL_INT(ERROR_ARCHIVO, error.codigo);
    AFIRMAR_TEXTO("No se pudo abrir el archivo", error.mensaje);

    error_limpiar(&error);
    AFIRMAR(!error_establecer(&error, ERROR_MEMORIA, NULL));
    AFIRMAR_IGUAL_INT(ERROR_MEMORIA, error.codigo);
    AFIRMAR_TEXTO("memoria insuficiente", error.mensaje);
}

static void caso_nombre_error_y_igualdad(void)
{
    AFIRMAR_TEXTO("ISBN duplicado", error_codigo_nombre(ERROR_ISBN_DUPLICADO));
    AFIRMAR_TEXTO("error desconocido", error_codigo_nombre((CodigoError)999));
    AFIRMAR(texto_igual("libro", "libro"));
    AFIRMAR(!texto_igual("libro", "Libro"));
    AFIRMAR(texto_igual(NULL, NULL));
    AFIRMAR(!texto_igual("libro", NULL));
}

void pruebas_comun_ejecutar(void)
{
    pruebas_ejecutar("comun: copia de texto", caso_copia_texto);
    pruebas_ejecutar("comun: copia demasiado larga", caso_copia_demasiado_larga);
    pruebas_ejecutar("comun: destino invalido", caso_destino_invalido);
    pruebas_ejecutar("comun: validacion de texto", caso_validar_texto);
    pruebas_ejecutar("comun: establecer error", caso_error_establecer);
    pruebas_ejecutar("comun: nombre de error e igualdad", caso_nombre_error_y_igualdad);
}
