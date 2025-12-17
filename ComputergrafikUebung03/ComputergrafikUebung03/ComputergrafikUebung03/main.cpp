#pragma comment(lib, "freeglut.lib")

#include "Vector.h"
#include "Matrix.h"
#include "Color.h"  
#include <cmath>
#include <iostream>

// OpenGL Header
#include "glut.h"

#define PI 3.14159265358979323846 

// Hilfsfunktion
// Baut einen 4D Vektor, da der Konstruktor nur 3 Parameter erlaubt
CVec4f makeVec4(float x, float y, float z, float w) {
    CVec4f v;
    v[0] = x; v[1] = y; v[2] = z; v[3] = w;
    return v;
}

// Baut einen 2D Int Vektor
CVec2i makeVec2i(int x, int y) {
    CVec2i v;
    v[0] = x; v[1] = y;
    return v;
}


// Globale Variablen
const int g_iWidth = 800;
const int g_iHeight = 800;
int g_iTimerMSecs;

// Kamera
float focus;
CVec4f eyePoint;
CVec4f viewDir;
CVec4f viewUp;

// Init & Reset
void reset()
{
    focus = 300;
    // nutzen die Hilfsfunktion statt Konstruktor
    eyePoint = makeVec4(0, 0, 600, 1);
    viewDir = makeVec4(0, 0, -1, 0);
    viewUp = makeVec4(0, 1, 0, 0);
}

void init()
{
    g_iTimerMSecs = 10;
    reset();
}

void timer(int value)
{
    glutPostRedisplay();
    glutTimerFunc(g_iTimerMSecs, timer, 0);
}

void initGL()
{
    glViewport(0, 0, g_iWidth, g_iHeight);

    glMatrixMode(GL_PROJECTION);

    glLoadIdentity();

    glOrtho(-g_iWidth / 2, g_iWidth / 2, -g_iHeight / 2, g_iHeight / 2, 0, 1);

    glDrawBuffer(GL_BACK);

    glClearColor(0, 0, 0, 1);
}

// Bresenham Linie
void bhamLine(CVec2i p1, CVec2i p2, Color c)  // abgleichen mit altern breshenham
{
    glBegin(GL_POINTS);
    glColor3f(c.r, c.g, c.b);

    int realX = p1[0], realY = p1[1];
    int dx = abs(p2[0] - p1[0]);
    int dy = abs(p2[1] - p1[1]);
    int Calcdx = dx, Calcdy = dy;

    if (dx < dy) {
        int tempdx = Calcdx;
        Calcdx = Calcdy;
        Calcdy = tempdx;
    }

    int dNE = 2 * (Calcdy - Calcdx);
    int dE = 2 * Calcdy;
    int d = 2 * Calcdy - Calcdx;
    int x = 0, y = 0;

    while ((realX != p2[0] || realY != p2[1]))
    {
        glVertex2i(realX, realY);

        if (d >= 0) {
            d += dNE;
            ++x; ++y;
        }
        else {
            d += dE;
            ++x;
        }

        if (dx < dy) {
            realX = (p2[0] - p1[0] < 0) ? p1[0] - y : p1[0] + y;
            realY = (p2[1] - p1[1] < 0) ? p1[1] - x : p1[1] + x;
        }
        else {
            realX = (p2[0] - p1[0] < 0) ? p1[0] - x : p1[0] + x;
            realY = (p2[1] - p1[1] < 0) ? p1[1] - y : p1[1] + y;
        }
    }
    glVertex2i(p2[0], p2[1]);
    glEnd();
}

// Mathe Hilfsfunktionen

float normalize(CVec4f v) {
    return sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
}

// Kreuzprodukt
CVec4f multpM(CVec4f v1, CVec4f v2) {
    return makeVec4(
        v1[1] * v2[2] - v1[2] * v2[1],
        v1[2] * v2[0] - v1[0] * v2[2],
        v1[0] * v2[1] - v1[1] * v2[0],
        0.0f);
}

