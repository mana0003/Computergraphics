/////////////////////////////////////////////////////////////////////////////
//																									//
// Code framework for lecture computer graphics WS 2025/26 assignment 1 	//
//																									//
// A generic class for n-dimensional coordinate vectors							//
//																									//
// (c) Georg Umlauf																			//
//																									//
/////////////////////////////////////////////////////////////////////////////

// Include-Ffile for io
#include <iostream>
using namespace std;

#include "Point.h"
#include "Color.h"

// Include-File for GLUT-Library
#include "glut.h"


//////////////////////////////////////////////////////////////////////////
//
// some initializations
//
//


// resolution of the complete texture
// !!!ATTENTION!!! some resolutions for the texture do not work -> POT2 problem
#define TEX_RES_X 60
#define TEX_RES_Y 60
// number of pixels of the texture
#define TEX_RES TEX_RES_X*TEX_RES_Y
// length of axes for the texture (axes are asymmetric from -TexRes#/2 to TesRes#/2-1)
#define TEX_HALF_X TEX_RES_X/2
#define TEX_HALF_Y TEX_RES_Y/2
// converting indices from (x,y) coordinats to a linear array used in the texture buffer
#define TO_LINEAR(x, y) (((x)) + TEX_RES_X*((y)))

// global memory for texture
char g_Buffer[3*TEX_RES];
// texture ID name
GLuint g_TexID = 0;

// resolution of the of the main window (can be changed by the user)
int g_WinWidth  = 800;
int g_WinHeight = 800;

