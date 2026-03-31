/////////////////////////////////////////////////////////////////////////////
//																									//
// Code framework for lecture computer graphics WS 2025/26 assignment 2+3	//
//																									//
// A generic class for n-dimensional coordinate vectors							//
//																									//
// (c) Georg Umlauf																			//
//																									//
/////////////////////////////////////////////////////////////////////////////
//
#pragma once
#include <iostream>

class Color {
public:
    float r, g, b; // Wir machen sie public für einfachen Zugriff

    // Standardkonstruktor (Schwarz)
    Color() : r(0.0f), g(0.0f), b(0.0f) {}

    // Konstruktor mit Werten
    Color(float r, float g, float b) : r(r), g(g), b(b) {}

    // Konstruktor für Double (damit deine main.cpp nicht meckert)
    Color(double r, double g, double b) : r((float)r), g((float)g), b((float)b) {}

    // Hilfsfunktion für cout (falls du es brauchst)
    friend std::ostream& operator << (std::ostream& os, const Color& c) {
        os << "(" << c.r << ", " << c.g << ", " << c.b << ")";
        return os;
    }
};

// Vordefinierte Farben (static verhindert Linker-Fehler)
static const Color Red(1.0f, 0.0f, 0.0f);
static const Color Green(0.0f, 1.0f, 0.0f);
static const Color Blue(0.0f, 0.0f, 1.0f);
static const Color Yellow(1.0f, 1.0f, 0.0f);
static const Color White(1.0f, 1.0f, 1.0f);
static const Color Black(0.0f, 0.0f, 0.0f);