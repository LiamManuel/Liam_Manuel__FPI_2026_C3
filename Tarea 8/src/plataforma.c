#include "plataforma.h"

#include <errno.h>
#include <string.h>
#include <time.h>

#if defined(_WIN32)
#include <conio.h>
#include <direct.h>
#include <io.h>
#include <windows.h>
#else
#include <sys/ioctl.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <termios.h>
#include <unistd.h>
#endif

#define PLATAFORMA_RUTA_MAX 1024

static bool crear_directorio(const char *ruta, Error *error)
{
#if defined(_WIN32)
    if (_mkdir(ruta) == 0) {
        return true;
    }
#else
    if (mkdir(ruta, 0777) == 0) {
        return true;
    }
#endif
    if (errno == EEXIST) {
        return true;
    }
    return error_establecer(error, ERROR_ARCHIVO, "No fue posible crear el directorio de datos");
}

bool plataforma_crear_directorio_padre(const char *ruta_archivo, Error *error)
{
    char ruta[PLATAFORMA_RUTA_MAX];
    size_t longitud;
    size_t i;

    if (ruta_archivo == NULL) {
        return error_establecer(error, ERROR_ARGUMENTO, "La ruta del archivo no es valida");
    }
    longitud = strlen(ruta_archivo);
    if (longitud >= sizeof ruta) {
        return error_establecer(error, ERROR_ARCHIVO, "La ruta del archivo es demasiado larga");
    }
    memcpy(ruta, ruta_archivo, longitud + 1);

    for (i = 1; i < longitud; i++) {
        if (ruta[i] == '/' || ruta[i] == '\\') {
            char separador = ruta[i];

            ruta[i] = '\0';
            if (i > 0 && !(i == 2 && ruta[1] == ':') && !crear_directorio(ruta, error)) {
                return false;
            }
            ruta[i] = separador;
        }
    }
    return true;
}

bool plataforma_sincronizar(FILE *archivo, Error *error)
{
    if (archivo == NULL) {
        return error_establecer(error, ERROR_ARGUMENTO, "El archivo a sincronizar no es valido");
    }

#if defined(_WIN32)
    if (_commit(_fileno(archivo)) != 0) {
        return error_establecer(error, ERROR_ARCHIVO, "No fue posible sincronizar el archivo con el disco");
    }
#else
    if (fsync(fileno(archivo)) != 0) {
        return error_establecer(error, ERROR_ARCHIVO, "No fue posible sincronizar el archivo con el disco");
    }
#endif
    return true;
}

bool plataforma_reemplazar(const char *origen, const char *destino, Error *error)
{
    if (origen == NULL || destino == NULL) {
        return error_establecer(error, ERROR_ARGUMENTO, "Las rutas de reemplazo no son validas");
    }

#if defined(_WIN32)
    if (!MoveFileExA(origen, destino, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        return error_establecer(error, ERROR_ARCHIVO, "No fue posible reemplazar el archivo de datos");
    }
#else
    if (rename(origen, destino) != 0) {
        return error_establecer(error, ERROR_ARCHIVO, "No fue posible reemplazar el archivo de datos");
    }
#endif
    return true;
}

static bool terminal_activa;

#if defined(_WIN32)
static DWORD modo_salida_original;
#else
static struct termios termios_original;
#endif

bool plataforma_terminal_activar(Error *error)
{
#if defined(_WIN32)
    HANDLE salida = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD modo;

    if (salida == NULL || salida == INVALID_HANDLE_VALUE) {
        return error_establecer(error, ERROR_ARCHIVO, "La salida estandar no es una terminal valida");
    }
    if (!GetConsoleMode(salida, &modo)) {
        return error_establecer(error, ERROR_ARCHIVO, "No fue posible leer el modo de la terminal");
    }
    modo_salida_original = modo;
    if (!SetConsoleMode(salida, modo | ENABLE_VIRTUAL_TERMINAL_PROCESSING)) {
        return error_establecer(error, ERROR_ARCHIVO, "La terminal no soporta secuencias ANSI");
    }
#else
    struct termios actual;

    if (!isatty(STDIN_FILENO)) {
        return error_establecer(error, ERROR_ARCHIVO, "La entrada estandar no es una terminal");
    }
    if (tcgetattr(STDIN_FILENO, &actual) != 0) {
        return error_establecer(error, ERROR_ARCHIVO, "No fue posible leer el modo de la terminal");
    }
    termios_original = actual;
    actual.c_lflag &= (tcflag_t) ~(ICANON | ECHO);
    actual.c_iflag &= (tcflag_t) ~(IXON | ICRNL);
    actual.c_cc[VMIN] = 1;
    actual.c_cc[VTIME] = 0;
    if (tcsetattr(STDIN_FILENO, TCSANOW, &actual) != 0) {
        return error_establecer(error, ERROR_ARCHIVO, "No fue posible activar el modo crudo");
    }
#endif
    terminal_activa = true;
    return true;
}

void plataforma_terminal_restaurar(void)
{
    if (!terminal_activa) {
        return;
    }
#if defined(_WIN32)
    SetConsoleMode(GetStdHandle(STD_OUTPUT_HANDLE), modo_salida_original);
#else
    tcsetattr(STDIN_FILENO, TCSANOW, &termios_original);
#endif
    terminal_activa = false;
}

bool plataforma_terminal_tamano(int *columnas, int *filas, Error *error)
{
    if (columnas == NULL || filas == NULL) {
        return error_establecer(error, ERROR_ARGUMENTO, "Los tamanos de terminal no son validos");
    }

#if defined(_WIN32)
    {
        CONSOLE_SCREEN_BUFFER_INFO info;

        if (!GetConsoleScreenBufferInfo(GetStdHandle(STD_OUTPUT_HANDLE), &info)) {
            return error_establecer(error, ERROR_ARCHIVO, "No fue posible obtener el tamano de la terminal");
        }
        *columnas = (int)(info.srWindow.Right - info.srWindow.Left + 1);
        *filas = (int)(info.srWindow.Bottom - info.srWindow.Top + 1);
    }
#else
    {
        struct winsize tamano;

        if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &tamano) != 0) {
            return error_establecer(error, ERROR_ARCHIVO, "No fue posible obtener el tamano de la terminal");
        }
        *columnas = (int)tamano.ws_col;
        *filas = (int)tamano.ws_row;
    }
