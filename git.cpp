#include <iostream>
#include <string>
#include <cwchar>
#include <locale.h>
#include <vector>
#include <ncursesw/ncurses.h>
#include <cstdlib>
#include <cstdio>

// ============================================================
//                PORTAPAPELES (wl-clipboard / xclip)
// ============================================================
std::string getClipboard() {
    const char* cmds[] = {
        "wl-paste 2>/dev/null",
        "xclip -o -selection clipboard 2>/dev/null",
        "xclip -o -selection primary 2>/dev/null",
        "xclip -o -selection secondary 2>/dev/null"
    };

    for (auto cmd : cmds) {
        FILE* pipe = popen(cmd, "r");
        if (!pipe) continue;

        char buffer[256];
        std::string result;
        while (fgets(buffer, sizeof(buffer), pipe)) {
            result += buffer;
        }
        pclose(pipe);

        if (!result.empty()) return result;
    }
    return "";
}

// ============================================================
//                     DIBUJAR INPUT BOX
// ============================================================

void drawBox(int y, int x, int width, const std::wstring &text, int cursorPos) {
    int innerWidth = width - 2;

    mvaddwstr(y, x,   L"╭");
    for (int i = 0; i < innerWidth; i++) addwstr(L"─");
    addwstr(L"╮");

    mvaddwstr(y+1, x, L"│");

    std::wstring shown = text;
    if ((int)shown.size() > innerWidth)
        shown = shown.substr(shown.size() - innerWidth);

    addwstr(shown.c_str());

    for (int i = shown.size(); i < innerWidth; i++)
        addwstr(L" ");

    addwstr(L"│");

    mvaddwstr(y+2, x, L"╰");
    for (int i = 0; i < innerWidth; i++) addwstr(L"─");
    addwstr(L"╯");

    // Posicionar el cursor dentro de la caja
    move(y + 1, x + 1 + cursorPos);
}

// ============================================================
//                     INPUT DE TEXTO
// ============================================================

std::string inputBox(const std::string &prompt) {
    clear();
    mvprintw(0, 0, "%s (Presiona ` para pegar)", prompt.c_str());
    refresh();

    std::wstring buffer;
    int cursorPos = 0;

    drawBox(2, 0, COLS, buffer, cursorPos);
    refresh();

    while (true) {
        int c = getch();

        if (c == '\n')
            break;

        else if (c == KEY_BACKSPACE || c == 127) {
            if (!buffer.empty() && cursorPos > 0) {
                buffer.erase(cursorPos - 1, 1);
                cursorPos--;
            }
        }
        else if (c == '`') {
            std::string clip = getClipboard();
            for (char ch : clip) {
                buffer.insert(cursorPos, 1, (wchar_t)ch);
                cursorPos++;
            }
        }
        else if (isprint(c)) {
            buffer.insert(cursorPos, 1, (wchar_t)c);
            cursorPos++;
        }

        drawBox(2, 0, COLS, buffer, cursorPos);
        refresh();
    }

    return std::string(buffer.begin(), buffer.end());
}

// ============================================================
//                EJECUTAR COMANDOS DEL SISTEMA
// ============================================================

void run(const std::string &cmd, const std::string &dir) {
    clear();
    mvprintw(0, 0, ">> %s", cmd.c_str());
    refresh();

    std::string full = "cd \"" + dir + "\" && " + cmd;
    system(full.c_str());
}

// ============================================================
//                     PROGRAMA PRINCIPAL
// ============================================================

int main() {
    setlocale(LC_ALL, "");

    initscr();
    cbreak();
    noecho();
    keypad(stdscr, TRUE);
    curs_set(1);

    // base_dir desde clipboard
    std::string base_dir = getClipboard();

    if (base_dir.empty()) {
        endwin();
        std::cout << "ERROR: Portapapeles vacío.\n";
        return 1;
    }

    // Quitar saltos de línea del clipboard
    while (!base_dir.empty() && (base_dir.back() == '\n' || base_dir.back() == '\r'))
        base_dir.pop_back();

    // git init
    inputBox("Presiona ENTER para iniciar git init...");
    run("git init", base_dir);

    // remote
    std::string remote = inputBox("Pega la URL de GitHub (sin .git):");
    run("git remote add origin " + remote + ".git", base_dir);

    // rama
    std::string branch = inputBox("Nombre de la rama:");
    run("git checkout -b " + branch, base_dir);

    // archivos
    std::vector<std::string> files;

    while (true) {
        std::string f = inputBox("Archivo (escribe 'done' para terminar):");

        if (f == "done")
            break;

        if (!f.empty())
            files.push_back(f);
    }

    if (!files.empty()) {
        std::string list;
        for (auto &f : files) list += f + " ";
        run("git add " + list, base_dir);
    }

    // commit
    std::string commit_msg = inputBox("Mensaje del commit:");
    run("git commit -m \"" + commit_msg + "\"", base_dir);

    // push
    run("git push -u origin " + branch, base_dir);

    // eliminar .git
    std::string del = inputBox("¿Eliminar .git? (y/n):");
    if (del == "y")
        run("rm -rf .git", base_dir);

    endwin();
    std::cout << "\n=== FIN ===\n";
    return 0;
}
