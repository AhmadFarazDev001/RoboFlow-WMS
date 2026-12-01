// -- Written by Hamza: Horizontal startup progress bar and banner renderer
#pragma once

#include "library.h"

namespace LoadingScreen
{
    // -- Prints the centered multi-line ASCII application banner logo
    inline void printLogo()
    {
        UI::printCentered(UI::accent()     + "██████╗  ██████╗ ██████╗  ██████╗ ███████╗██╗      ██████╗ ██╗    ██╗      ██╗    ██╗███╗   ███╗███████╗" + UI::reset(), '|');
        UI::printCentered(UI::accent()     + "██╔══██╗██╔═══██╗██╔══██╗██╔═══██╗██╔════╝██║     ██╔═══██╗██║    ██║      ██║    ██║████╗ ████║██╔════╝" + UI::reset(), '|');
        UI::printCentered(UI::accentSoft() + "██████╔╝██║   ██║██████╔╝██║   ██║█████╗  ██║     ██║   ██║██║ █╗ ██║█████╗██║ █╗ ██║██╔████╔██║███████╗" + UI::reset(), '|');
        UI::printCentered(UI::accentSoft() + "██╔══██╗██║   ██║██╔══██╗██║   ██║██╔══╝  ██║     ██║   ██║██║███╗██║╚════╝██║███╗██║██║╚██╔╝██║╚════██║" + UI::reset(), '|');
        UI::printCentered(UI::infoColor()  + "██║  ██║╚██████╔╝██████╔╝╚██████╔╝██║     ███████╗╚██████╔╝╚███╔███╔╝      ╚███╔███╔╝██║ ╚═╝ ██║███████║" + UI::reset(), '|');
        UI::printCentered(UI::infoColor()  + "╚═╝  ╚═╝ ╚═════╝ ╚═════╝  ╚═════╝ ╚═╝     ╚══════╝ ╚═════╝  ╚══╝╚══╝        ╚══╝╚══╝ ╚═╝     ╚═╝╚══════╝" + UI::reset(), '|');
    }

    // -- Renders a single step of the horizontal loading bar with status label
    inline void renderStep(int percent, const string &statusTitle, int delayMs = 150)
    {
        if (percent < 0)
            percent = 0;
        if (percent > 100)
            percent = 100;

        UI::clearScreen();
        UI::verticalPadding(3);

        UI::drawDecoration('.', '=', '.');
        UI::drawDecoration('|', ' ', '|');
        printLogo();
        UI::drawDecoration('|', ' ', '|');
        UI::printCentered(UI::bold() + "INTELLIGENT WAREHOUSE ROBOT & AUTOMATED ORDER FULFILLMENT SYSTEM" + UI::reset(), '|');
        UI::printCentered(UI::dim()  + "C++ CONSOLE EDITION" + UI::reset(), '|');
        UI::drawDecoration('+', '-', '+');
        UI::drawDecoration('|', ' ', '|');
        UI::printCentered(UI::infoColor() + statusTitle + UI::reset(), '|');
        UI::drawDecoration('|', ' ', '|');

        const int barWidth = 60;
        int filled = (percent * barWidth) / 100;
        int empty = barWidth - filled;

        ostringstream pctStr;
        pctStr << setw(3) << percent << "%";

        string barLine = "║";
        barLine += UI::okColor() + UI::repeatStr("█", filled) + UI::reset();
        barLine += UI::dim()     + UI::repeatStr("░", empty) + UI::reset();
        barLine += "║ " + UI::bold() + pctStr.str() + UI::reset();

        string topRule = "╔" + UI::repeatStr("═", barWidth) + "╗     ";
        string botRule = "╚" + UI::repeatStr("═", barWidth) + "╝     ";
        UI::printCentered(topRule, '|');
        UI::printCentered(barLine, '|');
        UI::printCentered(botRule, '|');
        UI::drawDecoration('|', ' ', '|');
        UI::drawDecoration('_', '=', '_');

        cout << flush;
        UI::delay(delayMs);
    }
}