#endif
    return true;
}

bool plataforma_leer_tecla(Tecla *tecla, Error *error)
{
    if (tecla == NULL) {
        return error_establecer(error, ERROR_ARGUMENTO, "La tecla de salida no es valida");
    }

#if defined(_WIN32)
    {
        int caracter = _getch();

        if (caracter == 0 || caracter == 224) {
            int extendido = _getch();

            switch (extendido) {
            case 72:
                *tecla = TECLA_ARRIBA;
                break;
            case 80:
                *tecla = TECLA_ABAJO;
                break;
            case 75:
                *tecla = TECLA_IZQUIERDA;
                break;
            case 77:
                *tecla = TECLA_DERECHA;
                break;
            default:
                *tecla = TECLA_DESCONOCIDA;
                break;
            }
            return true;
        }
        switch (caracter) {
        case 13:
            *tecla = TECLA_ENTER;
            break;
        case 27:
            *tecla = TECLA_ESC;
            break;
        case 9:
            *tecla = TECLA_TAB;
            break;
        case 8:
            *tecla = TECLA_RETROCESO;
            break;
        default:
            *tecla = (caracter >= 32 && caracter < 256) ? (Tecla)caracter : TECLA_DESCONOCIDA;
            break;
        }
    }
#else
    {
        unsigned char caracter;

        if (read(STDIN_FILENO, &caracter, 1) != 1) {
            *tecla = TECLA_NINGUNA;
            return true;
        }
        if (caracter == 27) {
            struct termios actual;
            struct termios temporal;
            unsigned char secuencia[2];

            *tecla = TECLA_ESC;
            if (tcgetattr(STDIN_FILENO, &actual) != 0) {
                return true;
            }
            temporal = actual;
            temporal.c_cc[VMIN] = 0;
            temporal.c_cc[VTIME] = 1;
            tcsetattr(STDIN_FILENO, TCSANOW, &temporal);
            if (read(STDIN_FILENO, &secuencia[0], 1) == 1 &&
                (secuencia[0] == '[' || secuencia[0] == 'O') &&
                read(STDIN_FILENO, &secuencia[1], 1) == 1) {
                switch (secuencia[1]) {
                case 'A':
                    *tecla = TECLA_ARRIBA;
                    break;
                case 'B':
                    *tecla = TECLA_ABAJO;
                    break;
                case 'C':
                    *tecla = TECLA_DERECHA;
                    break;
                case 'D':
                    *tecla = TECLA_IZQUIERDA;
                    break;
                default:
                    break;
                }
            }
            tcsetattr(STDIN_FILENO, TCSANOW, &actual);
            return true;
        }
        switch (caracter) {
        case 10:
        case 13:
            *tecla = TECLA_ENTER;
            break;
        case 9:
            *tecla = TECLA_TAB;
            break;
        case 127:
        case 8:
            *tecla = TECLA_RETROCESO;
            break;
        default:
            *tecla = (caracter >= 32) ? (Tecla)caracter : TECLA_DESCONOCIDA;
            break;
        }
    }
#endif
    return true;
}

void plataforma_cursor_visible(bool visible)
{
    fputs(visible ? "\x1b[?25h" : "\x1b[?25l", stdout);
    fflush(stdout);
}

static Fecha fecha_fijada;
static bool fecha_esta_fijada;

bool plataforma_fecha_hoy(Fecha *salida)
{
    time_t ahora;
    struct tm *local;

    if (salida == NULL) {
        return false;
    }
    if (fecha_esta_fijada) {
        *salida = fecha_fijada;
        return true;
    }
    ahora = time(NULL);
    local = localtime(&ahora);
    if (local == NULL) {
        return false;
    }
    salida->anio = local->tm_year + 1900;
    salida->mes = local->tm_mon + 1;
    salida->dia = local->tm_mday;
    return true;
}

void plataforma_fijar_fecha_hoy(const Fecha *fecha)
{
    if (fecha == NULL) {
        fecha_esta_fijada = false;
        return;
    }
    fecha_fijada = *fecha;
    fecha_esta_fijada = true;
}

