#include <stdio.h>

#include "biblioteca/comun.h"
#include "biblioteca/tui.h"

int main(void)
{
    App app;
    Error error;
    int resultado;

    error_limpiar(&error);
    app_inicializar(&app);
    resultado = tui_ejecutar(&app, &error);
    if (resultado != 0 && error.mensaje[0] != '\0') {
        fprintf(stderr, "%s\n", error.mensaje);
    }
    app_destruir(&app);
    return resultado == 0 ? 0 : 1;
}