CVec4f xAxis() {
    return multpM(viewUp, viewDir);
}

// Aufgabe 6
// Transformations-Matrix berechnen
CMat4f getTransform(CVec4f _viewOrigin, CVec4f _viewDir, CVec4f _viewUp)
{
    CVec4f r3 = _viewDir;  // z Blickrichtung
    float len3 = normalize(_viewDir); 
	if (len3 != 0) { 
        r3[0] /= len3; 
		r3[1] /= len3; 
		r3[2] /= len3;
    }  // Normalisieren auf 1 für richtige Transformation später

	CVec4f r1 = xAxis(); // x
    float len1 = normalize(r1); 
    if (len1 != 0) { 
		r1[0] /= len1;
		r1[1] /= len1; 
		r1[2] /= len1; 
    }

    CVec4f r2 = _viewUp; // y
    float len2 = normalize(_viewUp); 
    if (len2 != 0) { r2[0] /= len2; r2[1] /= len2; r2[2] /= len2; }

    // Manuelle Matrix-Erstellung (Element für Element)  // nochmal
    CMat4f rotationT;
	rotationT(0, 0) = r1[0]; rotationT(0, 1) = r1[1]; rotationT(0, 2) = r1[2]; rotationT(0, 3) = 0;  // x
	rotationT(1, 0) = r2[0]; rotationT(1, 1) = r2[1]; rotationT(1, 2) = r2[2]; rotationT(1, 3) = 0;  // y
	rotationT(2, 0) = r3[0]; rotationT(2, 1) = r3[1]; rotationT(2, 2) = r3[2]; rotationT(2, 3) = 0;  // z
	rotationT(3, 0) = 0;     rotationT(3, 1) = 0;     rotationT(3, 2) = 0;     rotationT(3, 3) = 1;  // 0,0,0,1 für homogene Koordinatenstellung

    CVec4f transform = rotationT * _viewOrigin;  // für neues Koordinatensystem, ursprungwird durch  

    // Finale Matrix kombi aus rotation u translation
    CMat4f finalMat;
    finalMat(0, 0) = r1[0]; finalMat(0, 1) = r1[1]; finalMat(0, 2) = r1[2]; finalMat(0, 3) = -transform[0];
    finalMat(1, 0) = r2[0]; finalMat(1, 1) = r2[1]; finalMat(1, 2) = r2[2]; finalMat(1, 3) = -transform[1];
    finalMat(2, 0) = r3[0]; finalMat(2, 1) = r3[1]; finalMat(2, 2) = r3[2]; finalMat(2, 3) = -transform[2];
    finalMat(3, 0) = 0;     finalMat(3, 1) = 0;     finalMat(3, 2) = 0;     finalMat(3, 3) = 1;

    return finalMat;  // vollstädige matrix von World to View koordinaten
}

// Aufgabe 5
// Projektions-Matrix
CVec4f projectZ(float fFocus, CVec4f pView)
{
    CMat4f proj; // Standard-Konstruktor macht meist Einheitsmatrix oder Nullen

    // Da wir nicht wissen, ob CMat4f() Nullen oder 1en macht, setzen wir sicherheitshalber Identity
    proj = CMat4f::Identity();

    proj(2, 2) = 0; // z plattdrücken
	proj(3, 2) = 1.0f / -fFocus;  // je größer der Fokus, desto kleiner das objekt
	proj(3, 3) = 1; // homogene Koordinate erhalten

    // Manuelle Multiplikation
    CVec4f tmp = proj * pView;

	if (tmp[3] != 0) {  // Homogenisieren
		tmp[0] /= tmp[3]; // x
		tmp[1] /= tmp[3]; // y
    }
    tmp[2] = 0;
    tmp[3] = 1;

    return tmp;
}

CVec4f projectZallg(CMat4f transformation, float fFocus, CVec4f pWorld)
{
    return projectZ(fFocus, transformation * pWorld);
}

