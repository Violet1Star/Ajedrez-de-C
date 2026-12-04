#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <ctype.h>

#ifdef _WIN32
    #include <conio.h>
    #include <windows.h>
    #ifndef ENABLE_VIRTUAL_TERMINAL_PROCESSING
        #define ENABLE_VIRTUAL_TERMINAL_PROCESSING 0x0004
    #endif
#else
    #include <termios.h>
    #include <unistd.h>
    #include <sys/select.h>
    #include <sys/ioctl.h>
#endif

// Constantes en lugar de enum
#define VACIO   0
#define PEON    1
#define TORRE   2
#define CABALLO 3
#define ALFIL   4
#define DAMA    5
#define REY     6
#define BLANCO  1
#define NEGRO  -1

static const char* nombres_temas[] = {"Clasico", "Azul", "Verde", "Rojo", "Morado"};
static const int colores_temas[][2] = {
    {47, 100},
    {106, 44},
    {102, 42},
    {101, 41},
    {105, 45}
};
static int tema_tablero = 0;

enum {
    TECLA_ARRIBA = 256,
    TECLA_ABAJO,
    TECLA_IZQUIERDA,
    TECLA_DERECHA,
    TECLA_ENTER,
    TECLA_ESCAPE
};

static void preparar_consola(void) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);

    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    if (hOut != INVALID_HANDLE_VALUE) {
        DWORD dwMode = 0;
        if (GetConsoleMode(hOut, &dwMode)) {
            dwMode |= ENABLE_VIRTUAL_TERMINAL_PROCESSING;
            SetConsoleMode(hOut, dwMode);
        }
    }
#endif
}

static void mover_cursor_arriba(void) {
#ifdef _WIN32
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    if (hOut != INVALID_HANDLE_VALUE) {
        COORD homeCoords = {0, 0};
        SetConsoleCursorPosition(hOut, homeCoords);
        return;
    }
#endif
    printf("\033[H");
}

static void limpiar_pantalla(void) {
#ifdef _WIN32
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    if (hOut != INVALID_HANDLE_VALUE) {
        CONSOLE_SCREEN_BUFFER_INFO csbi;
        DWORD count = 0;
        COORD homeCoords = {0, 0};

        if (GetConsoleScreenBufferInfo(hOut, &csbi)) {
            DWORD cellCount = (DWORD)csbi.dwSize.X * (DWORD)csbi.dwSize.Y;

            FillConsoleOutputCharacterW(hOut, L' ', cellCount, homeCoords, &count);
            FillConsoleOutputAttribute(hOut, csbi.wAttributes, cellCount, homeCoords, &count);
            SetConsoleCursorPosition(hOut, homeCoords);
            fflush(stdout);
            return;
        }
    }
#endif
    printf("\033[2J\033[H");
    fflush(stdout);
}

void opcion1a(){
    printf("\033[0m\t\t   +-------------------------+   \033[K\n");
    printf("\t\t   | 1.    JUGAR AJEDREZ     |   \033[K\n");
    printf("\t\t   +-------------------------+   \033[K\n");
}

void opcion1b(){
    printf("\t\t   \033[100m+-------------------------+\033[0m   \033[K\n");
    printf("\t\t   \033[100m| 1.    JUGAR AJEDREZ     |\033[0m   \033[K\n");
    printf("\t\t   \033[100m+-------------------------+\033[0m   \033[K\n");
}

void opcion2a(){
    printf("\033[0m\t\t   +-------------------------+   \033[K\n");
    printf("\t\t   | 2.    CONFIGURACION     |   \033[K\n");
    printf("\t\t   +-------------------------+   \033[K\n");
}

void opcion2b(){
    printf("\t\t   \033[100m+-------------------------+\033[0m   \033[K\n");
    printf("\t\t   \033[100m| 2.    CONFIGURACION     |\033[0m   \033[K\n");
    printf("\t\t   \033[100m+-------------------------+\033[0m   \033[K\n");
}

void opcion3a(){
    printf("\033[0m\t\t   +-------------------------+   \033[K\n");
    printf("\t\t   | 3.        SALIR         |   \033[K\n");
    printf("\t\t   +-------------------------+   \033[K\n");
}

