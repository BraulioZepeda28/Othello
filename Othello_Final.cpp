#include <windows.h>
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")

#define VACIO    0
#define NEGRAS   1
#define BLANCAS  2
#define PARED    3

#define EST_INVALIDA 0
#define EST_OK       1
#define EST_PASA     2
#define EST_FIN      3

#define TAM_TABLERO 100

unsigned char inicial[TAM_TABLERO] = {
    3, 3, 3, 3, 3, 3, 3, 3, 3, 3,
    3, 0, 0, 0, 0, 0, 0, 0, 0, 3,
    3, 0, 0, 0, 0, 0, 0, 0, 0, 3,
    3, 0, 0, 0, 0, 0, 0, 0, 0, 3,
    3, 0, 0, 0, 2, 1, 0, 0, 0, 3,
    3, 0, 0, 0, 1, 2, 0, 0, 0, 3,
    3, 0, 0, 0, 0, 0, 0, 0, 0, 3,
    3, 0, 0, 0, 0, 0, 0, 0, 0, 3,
    3, 0, 0, 0, 0, 0, 0, 0, 0, 3,
    3, 3, 3, 3, 3, 3, 3, 3, 3, 3
};

unsigned char tablero[TAM_TABLERO];
int turno = NEGRAS;
int direcciones[8] = { -11, -10, -9, -1, 1, 9, 10, 11 };

void inicializar_tablero(void) {
    __asm {
        mov esi, 0
        mov ecx, TAM_TABLERO
    copiar:
        mov al, inicial[esi]
        mov tablero[esi], al
        inc esi
        loop copiar
        mov turno, NEGRAS
    }
}

int casilla_de(int fila, int col) {
    int resultado;
    __asm {
        mov eax, fila
        inc eax
        imul eax, 10
        add eax, col
        inc eax
        mov resultado, eax
    }
    return resultado;
}

int fichas_en_direccion(int casilla, int jugador, int direccion) {
    int resultado;
    __asm {
        mov edi, casilla
        mov edx, jugador
        mov ebx, direccion
        mov eax, 0
    avanzar:
        add edi, direcciones[ebx * 4]
        cmp tablero[edi], dl
        je fin
        cmp byte ptr tablero[edi], VACIO
        je nada
        cmp byte ptr tablero[edi], PARED
        je nada
        inc eax
        jmp avanzar
    nada:
        mov eax, 0
    fin:
        mov resultado, eax
    }
    return resultado;
}

int fichas_que_voltea(int casilla, int jugador) {
    int resultado;
    __asm {
        mov eax, 0
        mov edi, casilla
        cmp byte ptr tablero[edi], VACIO
        jne fin
        mov ebx, 0
        mov esi, 0
    siguiente:
        push esi
        push jugador
        push casilla
        call fichas_en_direccion
        add esp, 12
        add ebx, eax
        inc esi
        cmp esi, 8
        jl siguiente
        mov eax, ebx
    fin:
        mov resultado, eax
    }
    return resultado;
}

void colocar_ficha(int casilla, int jugador) {
    __asm {
        mov edi, casilla
        mov edx, jugador
        mov tablero[edi], dl
        mov esi, 0
    siguiente:
        push esi
        push jugador
        push casilla
        call fichas_en_direccion
        add esp, 12
        mov edi, casilla
        mov edx, jugador
    voltear:
        cmp eax, 0
        je otra_direccion
        add edi, direcciones[esi * 4]
        mov tablero[edi], dl
        dec eax
        jmp voltear
    otra_direccion:
        inc esi
        cmp esi, 8
        jl siguiente
    }
}

int puede_mover(int jugador) {
    int resultado;
    __asm {
        mov esi, 0
    siguiente:
        push jugador
        push esi
        call fichas_que_voltea
        add esp, 8
        cmp eax, 0
        jne si_puede
        inc esi
        cmp esi, TAM_TABLERO
        jl siguiente
        mov eax, 0
        jmp fin
    si_puede:
        mov eax, 1
    fin:
        mov resultado, eax
    }
    return resultado;
}

int contar_fichas(int jugador) {
    int resultado;
    __asm {
        mov edx, jugador
        mov eax, 0
        mov esi, 0
        mov ecx, TAM_TABLERO
    siguiente:
        cmp tablero[esi], dl
        jne no_cuenta
        inc eax
    no_cuenta:
        inc esi
        loop siguiente
        mov resultado, eax
    }
    return resultado;
}

int cambiar_turno(void) {
    int resultado;
    __asm {
        mov ebx, 3
        sub ebx, turno
        push ebx
        call puede_mover
        add esp, 4
        cmp eax, 1
        je juega_rival
        push turno
        call puede_mover
        add esp, 4
        cmp eax, 1
        je rival_pasa
        mov turno, 0
        mov eax, EST_FIN
        jmp fin
    juega_rival:
        mov turno, ebx
        mov eax, EST_OK
        jmp fin
    rival_pasa:
        mov eax, EST_PASA
    fin:
        mov resultado, eax
    }
    return resultado;
}

int jugar(int casilla) {
    int resultado;
    __asm {
        mov eax, EST_FIN
        cmp turno, 0
        je fin
        push turno
        push casilla
        call fichas_que_voltea
        add esp, 8
        cmp eax, 0
        je invalida
        push turno
        push casilla
        call colocar_ficha
        add esp, 8
        call cambiar_turno
        jmp fin
    invalida:
        mov eax, EST_INVALIDA
    fin:
        mov resultado, eax
    }
    return resultado;
}

