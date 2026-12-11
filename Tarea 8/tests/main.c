#include "pruebas.h"

void pruebas_comun_ejecutar(void);
void pruebas_fecha_ejecutar(void);
void pruebas_modelo_ejecutar(void);
void pruebas_biblioteca_ejecutar(void);
void pruebas_catalogo_ejecutar(void);
void pruebas_personas_ejecutar(void);
void pruebas_prestamos_ejecutar(void);
void pruebas_persistencia_ejecutar(void);
void pruebas_tui_ejecutar(void);

static void prueba_trivial(void)
{
    AFIRMAR(1 + 1 == 2);
}

int main(void)
{
    pruebas_ejecutar("trivial", prueba_trivial);
    pruebas_comun_ejecutar();
    pruebas_fecha_ejecutar();
    pruebas_modelo_ejecutar();
    pruebas_biblioteca_ejecutar();
    pruebas_catalogo_ejecutar();
    pruebas_personas_ejecutar();
    pruebas_prestamos_ejecutar();
    pruebas_persistencia_ejecutar();
    pruebas_tui_ejecutar();
    return pruebas_resumen();
}