void opcion3b(){
    printf("\t\t   \033[100m+-------------------------+\033[0m   \033[K\n");
    printf("\t\t   \033[100m| 3.        SALIR         |\033[0m   \033[K\n");
    printf("\t\t   \033[100m+-------------------------+\033[0m   \033[K\n");
}

void caso1(){
    opcion1b();
    opcion2a();
    opcion3a();
}

void caso2(){
    opcion1a();
    opcion2b();
    opcion3a();
}

void caso3(){
    opcion1a();
    opcion2a();
    opcion3b();
}

void mostrar_menu(int sel) {
    mover_cursor_arriba();
    printf("\033[0m\n\n\t\t         \033[100m MENU PRINCIPAL \033[0m\033[K\n\n\033[K");
    printf("\t\t   Use las teclas 'w' y 's'\033[K\n\t\t   para moverse por el menu\033[K\n\t\t   Pulse 'q' para salir\033[K\n\n\033[K");
    printf("\t\t   Pulse Enter para seleccionar.\033[K\n\n\033[K");

    if (sel == 1) {
        caso1();
    } else if (sel == 2) {
        caso2();
    } else {
        caso3();
    }
    printf("\033[0m\033[J");
    fflush(stdout);
}

int leer_tecla(void) {
#ifdef _WIN32
    int ch = _getch();
    if (ch == 0 || ch == 224) {
        int ext = _getch();
        switch (ext) {
            case 72: return TECLA_ARRIBA;
            case 80: return TECLA_ABAJO;
            case 75: return TECLA_IZQUIERDA;
            case 77: return TECLA_DERECHA;
            default: return -1;
        }
    }
    if (ch == '\r' || ch == '\n') return TECLA_ENTER;
    if (ch == 27) return TECLA_ESCAPE;
    return ch;
#else
    struct termios modo_original;
    struct termios modo_sin_buffer;
    if (tcgetattr(STDIN_FILENO, &modo_original) == -1) return -1;

    modo_sin_buffer = modo_original;
    modo_sin_buffer.c_lflag &= (tcflag_t)~(ICANON | ECHO | ISIG);
    modo_sin_buffer.c_cc[VMIN] = 1;
    modo_sin_buffer.c_cc[VTIME] = 0;
    if (tcsetattr(STDIN_FILENO, TCSANOW, &modo_sin_buffer) == -1) return -1;

    unsigned char caracter;
    int tecla = -1;
    if (read(STDIN_FILENO, &caracter, 1) == 1) {
        tecla = caracter;
        if (caracter == '\n' || caracter == '\r') {
            tecla = TECLA_ENTER;
        } else if (caracter == 27) {
            fd_set entradas;
            FD_ZERO(&entradas);
            FD_SET(STDIN_FILENO, &entradas);
            struct timeval espera = {0, 100000};

            if (select(STDIN_FILENO + 1, &entradas, NULL, NULL, &espera) > 0 &&
                read(STDIN_FILENO, &caracter, 1) == 1 &&
                (caracter == '[' || caracter == 'O') &&
                read(STDIN_FILENO, &caracter, 1) == 1) {
                switch (caracter) {
                    case 'A': tecla = TECLA_ARRIBA; break;
                    case 'B': tecla = TECLA_ABAJO; break;
                    case 'C': tecla = TECLA_DERECHA; break;
                    case 'D': tecla = TECLA_IZQUIERDA; break;
                    default: tecla = TECLA_ESCAPE; break;
                }
            } else {
                tecla = TECLA_ESCAPE;
            }
        }
    }

    if (tcsetattr(STDIN_FILENO, TCSANOW, &modo_original) == -1) return -1;
    return tecla;
#endif
}

char seleccion(void) {
    int tecla = leer_tecla();
    if (tecla == TECLA_ENTER) return '\n';
    if (tecla < 0 || tecla > 255) return 0;
    return (char)tecla;
}

/*----------------------------------------*/

