#include "pruebas.h"

#include <stdio.h>

static int total_pruebas;
static int total_fallos;
static int fallos_actuales;

void pruebas_fallo(const char *archivo, int linea, const char *expresion)
{
    fallos_actuales++;
    printf("  FALLO %s:%d: %s\n", archivo, linea, expresion);
}

void pruebas_fallo_int(const char *archivo, int linea, const char *expresion, long esperado, long obtenido)
{
    fallos_actuales++;
    printf("  FALLO %s:%d: %s (esperado %ld, obtenido %ld)\n", archivo, linea, expresion, esperado,
           obtenido);
}

void pruebas_fallo_texto(const char *archivo, int linea, const char *expresion, const char *esperado,
                         const char *obtenido)
{
    fallos_actuales++;
    printf("  FALLO %s:%d: %s (esperado \"%s\", obtenido \"%s\")\n", archivo, linea, expresion,
           esperado == NULL ? "(nulo)" : esperado, obtenido == NULL ? "(nulo)" : obtenido);
}

void pruebas_ejecutar(const char *nombre, PruebaFn prueba)
{
    if (prueba == NULL) {
        return;
    }

    fallos_actuales = 0;
    total_pruebas++;
    prueba();

    if (fallos_actuales == 0) {
        printf("OK %s\n", nombre);
    } else {
        printf("FALLO %s\n", nombre);
        total_fallos += fallos_actuales;
    }
}

int pruebas_resumen(void)
{
    printf("\n%d pruebas ejecutadas, %d fallos\n", total_pruebas, total_fallos);
    return total_fallos == 0 ? 0 : 1;
}
