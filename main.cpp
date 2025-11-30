#include <locale.h>
#include <string>
#include <cwchar>
#include <ncursesw/ncurses.h>
#include <iostream>

// -------------------------------------------
//   Obtener texto del portapapeles (Linux)
// -------------------------------------------
std::wstring getClipboard() {
    FILE *pipe = popen("xclip -selection clipboard -o 2>/dev/null", "r");
    if (!pipe) return L"";

    std::string data;
    char buffer[256];

    while (fgets(buffer, sizeof(buffer), pipe)) {
        data += buffer;
    }

    pclose(pipe);

    // Convertir UTF-8 → wstring
    std::wstring result;
    mbstate_t s = {};
    const char *ptr = data.c_str();
    wchar_t wc;
    size_t len;

    while ((len = mbrtowc(&wc, ptr, MB_CUR_MAX, &s)) > 0) {
        result.push_back(wc);
        ptr += len;
    }

    return result;
}

// -------------------------------------------
//   Dibujar rectángulo de una sola línea
// -------------------------------------------
void drawBox(int y, int x, int width) {
    int inner = width - 2;

    mvaddwstr(y, x, L"╭");
    for (int i = 0; i < inner; i++) addwstr(L"─");
    addwstr(L"╮");

    mvaddwstr(y + 1, x, L"│");
    mvaddwstr(y + 1, x + width - 1, L"│");

    mvaddwstr(y + 2, x, L"╰");
    for (int i = 0; i < inner; i++) addwstr(L"─");
    addwstr(L"╯");
}

int main() {
    setlocale(LC_ALL, "");

    initscr();
    cbreak();
    noecho();
    keypad(stdscr, TRUE);
    curs_set(1); // ✔️ mostrar cursor real

    int width = COLS - 2;   // ancho dinámico
    int startX = 1;
    int startY = 2;

    std::wstring input;

    clear();
    mvprintw(0, 0, "Escribe dentro del rectángulo. ENTER para terminar. (` = pegar)");
    drawBox(startY, startX, width);
    refresh();

    while (true) {
        int inner = width - 2;

        // Contenido visible dentro del rectángulo
        std::wstring shown = input;
        if ((int)shown.size() > inner)
            shown = shown.substr(shown.size() - inner);

        // Mostrar texto
        mvaddwstr(startY + 1, startX + 1, shown.c_str());

        // Rellenar espacios
        for (int i = shown.size(); i < inner; i++)
            mvaddwstr(startY + 1, startX + 1 + i, L" ");

        // ✔️ Colocar cursor real dentro del cuadro
        move(startY + 1, startX + 1 + shown.size());

        refresh();

        int c = getch();

        if (c == '\n') break;

        else if (c == KEY_BACKSPACE || c == 127) {
            if (!input.empty()) input.pop_back();
        }

        else if (c == '`') {  // pegar portapapeles
            std::wstring clip = getClipboard();
            std::wstring clean;

            // limpiar saltos de línea o caracteres no imprimibles
            for (wchar_t wc : clip) {
                if (iswprint(wc) && wc != L'\n' && wc != L'\r')
                    clean.push_back(wc);
            }

            input += clean;
        }

        else if (isprint(c)) {
            input.push_back((wchar_t)c);
        }
    }

    clear();
    mvprintw(0, 0, "Resultado final:");
    drawBox(2, 1, width);
    mvaddwstr(3, 2, input.c_str());
    refresh();

    getch();
    endwin();
    return 0;
}