void inicializar_tablero(int* piezas, int* colores, int* movido, int* turno) {
    *turno = BLANCO;

    for (int i = 0; i < 64; i++) {
        *(piezas + i) = VACIO;
        *(colores + i) = 0;
        *(movido + i) = 0;
    }

    int fila_mayor[8] = {TORRE, CABALLO, ALFIL, DAMA, REY, ALFIL, CABALLO, TORRE};

    for (int c = 0; c < 8; c++) {
        int idx_n_mayor = 0 * 8 + c;
        *(piezas + idx_n_mayor) = fila_mayor[c];
        *(colores + idx_n_mayor) = NEGRO;

        int idx_n_peon = 1 * 8 + c;
        *(piezas + idx_n_peon) = PEON;
        *(colores + idx_n_peon) = NEGRO;

        int idx_b_peon = 6 * 8 + c;
        *(piezas + idx_b_peon) = PEON;
        *(colores + idx_b_peon) = BLANCO;

        int idx_b_mayor = 7 * 8 + c;
        *(piezas + idx_b_mayor) = fila_mayor[c];
        *(colores + idx_b_mayor) = BLANCO;
    }
}

const char* obtener_simbolo(const int* tipo_ptr) {
    if (*tipo_ptr == VACIO) return " ";

    switch (*tipo_ptr) {
        case PEON:    return "♟";
        case TORRE:   return "♜";
        case CABALLO: return "♞";
        case ALFIL:   return "♝";
        case DAMA:    return "♛";
        case REY:     return "♚";
        default:      return "  ";
    }
}

bool es_tecla_salida(int tecla) {
    return tecla == 'e' || tecla == 'E';
}

static int ancho_terminal(void) {
#ifdef _WIN32
    CONSOLE_SCREEN_BUFFER_INFO csbi;
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    if (hOut == INVALID_HANDLE_VALUE || !GetConsoleScreenBufferInfo(hOut, &csbi)) {
        return 80;
    }
    return (int)(csbi.srWindow.Right - csbi.srWindow.Left + 1);
#else
    struct winsize tamano_terminal;
    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &tamano_terminal) == -1) {
        return 0;
    }
    return tamano_terminal.ws_col;
#endif
}

static int margen_tablero(void) {
    const int ancho_tablero = 27;
    int columnas = ancho_terminal();

    if (columnas <= ancho_tablero) {
        return 0;
    }

    return (columnas - ancho_tablero) / 2;
}

static void imprimir_centrado(const char* texto) {
    int ancho_texto = 0;
    int columnas = ancho_terminal();

    for (const unsigned char* caracter = (const unsigned char*)texto;
         *caracter != '\0'; caracter++) {
        if ((*caracter & 0xC0) != 0x80) {
            ancho_texto++;
        }
    }

    int margen = columnas > ancho_texto ? (columnas - ancho_texto) / 2 : 0;
    printf("%*s%s\033[K\n", margen, "", texto);
}

void imprimir_tablero(const int* piezas, const int* colores,
                      int cursor_f, int cursor_c, int origen_f, int origen_c) {
    int margen = margen_tablero();

    mover_cursor_arriba();
    printf("\n\n\n\n\033[K");
    printf("%*s   a  b  c  d  e  f  g  h\033[K\n", margen, "");

    for (int f = 0; f < 8; f++) {
        printf("%*s", margen, "");
        printf(" %d ", 8 - f);
        for (int c = 0; c < 8; c++) {
            int pos = f * 8 + c;
            const int* p_tipo = piezas + pos;
            const int* p_color = colores + pos;
            int color_fondo = colores_temas[tema_tablero][(f + c) % 2];
            int color_texto = (f + c) % 2 == 0 ? 30 : 97;
            if (*p_color == BLANCO) {
                color_texto = 97;
            } else if (*p_color == NEGRO) {
                color_texto = 30;
            }

            printf("\033[%d;%dm", color_texto, color_fondo);
            if (f == origen_f && c == origen_c) {
                printf("\033[46m");
            } else if (f == cursor_f && c == cursor_c) {
                printf("\033[43m");
            }
            printf(" %s \033[0m", obtener_simbolo(p_tipo));
        }
        printf(" %d\033[K\n", 8 - f);
    }

    printf("%*s   a  b  c  d  e  f  g  h\033[K\n\n\033[K", margen, "");
}