// Function to organize the texture.
void manageTexture () 
{
	glEnable        (GL_TEXTURE_2D);
	if (g_TexID==0) glGenTextures (1, &g_TexID);
	glBindTexture   (GL_TEXTURE_2D, g_TexID);
	glTexEnvf       (GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_REPLACE);
	glTexParameterf (GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameterf (GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTexParameterf (GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP);
	glTexParameterf (GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP);
	glTexImage2D    (GL_TEXTURE_2D, 0, GL_RGB, TEX_RES_X, TEX_RES_Y, 0, GL_RGB, GL_UNSIGNED_BYTE, g_Buffer);	
	glBindTexture   (GL_TEXTURE_2D, 0);
	glDisable       (GL_TEXTURE_2D);
}

// Callback Function to change the window size.
void reshape(int w, int h) 
{
	g_WinWidth  = w;
	g_WinHeight = h;
	glViewport(0, 0, w, h);					// Establish viewport to cover entire window.

	glMatrixMode(GL_PROJECTION);			// Start modifying the projection matrix.
	glLoadIdentity();						// Reset project matrix.
	glOrtho(-w/2, w/2, -h/2, h/2, 0, 1);	// Map abstract coords directly to window coords.

	glutPostRedisplay ();
}


/////////////////////////////////////////////////////////////////////////////////////////
//
// Here starts the part relevant for the exercise.
//

//
// Function clears the viewport/display with the given color
// - Usage z.B.: clearImage (Color (1,1,1)) clears tht viewport with white
// - If no parameter is given, white is used as default.
//
void clearDisplay(Color c=Color()) 
{
	for (int i=0; i<TEX_RES; i++) {
		g_Buffer[3 * i    ] = int(255.0 * c.r);
		g_Buffer[3 * i + 1] = int(255.0 * c.g);
		g_Buffer[3 * i + 2] = int(255.0 * c.b);
	}
}

//
// Functions plot a point at the given coordinates p in color c
// - Usage z.B.: setPoint (Point(10, 5), Color (1,0,0)) plots red point at (10, 5)
// - It no color is given, black is used as default
//	- USE THIS FUNCTION TO PLOT POINT IN YOUR BESENHAM
//
void setPoint (Point p, Color c=Color(0,0,0)) 
{
	int x = p.x + TEX_HALF_X;
	int y = p.y + TEX_HALF_Y;
	if (x < 0 || y < 0 || x >= TEX_RES_X || y >= TEX_RES_Y) {
		cerr << "Illegal point co-ordinates (" << p.x << ", " << p.y << ")\n" << flush;
		return;
	}

	g_Buffer[3 * TO_LINEAR(x, y)    ] = int(255.0 * c.r);
	g_Buffer[3 * TO_LINEAR(x, y) + 1] = int(255.0 * c.g);
	g_Buffer[3 * TO_LINEAR(x, y) + 2] = int(255.0 * c.b);
}
/*
void BresenhamLine (Point p1, Point p2, Color c)
{
	int x0 = p1.x;
	int y0 = p1.y;
	int x1 = p2.x;
	int y1 = p2.y;

	// Handle steep lines by transposing coordinates
	bool steep = std::abs(y1 - y0) > std::abs(x1 - x0);
	if (steep) {
		std::swap(x0, y0);
		std::swap(x1, y1);
	}

	// Ensure we always iterate left-to-right
	if (x0 > x1) {
		std::swap(x0, x1);
		std::swap(y0, y1);
	}

	int dx = x1 - x0;
	int dy = std::abs(y1 - y0);
	int error = dx / 2;
	int ystep = (y0 < y1) ? 1 : -1;
	int y = y0;

	for (int x = x0; x <= x1; ++x) {
		if (steep) {
			setPoint(Point(y, x), c);
		} else {
			setPoint(Point(x, y), c);
		}

		error -= dy;
		if (error < 0) {
			y += ystep;
			error += dx;
		}
	}
}*/
//
// Assignment 1 Exercise 1
//
// Implement this function to draw a line from p1 to p2 in color c using Besenham's algorithm.
// - Use setPoint to plot individual points/pixels.
// 
void BresenhamLine(Point p1, Point p2, Color c)
{
	int x0 = p1.x;
	int y0 = p1.y;
	int x1 = p2.x;
	int y1 = p2.y;

	// Richtung (Vorzeichen) in x- und y-Richtung
	int sx = (x1 >= x0) ? 1 : -1;
	int sy = (y1 >= y0) ? 1 : -1;

	// absolute Distanzen
	int dx = abs(x1 - x0);
	int dy = abs(y1 - y0);

	// Wir transformieren die Linie in den ersten Oktanten:
	// falls dy > dx, tauschen wir dx und dy (entspricht Transponieren).
	bool swapped = false;
	if (dy > dx) {
		std::swap(dx, dy);
		swapped = true;
	}

	// Bresenham-Fehlerterm initialisieren (erste-Oktant-Algorithmus)
	int d = 2 * dy - dx;
	int y = 0;

	// Zeichne Punkte vom Startpunkt aus in transformierten Koordinaten
	for (int x = 0; x <= dx; ++x) {
		// Rücktransformation der aktuellen (x,y) in Originalkoordinaten
		int rx = x;
		int ry = y;
		if (swapped) std::swap(rx, ry);   // falls transponiert, zurücktauschen

		int fx = x0 + rx * sx; // finaler X im Originalsystem
		int fy = y0 + ry * sy; // finaler Y im Originalsystem

		setPoint(Point(fx, fy), c);

		if (d > 0) {
			++y;
			d += 2 * (dy - dx);
		}
		else {
			d += 2 * dy;
		}
	}
}

//
// Assignment 1 Exercise 2
//
// Implement this function to draw a circle with radius r around mid-point p in color c using Besenham's algorithm.
// - Use setPoint to plot individual points/pixels.
// - Also plot the mid-point.
// 
void BresenhamCircle(Point p, int r, Color c)
{
	// mid-point
	setPoint(p, c);
	if (r <= 0) return;

	// helper: zeichnet die 8 symmetrischen Punkte
	auto plot8 = [&](int cx, int cy) {
		setPoint(Point(p.x + cx, p.y + cy), c);		// upper right
		setPoint(Point(p.x - cx, p.y + cy), c);		// upper left
		setPoint(Point(p.x + cx, p.y - cy), c);		// lower right
		setPoint(Point(p.x - cx, p.y - cy), c);		// lower left
		setPoint(Point(p.x + cy, p.y + cx), c);		// upper middle right
		setPoint(Point(p.x - cy, p.y + cx), c);		// upper middle left
		setPoint(Point(p.x + cy, p.y - cx), c);		// lower middle right
		setPoint(Point(p.x - cy, p.y - cx), c);		// lower middle left
		};

	int x = 0;
	int y = r;

	// Initialisierung d = 4 * (5/4 - r) = 5 - 4*r
	// (Siehe Folie 19 [cite: 448, 449, 452])
	int d = 5 - 4 * r;

	plot8(x, y); // Startpunkt (0,r) und Symmetrien plotten

	// Iteration durch den 2. Oktanten (solange x < y)
	// (Siehe Folie 16 , Folie 19 [cite: 454])
	while (x < y) {
		if (d >= 0) {
			// Wähle SE (Süd-Ost) [cite: 408]
			// Update: d_neu = d_alt + 4 * (2x - 2y + 5) 
			d += 4 * (2 * x - 2 * y + 5);
			--y;
		}
		else {
			// Wähle E (Ost) [cite: 407]
			// Update: d_neu = d_alt + 4 * (2x + 3) 
			d += 4 * (2 * x + 3);
		}
		++x;
		plot8(x, y);
	}
}

//
// This (callback) function triggers a redraw of the viewport/display. 
// - Please consider only the part between the comments.
//
void display (void) 
{
	Color background(0.5,0.5,0.5);	// grey background
    clearDisplay(background);		// clears the old display

	//////////////////////////////////////////////////////////////////
	//
	// Here the functions to draw lines and circles are invoked. 
	// - Define here the relevant parameters.
	// - Call   here the relevant functions.
	// - Try    here different parameter settings, i.e. start point, end point, mid-point, radius.
	//

    Point p1  (-10,  20);				// first point of the line, aka start point
	Point p2  ( 20, -15);				// last  point of the line, aka end   point
	Color cRed(1,0,0);					// color       of the line
	BresenhamLine  (p1, p2, cRed);		// plot the line

	int r = 17;							// radius    of the circle
	Point p(-3, -5);					// mid-point of the circle
	Color cBlue(0,0,1);					// color     of the circle
	BresenhamCircle (p, r, cBlue);		// plot the circle

	//
    // Please, do not change below this point!
	//
	//////////////////////////////////////////////////////////////////

	manageTexture ();

	glClear      (GL_COLOR_BUFFER_BIT);
	glBindTexture(GL_TEXTURE_2D, g_TexID);	
	glEnable     (GL_TEXTURE_2D);

	glBegin     (GL_QUADS);
	glColor3f   (1, 0, 0);
	glTexCoord2f(0, 0); glVertex2f  (-g_WinWidth/2.0f, -g_WinHeight/2.0f);
	glTexCoord2f(1, 0);	glVertex2f  ( g_WinWidth/2.0f, -g_WinHeight/2.0f);
	glTexCoord2f(1, 1);	glVertex2f  ( g_WinWidth/2.0f,  g_WinHeight/2.0f);
	glTexCoord2f(0, 1);	glVertex2f  (-g_WinWidth/2.0f,  g_WinHeight/2.0f);
	glEnd       ();

	glBindTexture(GL_TEXTURE_2D, 0);
	glDisable    (GL_TEXTURE_2D);

	glFlush ();
}

// The main
int main (int argc, char **argv) {

	glutInit (&argc, argv);
	glutInitWindowSize (g_WinWidth, g_WinHeight);
    glutCreateWindow ("Computer graphics exercise 1: Bresenham (WS25/26)");

    glutReshapeFunc (reshape);		// is triggered on window size changes
    glutDisplayFunc (display);		// is triggered to redraw the viewport/display

	glutMainLoop();					// start main loop

    glDeleteTextures (1, &g_TexID); // deletes the texture

	return 0;
}