// Hilfsfunktionen für Homogene Koordinaten
CVec4f toHom(CVec3f v) { return makeVec4(v[0], v[1], v[2], 1); }
CVec3f fromHom(CVec4f v) { return CVec3f(v[0], v[1], v[2]); }

void drawProjektedZ(CVec3f Points[8], Color c)
{
    CVec2i p[8];
    for (int i = 0; i < 8; i++) {
        p[i] = makeVec2i((int)Points[i][0], (int)Points[i][1]);
    }

    bhamLine(p[0], p[1], c); bhamLine(p[1], p[2], c);
    bhamLine(p[2], p[3], c); bhamLine(p[3], p[0], c);
    bhamLine(p[4], p[5], c); bhamLine(p[5], p[6], c);
    bhamLine(p[6], p[7], c); bhamLine(p[7], p[4], c);
    bhamLine(p[0], p[4], c); bhamLine(p[1], p[5], c);
    bhamLine(p[2], p[6], c); bhamLine(p[3], p[7], c);
}

void drawQuader(CVec3f Cuboid[8], float fFocus, Color c)
{
    CVec3f points[8];
    CMat4f M = getTransform(eyePoint, viewDir, viewUp);

    for (int i = 0; i < 8; i++)
    {
        CVec4f hom = toHom(Cuboid[i]);
        CVec4f proj = projectZallg(M, fFocus, hom);
        points[i] = fromHom(proj);
    }
    drawProjektedZ(points, c);
}

void display(void)
{
    glClear(GL_COLOR_BUFFER_BIT);

    CVec3f cub[8];
    // Quader 1 Definition - CVec3f(x,y,z) ist erlaubt laut Header!
    cub[0] = CVec3f(20, 10, 20);   cub[1] = CVec3f(20, 170, 20);
    cub[2] = CVec3f(190, 170, 20); cub[3] = CVec3f(190, 10, 20);
    cub[4] = CVec3f(20, 10, -30);  cub[5] = CVec3f(20, 170, -30);
    cub[6] = CVec3f(190, 170, -30); cub[7] = CVec3f(190, 10, -30);

    drawQuader(cub, focus, Color(1.0f, 1.0f, .35f));

    glFlush();
    glutSwapBuffers();
}

// Rotations-Matrix manuell füllen
CMat4f rotation(char axis, float w)
{
    w = w * PI / 180.0f;  // Konvertiere Winkel von Grad nach Radiant für Trigonometriefunktionen
    float c = cos(w);           // Kosinus des Winkels
    float s = sin(w);           // Sinus des Winkels

    CMat4f R = CMat4f::Identity(); // Starte mit Identitätsmatrix

    if (axis == 'x' || axis == 'X') {   // Drehung um x-Achse
        R(1, 1) = c; R(1, 2) = -s;
        R(2, 1) = s; R(2, 2) = c;
    }
    else if (axis == 'y' || axis == 'Y') {   // Drehung um y-Achse
        R(0, 0) = c; R(0, 2) = s;
        R(2, 0) = -s; R(2, 2) = c;
    }
    else {   // Drehung um z-Achse
        R(0, 0) = c; R(0, 1) = -s;
        R(1, 0) = s; R(1, 1) = c;
    }
    return R;
}

void generalTransformation(CMat4f transMat)
{
    eyePoint = transMat * eyePoint;
    viewDir = transMat * viewDir;
    viewUp = transMat * viewUp;
}

// Hilfsfunktion: Rotiert Vektor v um Achse axis
CVec4f rotateVec(CVec4f v, CVec4f axis, float angleDeg) {
    float rad = angleDeg * PI / 180.0f;
    float c = cos(rad);
    float s = sin(rad);

    // Kreuzprodukt berechnen (axis x v)
    CVec4f cross = multpM(axis, v);

    // Rodrigues Formel (vereinfacht für orthogonale Vektoren, was hier der Fall ist):
    // v_neu = v * cos(w) + (axis x v) * sin(w)
    CVec4f result;
    for (int i = 0; i < 3; i++) {
        result[i] = v[i] * c + cross[i] * s;
    }
    result[3] = v[3]; // w beibehalten (meistens 0 für Richtungen)
    return result;
}