static int elegir_pieza_promocion(void) {
    while (true) {
        imprimir_centrado("Promocion: Reina (R), Torre (T), Alfil (A) o Caballo (C)");
        fflush(stdout);
        int tecla = leer_tecla();

        if (tecla < 0) {
            return -1;
        }

        switch (tecla) {
            case 'r':
            case 'R':
                return DAMA;
            case 't':
            case 'T':
                return TORRE;
            case 'a':
            case 'A':
                return ALFIL;
            case 'c':
            case 'C':
                return CABALLO;
            default:
                imprimir_centrado("Letra no valida. Elige R, T, A o C.");
                break;
        }
    }
}

bool dentro_de_rango(int f1, int c1, int f2, int c2) {
    if (f1 < 0 || f1 > 7 || c1 < 0 || c1 > 7) return false;
    if (f2 < 0 || f2 > 7 || c2 < 0 || c2 > 7) return false;
    if (f1 == f2 && c1 == c2) return false;
    return true;
}

bool camino_libre(const int* piezas, int f1, int c1, int f2, int c2) {
    int paso_f = (f2 > f1) ? 1 : ((f2 < f1) ? -1 : 0);
    int paso_c = (c2 > c1) ? 1 : ((c2 < c1) ? -1 : 0);

    int f = f1 + paso_f;
    int c = c1 + paso_c;

    while (f != f2 || c != c2) {
        if (*(piezas + (f * 8 + c)) != VACIO) {
            return false;
        }
        f += paso_f;
        c += paso_c;
    }
    return true;
}

bool movimiento_posible(const int* piezas, const int* colores, const int* movido,
                        int f1, int c1, int f2, int c2) {
    if (!dentro_de_rango(f1, c1, f2, c2)) return false;

    int idx1 = f1 * 8 + c1;
    int idx2 = f2 * 8 + c2;

    int tipo = *(piezas + idx1);
    int color = *(colores + idx1);
    int tipo_dest = *(piezas + idx2);
    int color_dest = *(colores + idx2);
    int ya_movio = *(movido + idx1);

    if (tipo == VACIO) return false;
    if (tipo_dest != VACIO && color_dest == color) return false;

    int df = f2 - f1;
    int dc = c2 - c1;
    int abs_df = abs(df);
    int abs_dc = abs(dc);

    if (tipo == PEON) {
        int dir = (color == BLANCO) ? -1 : 1;
        bool avance_uno = (dc == 0 && df == dir && tipo_dest == VACIO);
        bool paso_intermedio_vacio = (f1 + dir >= 0 && f1 + dir <= 7) &&
                                     (*(piezas + ((f1 + dir) * 8 + c1)) == VACIO);
        bool avance_dos = (dc == 0 && df == 2 * dir && ya_movio == 0 &&
                           tipo_dest == VACIO && paso_intermedio_vacio);
        bool captura = (abs_dc == 1 && df == dir && tipo_dest != VACIO && color_dest != color);
        return avance_uno || avance_dos || captura;
    }

    if (tipo == TORRE) {
        return (df == 0 || dc == 0) && camino_libre(piezas, f1, c1, f2, c2);
    }

    if (tipo == CABALLO) {
        return (abs_df == 2 && abs_dc == 1) || (abs_df == 1 && abs_dc == 2);
    }

    if (tipo == ALFIL) {
        return (abs_df == abs_dc) && camino_libre(piezas, f1, c1, f2, c2);
    }

    if (tipo == DAMA) {
        return (df == 0 || dc == 0 || abs_df == abs_dc) && camino_libre(piezas, f1, c1, f2, c2);
    }

    if (tipo == REY) {
        return abs_df <= 1 && abs_dc <= 1;
    }

    return false;
}

void buscar_rey(const int* piezas, const int* colores, int color_rey, int* fila_rey, int* col_rey) {
    *fila_rey = -1;
    *col_rey = -1;

    for (int i = 0; i < 64; i++) {
        if (*(piezas + i) == REY && *(colores + i) == color_rey) {
            *fila_rey = i / 8;
            *col_rey = i % 8;
            return;
        }
    }
}

