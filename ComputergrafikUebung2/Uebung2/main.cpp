/////////////////////////////////////////////////////////////////////////////
//																									//
// Code framework for lecture computer graphics WS 2025/26 assignment 2+3	//
//																									//
// A generic class for n-dimensional coordinate vectors							//
//																									//
// (c) Georg Umlauf																			//
//																									//
/////////////////////////////////////////////////////////////////////////////


#include "Vector.h"
#include "Matrix.h"
#include "Planet.h" // Added
#include "Color.h"  // Added
#include <cmath>    // Added
#include <iostream>

// maybe you have to switch to your local include path, depending on your GLUT installation
#include "glut.h"

////////////////////////////////////////////////////////////
//
// system relevant global variables
//

// resolution of the of the main window (can be changed by the user)
int g_WinWidth = 800;
int g_WinHeight = 800;

// global variable to tune the timer interval
int g_iTimerMSecs;

//
/////////////////////////////////////////////////////////////

////////////////////////////////////////////////////////////
//
// Solar System global variables
//

// Constants for the solar system
const float SUN_RADIUS = 30.0f;
const float PLANET_RADIUS = 15.0f;
const float MOON_RADIUS = 5.0f;
const float PLANET_ORBIT_RADIUS = 200.0f;
const float MOON_ORBIT_RADIUS = 50.0f;

// Planet objects
Planet g_sun;
Planet g_planet;
Planet g_moon;

// Angles and increments
double g_fAnglePlanet = 0.0;
double g_fAngleMoon = 0.0;
double g_fAngleIncrPlanet = 0.005; // Slower planet
double g_fAngleIncrMoon = 0.02;   // Faster moon

//
/////////////////////////////////////////////////////////////

// Function to initialize our own variables
void init()
{
	// init timer interval
	g_iTimerMSecs = 10;

	// Init solar system objects [cite: 1530]
	// Sun at origin [cite: 1531]
	g_sun.setPosition(CVec2f(0.0f, 0.0f));
	g_sun.setRadius((int)SUN_RADIUS);
	g_sun.setColor(Yellow); // Assumes 'Yellow' is defined in Color.h

	// Planet on positive x-axis [cite: 1531]
	g_planet.setPosition(CVec2f(PLANET_ORBIT_RADIUS, 0.0f));
	g_planet.setRadius((int)PLANET_RADIUS);
	g_planet.setColor(Blue); // Assumes 'Blue' is defined in Color.h

	// Moon on positive x-axis relative to planet [cite: 1531]
	g_moon.setPosition(CVec2f(PLANET_ORBIT_RADIUS + MOON_ORBIT_RADIUS, 0.0f));
	g_moon.setRadius((int)MOON_RADIUS);
	g_moon.setColor(Green); // Assumes 'Green' is defined in Color.h
}

// Function to initialize the view to ortho-projection.
// Please do not change.
void initGL()
{
	glViewport(0, 0, g_WinWidth, g_WinHeight);		// Establish viewport to cover entire window.

	glMatrixMode(GL_PROJECTION);					// Start modifying the projection matrix.
	glLoadIdentity();								// Init projection matrix.
	glOrtho(-g_WinWidth / 2, g_WinWidth / 2,		// Map abstract coords directly to window coords.
		-g_WinHeight / 2, g_WinHeight / 2, 0, 1);
	glDrawBuffer(GL_BACK);							// Tell GL that we draw to the back buffer and swap ...
	// ... buffers when image is ready to avoid flickering	
	float b = 0.2f; // Darker background
	glClearColor(b, b, b, 1.0f);					// Tell which color to use to clear image
}

// Callback Function to change the window size.
// Please do not change.
void reshape(int w, int h)
{
	g_WinWidth = w;
	g_WinHeight = h;
	glViewport(0, 0, w, h);							// Establish viewport to cover entire window.

	glMatrixMode(GL_PROJECTION);					// Start modifying the projection matrix.
	glLoadIdentity();								// Reset projection matrix.
	glOrtho(-w / 2, w / 2, -h / 2, h / 2, 0, 1);	// Map abstract coords directly to window coords.

	glutPostRedisplay();
}

// timer callback function
void timer(int value)
{
	///////
	// UPDATE YOUR VARIABLES HERE ...
	//

	// Update angles for planet and moon [cite: 1532]
	g_fAnglePlanet += g_fAngleIncrPlanet;
	g_fAngleMoon += g_fAngleIncrMoon;

	//
	///////

	// the last two lines should always be
	glutPostRedisplay();
	glutTimerFunc(g_iTimerMSecs, timer, 0);	// call timer for next iteration
}

// Creates a 2x2 rotation matrix (non-homogeneous, for EXERCISE 3)
CMat2f MatRotation2D(float angle_rad) {
	CMat2f R;
	float c = cos(angle_rad);
	float s = sin(angle_rad);
	R(0, 0) = c;  R(0, 1) = -s;
	R(1, 0) = s;  R(1, 1) = c;
	return R;
}

