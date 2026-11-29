// -- Written by Hamza: Cross-platform console styling, box layout, and status printers
#pragma once

namespace UI
{
    inline const int BOX_WIDTH = 108;

    // -- Returns ANSI code that resets text attributes
    const string &reset();
    // -- Returns ANSI code for bold text
    const string &bold();
    // -- Returns ANSI code for dimmed text
    const string &dim();
    // -- Returns primary cyan accent ANSI color code
    const string &accent();
    // -- Returns soft cyan ANSI color code for dividers
    const string &accentSoft();
    // -- Returns blue ANSI color code for informational labels
    const string &infoColor();
    // -- Returns green ANSI color code for success indicators
    const string &okColor();
    // -- Returns yellow ANSI color code for warnings
    const string &warnColor();
    // -- Returns red ANSI color code for error indicators
    const string &errColor();

    // -- Enables UTF-8 and ANSI color escape sequences on the console
    void initConsole();
    // -- Clears all text from the terminal screen
    void clearScreen();
    // -- Pauses execution for the given number of milliseconds
    void delay(int milliseconds);
    // -- Queries the current terminal width in columns
    int getTerminalWidth();
    // -- Computes visible character width ignoring ANSI escape codes and UTF-8 bytes
    int utf8DisplayWidth(const string &text);
    // -- Computes left margin spacing needed to center boxes horizontally
    int getBoxPadding();
    // -- Prints the specified number of blank spaces
    void printSpaces(int count);
    // -- Repeats a string pattern the given number of times
    string repeatStr(const string &unit, int count);

    // -- Prints blank lines for vertical spacing
    void verticalPadding(int lines = 2);
    // -- Draws a full-width horizontal border line inside the centered box
    void drawDecoration(char left, char fill, char right);
    // -- Prints horizontally centered text inside box side borders
    void printCentered(const string &text, char border = '|');
    // -- Prints left-aligned wrapped text rows inside box side borders
    void printRow(const string &text, char border = '|', int indent = 3);
    // -- Renders a styled section header banner with optional subtitle
    void printSectionBanner(const string &title, const string &subtitle = "");

    // -- Prints a formatted green success message
    void printSuccess(const string &msg);
    // -- Prints a formatted red error message
    void printError(const string &msg);
    // -- Prints a formatted yellow warning message
    void printWarning(const string &msg);
    // -- Prints a formatted blue informational message
    void printInfo(const string &msg);
}