void keyboard(unsigned char key, int x, int y)
{
    float angle = 5.0f;
    float focusStep = 20.0f;
    float moveStep = 10.0f;

    switch (key)
    {
    case 'q': case 'Q': exit(0); break;

    case 'f': if (focus > 40) focus -= focusStep; break;
    case 'F': focus += focusStep; break;

    case 'x': generalTransformation(rotation('x', -angle)); break;
    case 'X': generalTransformation(rotation('x', angle)); break;
    case 'y': generalTransformation(rotation('y', -angle)); break;
    case 'Y': generalTransformation(rotation('y', angle)); break;
    case 'z': generalTransformation(rotation('z', -angle)); break;
    case 'Z': generalTransformation(rotation('z', angle)); break;
/*WRONG*/
        // View-Rotation (um EIGENE VIEW-Achsen) - Aufgabe 7c
         // A/a: Drehung um View Direction (ViewDir/Zv-Achse)
    // View-Rotation (um EIGENE VIEW-Achsen) - Aufgabe 7c

        // A/a: Drehung um View Direction (Rollen)
        // Achse: viewDir. Wir rotieren den viewUp Vektor.
    case 'a':
        viewUp = rotateVec(viewUp, viewDir, -angle);
        break;
    case 'A':
        viewUp = rotateVec(viewUp, viewDir, angle);
        break;

        // B/b: Drehung um View Up (Gieren / Yaw)
        // Achse: viewUp. Wir rotieren den viewDir Vektor.
    case 'b':
        viewDir = rotateVec(viewDir, viewUp, -angle);
        break;
    case 'B':
        viewDir = rotateVec(viewDir, viewUp, angle);
        break;

        // C/c: Drehung um View Left/Side (Nicken / Pitch)
        // Achse: Das Kreuzprodukt aus viewUp und viewDir (Seitwärts-Vektor)
    case 'c':
    case 'C':
    {
        float ang = (key == 'C') ? angle : -angle;
        CVec4f sideAxis = multpM(viewUp, viewDir); // Unsere lokale X-Achse

        // Normalisieren der Achse zur Sicherheit
        float len = normalize(sideAxis);
        if (len != 0) { sideAxis[0] /= len; sideAxis[1] /= len; sideAxis[2] /= len; }

        // Beide Vektoren müssen um die Seiten-Achse rotiert werden
        viewUp = rotateVec(viewUp, sideAxis, ang);
        viewDir = rotateVec(viewDir, sideAxis, ang);
    }
    break;

/*WRONG*/
        // Reset - Aufgabe 7e
    case 'r': case 'R': reset(); break;

        // Translation entlang WORLD-Achsen (U, V, W) - Aufgabe 7d
    case 'u': eyePoint[0] -= moveStep; break; // U/u: Xw-Achse
    case 'U': eyePoint[0] += moveStep; break;
    case 'v': eyePoint[1] -= moveStep; break; // V/v: Yw-Achse
    case 'V': eyePoint[1] += moveStep; break;
    case 'w': eyePoint[2] -= moveStep; break; // W/w: Zw-Achse
    case 'W': eyePoint[2] += moveStep; break;
    }
    // Nach jeder Tastenreaktion muss neu gezeichnet werden
    glutPostRedisplay();
}

int main(int argc, char** argv)
{
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB);
    glutCreateWindow("Uebung 3 - 3D Projektion");

    init();
    initGL();

    glutTimerFunc(10, timer, 0);
    glutKeyboardFunc(keyboard);
    glutDisplayFunc(display);
    glutReshapeWindow(800, 800);

    glutMainLoop();

    return 0;
}