// display callback function for EXERCISE 3
void displayExercise3(void)
{
	glClear(GL_COLOR_BUFFER_BIT);

	///////
	//
	// display your planet data of EXERCISE 3 here 
	// using the AFFINE implementation of affine maps. [cite: 1521, 1541]
	//

	// Affine maps in non-homogeneous form: x' = A * x + t
	// 1. Planet: rotation of its start position (on the x-axis) around the origin
	CMat2f R_planet = MatRotation2D((float)g_fAnglePlanet);
	CVec2f planet_start(PLANET_ORBIT_RADIUS, 0.0f);
	CVec2f planet_pos = R_planet * planet_start;
	g_planet.setPosition(planet_pos);

	// 2. Moon: rotation around an arbitrary point (the planet's center)
	//    x' = R * (x - p) + p
	CMat2f R_moon = MatRotation2D((float)g_fAngleMoon);
	CVec2f moon_start = planet_pos + CVec2f(MOON_ORBIT_RADIUS, 0.0f);
	CVec2f moon_pos = R_moon * (moon_start - planet_pos) + planet_pos;
	g_moon.setPosition(moon_pos);

	// 3. Draw all bodies [cite: 1533]
	g_sun.draw();
	g_planet.draw();
	g_moon.draw();

	//
	///////

	// In double buffer mode the last two lines should always be
	glFlush();
	glutSwapBuffers(); // swap front and back buffer
}


//
// Helper functions for Exercise 4
//

// Creates a 2D Homogeneous Translation Matrix
CMat3f MatTranslation(float tx, float ty) {
	CMat3f T = CMat3f::Identity();
	T(0, 2) = tx;
	T(1, 2) = ty;
	return T;
}

// Creates a 2D Homogeneous Rotation Matrix
CMat3f MatRotation(float angle_rad) {
	CMat3f R = CMat3f::Identity();
	float c = cos(angle_rad);
	float s = sin(angle_rad);
	R(0, 0) = c;  R(0, 1) = -s;
	R(1, 0) = s;  R(1, 1) = c;
	return R;
}

// display callback function for EXERCISE 4
void displayExercise4(void)
{
	glClear(GL_COLOR_BUFFER_BIT);

	///////
	//
	// display your planet data of EXERCISE 4 here 
	// using the HOMOGENEOUS implementation of affine maps. [cite: 1543, 1544]
	//

	CVec3f origin(0.0f, 0.0f, 1.0f); // Homogeneous origin point

	// 1. Calculate Planet's transformation
	CMat3f R_planet = MatRotation((float)g_fAnglePlanet);
	CMat3f T_planet_orbit = MatTranslation(PLANET_ORBIT_RADIUS, 0.0f);
	// Final matrix for the planet's center
	CMat3f M_planet_world = R_planet * T_planet_orbit;

	// Calculate planet's final position
	CVec3f planet_pos_hom = M_planet_world * origin;
	g_planet.setPosition(CVec2f(planet_pos_hom[0], planet_pos_hom[1]));

	// 2. Calculate Moon's transformation
	// The moon rotates around the planet's center:
	// M_moon_world = T(planet) * R(moon angle) * T(moon orbit radius)

	CMat3f R_moon = MatRotation((float)g_fAngleMoon);
	CMat3f T_moon_orbit = MatTranslation(MOON_ORBIT_RADIUS, 0.0f);
	// Moon's transformation relative to the planet
	CMat3f M_moon_local = R_moon * T_moon_orbit;

	// Final matrix for the moon's center [cite: 1546]
	// Translate the moon's local orbit to the planet's center (same motion as EXERCISE 3)
	CMat3f T_to_planet = MatTranslation(planet_pos_hom[0], planet_pos_hom[1]);
	CMat3f M_moon_world = T_to_planet * M_moon_local;

	// Calculate moon's final position
	CVec3f moon_pos_hom = M_moon_world * origin;
	g_moon.setPosition(CVec2f(moon_pos_hom[0], moon_pos_hom[1]));

	// 3. Draw all bodies
	g_sun.draw();
	g_planet.draw();
	g_moon.draw();

	//
	///////

	// In double buffer mode the last two lines should always be
	glFlush();
	glutSwapBuffers(); // swap front and back buffer
}

void keyboard(unsigned char key, int x, int y)
{
	switch (key) {
	case 'q':
	case 'Q':
		exit(0); // quit program
		break;
	case '1':
		glutDisplayFunc(displayExercise3);
		break;
	case '2':
		glutDisplayFunc(displayExercise4);
		break;
	default:
		// do nothing ...
		break;
	};
}

// The main
// Please do not change.
int main(int argc, char** argv)
{
	glutInit(&argc, argv);
	glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB);
	glutCreateWindow("Computer graphics assignment 2: 2d-Rotations (WS25/26)");
	glutReshapeWindow(g_WinWidth, g_WinHeight);

	init();	// init my variables first
	initGL();	// init the GL (i.e. view settings, ...)

	glutTimerFunc(10, timer, 0);
	glutReshapeFunc(reshape);			// is triggered on window size changes
	glutDisplayFunc(displayExercise3);	// is triggered to redraw the viewport/display
	glutKeyboardFunc(keyboard);			// is triggered on keyboard events

	// start main loop
	glutMainLoop();

	return 0;
}