int obtener_ganador(void) {
    int resultado;
    __asm {
        push BLANCAS
        call contar_fichas
        add esp, 4
        mov ebx, eax
        push NEGRAS
        call contar_fichas
        add esp, 4
        sub eax, ebx
        jz empate
        js ganan_blancas
        mov eax, NEGRAS
        jmp fin
    empate:
        mov eax, 0
        jmp fin
    ganan_blancas:
        mov eax, BLANCAS
    fin:
        mov resultado, eax
    }
    return resultado;
}

char *numero_a_texto(int numero, char *destino) {
    char *resultado;
    __asm {
        mov eax, numero
        mov edi, destino
        add edi, 11
        mov byte ptr [edi], 0
        mov ebx, 10
    otro_digito:
        mov edx, 0
        div ebx
        add dl, '0'
        dec edi
        mov [edi], dl
        cmp eax, 0
        jne otro_digito
        mov resultado, edi
    }
    return resultado;
}

#define CELDA    60
#define MARGEN   20
#define LADO     (CELDA * 8)

char mensaje[100] = "Turno de negras";

const char *nombre(int jugador) {
    if (jugador == NEGRAS) return "negras";
    return "blancas";
}

void actualizar_mensaje(int estado) {
    if (estado == EST_INVALIDA) {
        wsprintfA(mensaje, "Jugada invalida. Turno de %s", nombre(turno));
    } else if (estado == EST_PASA) {
        wsprintfA(mensaje, "Las %s no pueden mover. Repiten las %s",
                  nombre(3 - turno), nombre(turno));
    } else if (estado == EST_FIN) {
        int ganador = obtener_ganador();
        if (ganador == 0) wsprintfA(mensaje, "Fin del juego: empate");
        else wsprintfA(mensaje, "Fin del juego: ganan las %s", nombre(ganador));
    } else {
        wsprintfA(mensaje, "Turno de %s", nombre(turno));
    }
}

void dibujar(HDC dc) {
    HBRUSH verde = CreateSolidBrush(RGB(0, 130, 70));
    const char *ayuda = "Clic: jugar     R: reiniciar";
    char marcador[100], negras[12], blancas[12];
    int fila, col;

    for (fila = 0; fila < 8; fila++) {
        for (col = 0; col < 8; col++) {
            int x = MARGEN + col * CELDA;
            int y = MARGEN + fila * CELDA;
            int casilla = casilla_de(fila, col);

            SelectObject(dc, verde);
            Rectangle(dc, x, y, x + CELDA + 1, y + CELDA + 1);

            if (tablero[casilla] == NEGRAS) {
                SelectObject(dc, GetStockObject(BLACK_BRUSH));
                Ellipse(dc, x + 6, y + 6, x + CELDA - 5, y + CELDA - 5);
            }
            if (tablero[casilla] == BLANCAS) {
                SelectObject(dc, GetStockObject(WHITE_BRUSH));
                Ellipse(dc, x + 6, y + 6, x + CELDA - 5, y + CELDA - 5);
            }

            if (turno != 0 && fichas_que_voltea(casilla, turno) > 0) {
                SelectObject(dc, GetStockObject(LTGRAY_BRUSH));
                Ellipse(dc, x + 24, y + 24, x + CELDA - 23, y + CELDA - 23);
            }
        }
    }
    SelectObject(dc, GetStockObject(WHITE_BRUSH));
    DeleteObject(verde);

    wsprintfA(marcador, "Negras: %s     Blancas: %s",
              numero_a_texto(contar_fichas(NEGRAS), negras),
              numero_a_texto(contar_fichas(BLANCAS), blancas));
    TextOutA(dc, MARGEN, MARGEN + LADO + 12, marcador, lstrlenA(marcador));
    TextOutA(dc, MARGEN, MARGEN + LADO + 34, mensaje, lstrlenA(mensaje));
    TextOutA(dc, MARGEN, MARGEN + LADO + 56, ayuda, lstrlenA(ayuda));
}

LRESULT CALLBACK ventana(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (msg == WM_PAINT) {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(hwnd, &ps);
        dibujar(dc);
        EndPaint(hwnd, &ps);
        return 0;
    }
    if (msg == WM_LBUTTONDOWN) {
        int x = LOWORD(lParam) - MARGEN;
        int y = HIWORD(lParam) - MARGEN;
        if (x >= 0 && x < LADO && y >= 0 && y < LADO) {
            int estado = jugar(casilla_de(y / CELDA, x / CELDA));
            actualizar_mensaje(estado);
            InvalidateRect(hwnd, NULL, TRUE);
        }
        return 0;
    }
    if (msg == WM_KEYDOWN && wParam == 'R') {
        inicializar_tablero();
        actualizar_mensaje(EST_OK);
        InvalidateRect(hwnd, NULL, TRUE);
        return 0;
    }
    if (msg == WM_DESTROY) {
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcA(hwnd, msg, wParam, lParam);
}

int main(void) {
    HINSTANCE inst = GetModuleHandleA(NULL);
    DWORD estilo = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    RECT area = { 0, 0, MARGEN * 2 + LADO, MARGEN + LADO + 86 };
    WNDCLASSA clase = { 0 };
    HWND hwnd;
    MSG msg;

    inicializar_tablero();

    clase.lpfnWndProc = ventana;
    clase.hInstance = inst;
    clase.hCursor = LoadCursor(NULL, IDC_ARROW);
    clase.hbrBackground = (HBRUSH)GetStockObject(WHITE_BRUSH);
    clase.lpszClassName = "Othello";
    RegisterClassA(&clase);

    AdjustWindowRect(&area, estilo, FALSE);
    hwnd = CreateWindowA("Othello", "Othello", estilo,
                         CW_USEDEFAULT, CW_USEDEFAULT,
                         area.right - area.left, area.bottom - area.top,
                         NULL, NULL, inst, NULL);
    ShowWindow(hwnd, SW_SHOW);

    while (GetMessageA(&msg, NULL, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }
    return 0;
}
