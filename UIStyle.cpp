#ifdef _WIN32
    #ifndef NOMINMAX
        #define NOMINMAX
    #endif
    #ifndef WIN32_LEAN_AND_MEAN
        #define WIN32_LEAN_AND_MEAN
    #endif
    #include <windows.h>
    #ifdef ERROR
        #undef ERROR
    #endif
    #ifdef DELETE
        #undef DELETE
    #endif
#else
    #include <sys/ioctl.h>
    #include <unistd.h>
#endif

#include "library.h"

namespace UI
{
    static bool g_colorsEnabled = true;
    static const string EMPTY_STR = "";
    static const string C_RESET      = "\033[0m";
    static const string C_BOLD       = "\033[1m";
    static const string C_DIM        = "\033[2m";
    static const string C_ACCENT     = "\033[1;36m";
    static const string C_ACCSOFT    = "\033[36m";
    static const string C_INFO       = "\033[1;34m";
    static const string C_OK         = "\033[1;32m";
    static const string C_WARN       = "\033[1;33m";
    static const string C_ERR        = "\033[1;31m";

    const string &reset()      { return g_colorsEnabled ? C_RESET   : EMPTY_STR; }
    const string &bold()       { return g_colorsEnabled ? C_BOLD    : EMPTY_STR; }
    const string &dim()        { return g_colorsEnabled ? C_DIM     : EMPTY_STR; }
    const string &accent()     { return g_colorsEnabled ? C_ACCENT  : EMPTY_STR; }
    const string &accentSoft() { return g_colorsEnabled ? C_ACCSOFT : EMPTY_STR; }
    const string &infoColor()  { return g_colorsEnabled ? C_INFO    : EMPTY_STR; }
    const string &okColor()    { return g_colorsEnabled ? C_OK      : EMPTY_STR; }
    const string &warnColor()  { return g_colorsEnabled ? C_WARN    : EMPTY_STR; }
    const string &errColor()   { return g_colorsEnabled ? C_ERR     : EMPTY_STR; }

    void initConsole()
    {
        const char *noColor = getenv("NO_COLOR");
        if (noColor != nullptr && noColor[0] != '\0')
        {
            g_colorsEnabled = false;
        }

#ifdef _WIN32
        SetConsoleOutputCP(CP_UTF8);
        SetConsoleCP(CP_UTF8);
        HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
        if (hOut != INVALID_HANDLE_VALUE)
        {
            DWORD mode = 0;
            if (GetConsoleMode(hOut, &mode))
            {
                if (!SetConsoleMode(hOut, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING))
                {
                    g_colorsEnabled = false;
                }
            }
        }
#endif
    }

    void clearScreen()
    {
        cout << "\033[2J\033[H" << flush;
    }

    void delay(int milliseconds)
    {
        if (milliseconds <= 0)
            return;
#ifdef _WIN32
        Sleep(static_cast<DWORD>(milliseconds));
#else
        this_thread::sleep_for(chrono::milliseconds(milliseconds));
#endif
    }

    int getTerminalWidth()
    {
        int width = 120;
#ifdef _WIN32
        CONSOLE_SCREEN_BUFFER_INFO csbi;
        HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
        if (hOut != INVALID_HANDLE_VALUE && GetConsoleScreenBufferInfo(hOut, &csbi))
        {
            width = csbi.srWindow.Right - csbi.srWindow.Left + 1;
        }
#else
        struct winsize w;
        if (isatty(STDOUT_FILENO) && ioctl(STDOUT_FILENO, TIOCGWINSZ, &w) == 0 && w.ws_col > 0)
        {
            width = static_cast<int>(w.ws_col);
        }
#endif
        if (width < BOX_WIDTH)
            width = BOX_WIDTH;
        if (width > 180)
            width = 180;
        return width;
    }

    int utf8DisplayWidth(const string &text)
    {
        int cols = 0;
        size_t i = 0;
        while (i < text.size())
        {
            if (text[i] == '\033' && i + 1 < text.size() && text[i + 1] == '[')
            {
                i += 2;
                while (i < text.size() && text[i] != 'm')
                    i++;
                if (i < text.size())
                    i++;
                continue;
            }
            unsigned char c = static_cast<unsigned char>(text[i]);
            if ((c & 0xC0) != 0x80)
                cols++;
            i++;
        }
        return cols;
    }

    int getBoxPadding()
    {
        int termW = getTerminalWidth();
        int pad = (termW - BOX_WIDTH) / 2;
        return (pad > 0) ? pad : 0;
    }

    void printSpaces(int count)
    {
        for (int i = 0; i < count; i++)
            cout << ' ';
    }

    string repeatStr(const string &unit, int count)
    {
        string out;
        for (int i = 0; i < count; i++)
            out += unit;
        return out;
    }

    void verticalPadding(int lines)
    {
        for (int i = 0; i < lines; i++)
            cout << '\n';
    }

