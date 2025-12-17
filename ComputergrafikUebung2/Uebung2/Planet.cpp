/////////////////////////////////////////////////////////////////////////////
//
// Implementation for Planet class
//
// (c) Georg Umlauf
//
/////////////////////////////////////////////////////////////////////////////

#include "Planet.h"
// You must include the correct path to your glut.h file
#include "glut.h" 

// Implement in this method your Bresenham algorithm for circles 
void Planet::draw() const
{
	// Get planet properties
	int r = getRadius();
	CVec2f pos = getPosition();
	Color c = getColor();

	// Set the color for OpenGL
	glColor3d(c.r, c.g, c.b);

	// Helper lambda to draw all 8 symmetric points
	// This draws relative to the planet's integer-cast position
	auto plot8 = [&](int x, int y) {
		int cx = (int)pos[0];
		int cy = (int)pos[1];
		glVertex2i(cx + x, cy + y);
		glVertex2i(cx - x, cy + y);
		glVertex2i(cx + x, cy - y);
		glVertex2i(cx - x, cy - y);
		glVertex2i(cx + y, cy + x);
		glVertex2i(cx - y, cy + x);
		glVertex2i(cx + y, cy - x);
		glVertex2i(cx - y, cy - x);
		};

	int x = 0;
	int y = r;
	int d = 3 - 2 * r; // Initial decision variable

	glBegin(GL_POINTS);

	// Iterate while x <= y (covers one octant)
	while (x <= y)
	{
		plot8(x, y);

		if (d <= 0) {
			// Choose E (East)
			d = d + 4 * x + 6;
		}
		else {
			// Choose SE (South-East)
			d = d + 4 * (x - y) + 10;
			y--;
		}
		x++;
	}

	glEnd();
}