bool rey_atacado(const int* piezas, const int* colores, const int* movido, int color_rey) {
    int f_rey = -1;
    int c_rey = -1;
    buscar_rey(piezas, colores, color_rey, &f_rey, &c_rey);

    if (f_rey < 0 || c_rey < 0) return false;

    for (int i = 0; i < 64; i++) {
        if (*(piezas + i) == VACIO) continue;
        if (*(colores + i) == color_rey) continue;

        int f_rival = i / 8;
        int c_rival = i % 8;
        if (movimiento_posible(piezas, colores, movido, f_rival, c_rival, f_rey, c_rey)) {
            return true;
        }
    }
    return false;
}

bool ejecutar_movimiento(int* piezas, int* colores, int* movido, int* turno,
                         int f1, int c1, int f2, int c2) {
    if (!dentro_de_rango(f1, c1, f2, c2)) return false;

    int idx1 = f1 * 8 + c1;
    int idx2 = f2 * 8 + c2;

    if (*(piezas + idx1) == VACIO) return false;
    if (*(colores + idx1) != *turno) return false;
    if (!movimiento_posible(piezas, colores, movido, f1, c1, f2, c2)) return false;

    int tipo_orig = *(piezas + idx1);
    int color_orig = *(colores + idx1);
    int mov_orig = *(movido + idx1);

    int tipo_cap = *(piezas + idx2);
    int color_cap = *(colores + idx2);
    int mov_cap = *(movido + idx2);

    *(piezas + idx2) = tipo_orig;
    *(colores + idx2) = color_orig;
    *(movido + idx2) = 1;

    *(piezas + idx1) = VACIO;
    *(colores + idx1) = 0;
    *(movido + idx1) = 0;

    if (rey_atacado(piezas, colores, movido, *turno)) {
        *(piezas + idx1) = tipo_orig;
        *(colores + idx1) = color_orig;
        *(movido + idx1) = mov_orig;

        *(piezas + idx2) = tipo_cap;
        *(colores + idx2) = color_cap;
        *(movido + idx2) = mov_cap;
        return false;
    }

    *turno = (*turno == BLANCO) ? NEGRO : BLANCO;
    return true;
}

bool simula_deja_en_jaque(int* piezas, int* colores, int* movido, int turno,
                           int f1, int c1, int f2, int c2) {
    int idx1 = f1 * 8 + c1;
    int idx2 = f2 * 8 + c2;

    int tipo_orig = *(piezas + idx1);
    int color_orig = *(colores + idx1);
    int mov_orig = *(movido + idx1);

    int tipo_cap = *(piezas + idx2);
    int color_cap = *(colores + idx2);
    int mov_cap = *(movido + idx2);

    *(piezas + idx2) = tipo_orig;
    *(colores + idx2) = color_orig;
    *(movido + idx2) = 1;

    *(piezas + idx1) = VACIO;
    *(colores + idx1) = 0;
    *(movido + idx1) = 0;

    bool en_jaque = rey_atacado(piezas, colores, movido, turno);

    *(piezas + idx1) = tipo_orig;
    *(colores + idx1) = color_orig;
    *(movido + idx1) = mov_orig;

    *(piezas + idx2) = tipo_cap;
    *(colores + idx2) = color_cap;
    *(movido + idx2) = mov_cap;

    return en_jaque;
}

bool hay_jugada_legal(int* piezas, int* colores, int* movido, int turno) {
    for (int i = 0; i < 64; i++) {
        if (*(piezas + i) == VACIO) continue;
        if (*(colores + i) != turno) continue;

        int f1 = i / 8;
        int c1 = i % 8;

        for (int j = 0; j < 64; j++) {
            int f2 = j / 8;
            int c2 = j % 8;
            if (!movimiento_posible(piezas, colores, movido, f1, c1, f2, c2)) continue;
            if (!simula_deja_en_jaque(piezas, colores, movido, turno, f1, c1, f2, c2)) {
                return true;
            }
        }
    }
    return false;
}