    void drawDecoration(char left, char fill, char right)
    {
        printSpaces(getBoxPadding());
        int innerCount = BOX_WIDTH - 2;
        if (left == '.' && fill == '=' && right == '.')
        {
            string line = "╔";
            for (int i = 0; i < innerCount; i++) line += "═";
            line += "╗";
            cout << accentSoft() << line << reset() << '\n';
        }
        else if (left == '_' && fill == '=' && right == '_')
        {
            string line = "╚";
            for (int i = 0; i < innerCount; i++) line += "═";
            line += "╝";
            cout << accentSoft() << line << reset() << '\n';
        }
        else if ((left == '+' || left == '|') && (fill == '-' || fill == '='))
        {
            string line = "╠";
            for (int i = 0; i < innerCount; i++) line += "═";
            line += "╣";
            cout << accentSoft() << line << reset() << '\n';
        }
        else if (left == '|' && fill == ' ' && right == '|')
        {
            cout << accentSoft() << "║" << reset()
                      << string(static_cast<size_t>(innerCount), ' ')
                      << accentSoft() << "║" << reset() << '\n';
        }
        else
        {
            cout << accentSoft() << left << string(static_cast<size_t>(innerCount), fill) << right << reset() << '\n';
        }
    }

    void printCentered(const string &text, char border)
    {
        int inner = BOX_WIDTH - 2;
        int visLen = utf8DisplayWidth(text);
        string bStr = (border == '|') ? "║" : string(1, border);
        if (visLen > inner)
        {
            printSpaces(getBoxPadding());
            if (border != ' ')
                cout << accentSoft() << bStr << reset();
            cout << text;
            if (border != ' ')
                cout << accentSoft() << bStr << reset();
            cout << '\n';
            return;
        }

        int leftPad = (inner - visLen) / 2;
        int rightPad = inner - visLen - leftPad;

        printSpaces(getBoxPadding());
        if (border != ' ')
            cout << accentSoft() << bStr << reset();
        else
            cout << ' ';
        printSpaces(leftPad);
        cout << text;
        printSpaces(rightPad);
        if (border != ' ')
            cout << accentSoft() << bStr << reset();
        else
            cout << ' ';
        cout << '\n';
    }

    void printRow(const string &text, char border, int indent)
    {
        int inner = BOX_WIDTH - 2;
        int maxContent = inner - indent - 1;
        int visLen = utf8DisplayWidth(text);
        string bStr = (border == '|') ? "║" : string(1, border);

        if (visLen <= maxContent)
        {
            printSpaces(getBoxPadding());
            cout << accentSoft() << bStr << reset();
            printSpaces(indent);
            cout << text;
            printSpaces(inner - indent - visLen);
            cout << accentSoft() << bStr << reset() << '\n';
            return;
        }

        // -- Wrap text line inside box boundaries when wider than inner width
        size_t pos = 0;
        while (pos < text.size())
        {
            string chunk;
            int chunkCols = 0;
            size_t lastSpacePos = string::npos;
            size_t chunkSpaceLen = 0;

            while (pos < text.size())
            {
                if (text[pos] == '\033' && pos + 1 < text.size() && text[pos + 1] == '[')
                {
                    size_t seqStart = pos;
                    pos += 2;
                    while (pos < text.size() && text[pos] != 'm')
                        pos++;
                    if (pos < text.size())
                        pos++;
                    chunk += text.substr(seqStart, pos - seqStart);
                    continue;
                }
                if (chunkCols >= maxContent)
                    break;

                char c = text[pos];
                unsigned char uc = static_cast<unsigned char>(c);
                chunk += c;
                if (c == ' ')
                {
                    lastSpacePos = pos;
                    chunkSpaceLen = chunk.size();
                }
                if ((uc & 0xC0) != 0x80)
                    chunkCols++;
                pos++;
            }

            if (pos < text.size() && lastSpacePos != string::npos && chunkCols >= maxContent)
            {
                chunk.resize(chunkSpaceLen - 1);
                pos = lastSpacePos + 1;
            }

            int cVis = utf8DisplayWidth(chunk);
            printSpaces(getBoxPadding());
            cout << accentSoft() << bStr << reset();
            printSpaces(indent);
            cout << chunk << reset();
            printSpaces(inner - indent - cVis);
            cout << accentSoft() << bStr << reset() << '\n';
        }
    }

    void printSectionBanner(const string &title, const string &subtitle)
    {
        cout << '\n';
        drawDecoration('.', '=', '.');
        printCentered(accent() + title + reset(), '|');
        if (!subtitle.empty())
            printCentered(dim() + subtitle + reset(), '|');
        drawDecoration('+', '-', '+');
    }

    void printSuccess(const string &msg)
    {
        printSpaces(getBoxPadding() + 2);
        cout << okColor() << "[ROBOFLOW | OK] " << reset() << msg << '\n';
    }

    void printError(const string &msg)
    {
        printSpaces(getBoxPadding() + 2);
        cout << errColor() << "[ROBOFLOW | ERROR] " << reset() << msg << '\n';
    }

    void printWarning(const string &msg)
    {
        printSpaces(getBoxPadding() + 2);
        cout << warnColor() << "[ROBOFLOW | WARN] " << reset() << msg << '\n';
    }

    void printInfo(const string &msg)
    {
        printSpaces(getBoxPadding() + 2);
        cout << infoColor() << "[ROBOFLOW | INFO] " << reset() << msg << '\n';
    }
}