void mostrar_opcion(void) {
    limpiar_pantalla();

    int* piezas = (int*)malloc(64 * sizeof(int));
    int* colores = (int*)malloc(64 * sizeof(int));
    int* movido = (int*)malloc(64 * sizeof(int));
    int turno = BLANCO;

    if (piezas == NULL || colores == NULL || movido == NULL) {
        printf("Error de memoria.\n");
        free(piezas);
        free(colores);
        free(movido);
        return;
    }

    inicializar_tablero(piezas, colores, movido, &turno);

    int cursor_f = 6;
    int cursor_c = 4;
    int origen_f = -1;
    int origen_c = -1;
    char mensaje[160] = "";
    while (true) {
        bool en_jaque = rey_atacado(piezas, colores, movido, turno);
        bool tiene_legal = hay_jugada_legal(piezas, colores, movido, turno);

        imprimir_tablero(piezas, colores, cursor_f, cursor_c, origen_f, origen_c);
        if (!tiene_legal) {
            if (en_jaque) {
                char resultado[80];
                snprintf(resultado, sizeof(resultado), "JAQUE MATE. Ganaron las %s.",
                         (turno == BLANCO) ? "NEGRAS" : "BLANCAS");
                imprimir_centrado(resultado);
            } else {
                imprimir_centrado("TABLAS POR AHOGADO.");
            }
            imprimir_centrado("Pulsa E para volver al menu.");
            printf("\033[J");
            fflush(stdout);

            int tecla_final;
            do {
                tecla_final = leer_tecla();
            } while (tecla_final >= 0 && !es_tecla_salida(tecla_final));
            break;
        }

        if (en_jaque) {
            char aviso_jaque[100];
            snprintf(aviso_jaque, sizeof(aviso_jaque),
                     "¡Jaque! El rey de las %s esta amenazado.",
                     (turno == BLANCO) ? "BLANCAS" : "NEGRAS");
            imprimir_centrado(aviso_jaque);
        }

        char texto_turno[32];
        snprintf(texto_turno, sizeof(texto_turno), "Turno de %s",
                 (turno == BLANCO) ? "BLANCAS" : "NEGRAS");
        imprimir_centrado(texto_turno);
        imprimir_centrado("Presiona E para salir de la partida y volver al menu.");
        imprimir_centrado("WASD: mover | Enter: seleccionar");
        imprimir_centrado("X: cancelar | R: reiniciar");
        if (mensaje[0] != '\0') {
            imprimir_centrado(mensaje);
        }
        printf("\033[J");
        fflush(stdout);

        int tecla = leer_tecla();
        if (tecla < 0) {
            printf("\nError: no se pudo leer el teclado de la terminal.\n");
            break;
        }

        if (es_tecla_salida(tecla)) {
            break;
        }

        if (tecla == 'r' || tecla == 'R') {
            inicializar_tablero(piezas, colores, movido, &turno);
            cursor_f = 6;
            cursor_c = 4;
            origen_f = -1;
            origen_c = -1;
            snprintf(mensaje, sizeof(mensaje), "Partida reiniciada.");
            continue;
        }

        if ((tecla == 'w' || tecla == 'W') && cursor_f > 0) {
            cursor_f--;
        } else if ((tecla == 's' || tecla == 'S') && cursor_f < 7) {
            cursor_f++;
        } else if ((tecla == 'a' || tecla == 'A') && cursor_c > 0) {
            cursor_c--;
        } else if ((tecla == 'd' || tecla == 'D') && cursor_c < 7) {
            cursor_c++;
        } else if ((tecla == 'x' || tecla == 'X') && origen_f >= 0) {
            origen_f = -1;
            origen_c = -1;
            snprintf(mensaje, sizeof(mensaje), "Seleccion cancelada.");
        } else if (tecla == TECLA_ENTER) {
            int pos = cursor_f * 8 + cursor_c;
            if (origen_f < 0) {
                if (*(piezas + pos) == VACIO) {
                    snprintf(mensaje, sizeof(mensaje), "Esa casilla esta vacia.");
                } else if (*(colores + pos) != turno) {
                    snprintf(mensaje, sizeof(mensaje), "Selecciona una pieza de tu color.");
                } else {
                    origen_f = cursor_f;
                    origen_c = cursor_c;
                    snprintf(mensaje, sizeof(mensaje),
                             "Pieza seleccionada. Mueve el cursor al destino y pulsa Enter.");
                }
            } else if (cursor_f == origen_f && cursor_c == origen_c) {
                origen_f = -1;
                origen_c = -1;
                snprintf(mensaje, sizeof(mensaje), "Seleccion cancelada.");
            } else if (!ejecutar_movimiento(piezas, colores, movido, &turno,
                                            origen_f, origen_c, cursor_f, cursor_c)) {
                snprintf(mensaje, sizeof(mensaje),
                         "Movimiento ilegal. Elige otro destino o pulsa Esc para cancelar.");
            } else {
                int destino = cursor_f * 8 + cursor_c;
                bool promocion = *(piezas + destino) == PEON &&
                                 (cursor_f == 0 || cursor_f == 7);
                origen_f = -1;
                origen_c = -1;
                if (promocion) {
                    imprimir_tablero(piezas, colores, cursor_f, cursor_c,
                                     origen_f, origen_c);
                    int pieza_elegida = elegir_pieza_promocion();
                    if (pieza_elegida < 0) {
                        imprimir_centrado("Error: no se pudo leer la tecla de promocion.");
                        break;
                    }
                    *(piezas + destino) = pieza_elegida;
                    snprintf(mensaje, sizeof(mensaje), "Peon promocionado.");
                } else {
                    snprintf(mensaje, sizeof(mensaje), "Movimiento realizado.");
                }
            }
        }
    }

    free(piezas);
    free(colores);
    free(movido);
}

void mostrar_configuracion(void) {
    limpiar_pantalla();
    while (true) {
        mover_cursor_arriba();
        printf("       CONFIGURACION\033[K\n\n\033[K");
        printf("Color del tablero: %s\033[K\n\n\033[K", nombres_temas[tema_tablero]);
        printf("Vista previa:\033[K\n");
        for (int fila = 0; fila < 4; fila++) {
            for (int columna = 0; columna < 8; columna++) {
                int color = colores_temas[tema_tablero][(fila + columna) % 2];
                printf("\033[%dm   \033[0m", color);
            }
            printf("\033[K\n");
        }
        printf("\n\033[K");
        printf("Flechas izquierda/derecha o A/D: cambiar color\033[K\n");
        printf("Pulsa Q o Esc para volver al menu.\033[K\n");
        printf("\033[J");
        fflush(stdout);

        int tecla = leer_tecla();
        if (tecla == TECLA_ESCAPE || tecla == 'q' || tecla == 'Q' || tecla < 0) {
            break;
        }
        if (tecla == TECLA_IZQUIERDA || tecla == 'a' || tecla == 'A') {
            tema_tablero = (tema_tablero + 4) % 5;
        } else if (tecla == TECLA_DERECHA || tecla == 'd' || tecla == 'D') {
            tema_tablero = (tema_tablero + 1) % 5;
        }
    }
}

int main() {
    preparar_consola();
    limpiar_pantalla();

    int sel = 1;
    char letra;

    mostrar_menu(sel);

    do {
        letra = seleccion();

        if (letra == 'w') {
            sel--;
        } else if (letra == 's') {
            sel++;
        } else if (letra == 'q') {
            break;
        } else if (letra == '\n' || letra == '\r') {
            if (sel == 3) {
                break;
            }

            if (sel == 1) {
                mostrar_opcion();
            } else if (sel == 2) {
                mostrar_configuracion();
            }

            limpiar_pantalla();
            mostrar_menu(sel);
            continue;
        }

        if (sel < 1) {
            sel = 3;
        } else if (sel > 3) {
            sel = 1;
        }

        mostrar_menu(sel);
    } while (1);

    limpiar_pantalla();
    printf("Programa finalizado.\n");
    fflush(stdout);
    return 0;
}