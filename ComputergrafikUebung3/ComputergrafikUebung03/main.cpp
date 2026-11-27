#pragma comment(lib, "freeglut.lib")

#include "Vector.h"
#include "Matrix.h"
#include "Color.h"  
#include <cmath>
#include <iostream>

// OpenGL Header
#include "glut.h"

#define PI 3.14159265358979323846 


// Baut einen 4D Vektor, da dein Konstruktor nur 3 Parameter erlaubt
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
    // Wir nutzen unsere Hilfsfunktion statt Konstruktor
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
// Ersetze die alte bhamLine hiermit:
void bhamLine(CVec2i p1, CVec2i p2, Color c)
{
    glBegin(GL_POINTS);
    glColor3f(c.r, c.g, c.b);

    int x0 = p1[0];
    int y0 = p1[1];
    int x1 = p2[0];
    int y1 = p2[1];

    int dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1;
    int dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1;
    int err = dx + dy, e2;

    while (true) {
        glVertex2i(x0, y0);
        if (x0 == x1 && y0 == y1) break;
        e2 = 2 * err;
        if (e2 >= dy) { err += dy; x0 += sx; }
        if (e2 <= dx) { err += dx; y0 += sy; }
    }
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

// Transformations-Matrix berechnen
CMat4f getTransform(CVec4f _viewOrigin, CVec4f _viewDir, CVec4f _viewUp)
{
    // View coordinate system (lecture §3.6): the camera looks along the NEGATIVE z-axis.
    // r1 = right, r2 = up, r3 = -viewDir; orthonormal and right-handed.
    CVec4f d = _viewDir;
    float lenD = normalize(d); if (lenD != 0) { d[0] /= lenD; d[1] /= lenD; d[2] /= lenD; }
    CVec4f r3 = makeVec4(-d[0], -d[1], -d[2], 0.0f);
    CVec4f r1 = multpM(d, _viewUp);           // right = viewDir x viewUp
    float len1 = normalize(r1); if (len1 != 0) { r1[0] /= len1; r1[1] /= len1; r1[2] /= len1; }
    CVec4f r2 = multpM(r3, r1);               // re-orthogonalized up = r3 x r1
    CMat4f rotationT;
    rotationT(0, 0) = r1[0]; rotationT(0, 1) = r1[1]; rotationT(0, 2) = r1[2]; rotationT(0, 3) = 0;
    rotationT(1, 0) = r2[0]; rotationT(1, 1) = r2[1]; rotationT(1, 2) = r2[2]; rotationT(1, 3) = 0;
    rotationT(2, 0) = r3[0]; rotationT(2, 1) = r3[1]; rotationT(2, 2) = r3[2]; rotationT(2, 3) = 0;
    rotationT(3, 0) = 0;     rotationT(3, 1) = 0;     rotationT(3, 2) = 0;     rotationT(3, 3) = 1;

    CVec4f transform = rotationT * _viewOrigin;

    // Finale Matrix
    CMat4f finalMat;
    finalMat(0, 0) = r1[0]; finalMat(0, 1) = r1[1]; finalMat(0, 2) = r1[2]; finalMat(0, 3) = -transform[0];
    finalMat(1, 0) = r2[0]; finalMat(1, 1) = r2[1]; finalMat(1, 2) = r2[2]; finalMat(1, 3) = -transform[1];
    finalMat(2, 0) = r3[0]; finalMat(2, 1) = r3[1]; finalMat(2, 2) = r3[2]; finalMat(2, 3) = -transform[2];
    finalMat(3, 0) = 0;     finalMat(3, 1) = 0;     finalMat(3, 2) = 0;     finalMat(3, 3) = 1;

    return finalMat;
}

// Projektions-Matrix
CVec4f projectZ(float fFocus, CVec4f pView)
{
    CMat4f proj; // Standard-Konstruktor macht meist Einheitsmatrix oder Nullen

    // Da wir nicht wissen, ob CMat4f() Nullen oder 1en macht, setzen wir sicherheitshalber Identity
    proj = CMat4f::Identity();

    proj(2, 2) = 0; // z plattdrücken
    proj(3, 2) = 1.0f / -fFocus;
    proj(3, 3) = 1;

    // Manuelle Multiplikation
    CVec4f tmp = proj * pView;

    if (tmp[3] <= 0.0001f) {
        // point lies at or behind the center of projection -> not visible
        tmp[0] = 1e6f;
        tmp[1] = 1e6f;
    }
    else {
        tmp[0] /= tmp[3];
        tmp[1] /= tmp[3];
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

// Ersetze die alte drawProjektedZ hiermit:
void drawProjektedZ(CVec3f Points[8], Color c)
{
    CVec2i p[8];
    bool valid[8]; // Merken, ob der Punkt zeichenbar ist

    for (int i = 0; i < 8; i++) {
        p[i] = makeVec2i((int)Points[i][0], (int)Points[i][1]);

        // Sicherheits-Check: Ist der Punkt komplett "out of bounds"?
        // Das passiert bei Division durch fast Null. 
        // Wir ignorieren alles, was weit außerhalb des Fensters (800x800) liegt.
        // Limit hier +/- 4000 (5-fache Fenstergröße), um sicherzugehen.
        if (abs(p[i][0]) > 4000 || abs(p[i][1]) > 4000) {
            valid[i] = false;
        }
        else {
            valid[i] = true;
        }
    }

    // Nur zeichnen, wenn BEIDE Punkte gültig sind
    // Boden
    if (valid[0] && valid[1]) bhamLine(p[0], p[1], c);
    if (valid[1] && valid[2]) bhamLine(p[1], p[2], c);
    if (valid[2] && valid[3]) bhamLine(p[2], p[3], c);
    if (valid[3] && valid[0]) bhamLine(p[3], p[0], c);

    // Decke
    if (valid[4] && valid[5]) bhamLine(p[4], p[5], c);
    if (valid[5] && valid[6]) bhamLine(p[5], p[6], c);
    if (valid[6] && valid[7]) bhamLine(p[6], p[7], c);
    if (valid[7] && valid[4]) bhamLine(p[7], p[4], c);

    // Verbindungen
    if (valid[0] && valid[4]) bhamLine(p[0], p[4], c);
    if (valid[1] && valid[5]) bhamLine(p[1], p[5], c);
    if (valid[2] && valid[6]) bhamLine(p[2], p[6], c);
    if (valid[3] && valid[7]) bhamLine(p[3], p[7], c);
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
    // würfel 1
    CVec3f cub[8];
    // Quader 1 Definition - Eckpunkt cub[0] liegt jetzt im Ursprung (0,0,0)
    cub[0] = CVec3f(0, 0, 0);
    cub[1] = CVec3f(0, 160, 0);
    cub[2] = CVec3f(170, 160, 0);
    cub[3] = CVec3f(170, 0, 0);

    cub[4] = CVec3f(0, 0, -50);
    cub[5] = CVec3f(0, 160, -50);
    cub[6] = CVec3f(170, 160, -50);
    cub[7] = CVec3f(170, 0, -50);

    drawQuader(cub, focus, Color(1.0f, 1.0f, .35f)); // Gelb
    // würfel 2
    CVec3f cub2[8];
    float shiftX = -250.0f;
    cub2[0] = CVec3f(20 + shiftX, 10, 20);   cub2[1] = CVec3f(20 + shiftX, 170, 20);
    cub2[2] = CVec3f(190 + shiftX, 170, 20); cub2[3] = CVec3f(190 + shiftX, 10, 20);
    cub2[4] = CVec3f(20 + shiftX, 10, -30);  cub2[5] = CVec3f(20 + shiftX, 170, -30);
    cub2[6] = CVec3f(190 + shiftX, 170, -30); cub2[7] = CVec3f(190 + shiftX, 10, -30);

    drawQuader(cub2, focus, Color(1.0f, 0.2f, 0.2f)); // Rot

    CVec3f cub3[8];
    float shiftX2 = 250.0f;
    float shiftZ2 = -200.0f; // Weiter weg -> muss kleiner erscheinen!

    cub3[0] = CVec3f(20 + shiftX2, 10, 20 + shiftZ2);   cub3[1] = CVec3f(20 + shiftX2, 170, 20 + shiftZ2);
    cub3[2] = CVec3f(190 + shiftX2, 170, 20 + shiftZ2); cub3[3] = CVec3f(190 + shiftX2, 10, 20 + shiftZ2);
    cub3[4] = CVec3f(20 + shiftX2, 10, -30 + shiftZ2);  cub3[5] = CVec3f(20 + shiftX2, 170, -30 + shiftZ2);
    cub3[6] = CVec3f(190 + shiftX2, 170, -30 + shiftZ2); cub3[7] = CVec3f(190 + shiftX2, 10, -30 + shiftZ2);

    drawQuader(cub3, focus, Color(0.2f, 0.5f, 1.0f)); // Blau

    // würfel 3


    glFlush();
    glutSwapBuffers();
}

// Rotations-Matrix manuell füllen
CMat4f rotation(char axis, float w)
{
    w = w * 3.14159f / 180.0f;
    float c = cos(w);
    float s = sin(w);

    CMat4f R = CMat4f::Identity();

    if (axis == 'x' || axis == 'X') {
        R(1, 1) = c; R(1, 2) = -s;
        R(2, 1) = s; R(2, 2) = c;
    }
    else if (axis == 'y' || axis == 'Y') {
        R(0, 0) = c; R(0, 2) = s;
        R(2, 0) = -s; R(2, 2) = c;
    }
    else { // Z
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

// NEW
CMat4f axisRotation(CVec4f v, float w)
{
    // 1. Winkel in Bogenmaß
    w = w * PI / 180.0f;
    float c = cos(w);
    float s = sin(w);
    float t = 1.0f - c;

    // 2. Achse v muss normalisiert sein (Länge 1)
    float len = sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
    float x = v[0] / len;
    float y = v[1] / len;
    float z = v[2] / len;

    // 3. Die allgemeine Rotationsmatrix (Rodrigues-Formel)
    CMat4f R;

    // Erste Zeile
    R(0, 0) = t * x * x + c;
    R(0, 1) = t * x * y - s * z;
    R(0, 2) = t * x * z + s * y;
    R(0, 3) = 0;
    // Zweite Zeile
    R(1, 0) = t * x * y + s * z;
    R(1, 1) = t * y * y + c;
    R(1, 2) = t * y * z - s * x;
    R(1, 3) = 0;
    // Dritte Zeile
    R(2, 0) = t * x * z - s * y;
    R(2, 1) = t * y * z + s * x;
    R(2, 2) = t * z * z + c;
    R(2, 3) = 0;
    // Vierte Zeile
    R(3, 0) = 0;
    R(3, 1) = 0;
    R(3, 2) = 0;
    R(3, 3) = 1;

    return R;
}

void keyboard(unsigned char key, int x, int y)
{
    float angle = 5.0f;
    float focusStep = 20.0f;
    float moveStep = 10.0f;

    // Hilfsvariable für die Rotationsachse bei C
    CVec4f viewLeft;

    switch (key)
    {
    case 'q': case 'Q': exit(0); break;

    case 'f': if (focus > 40) focus -= focusStep; break;
    case 'F': focus += focusStep; break;

        // --- WELT-ROTATION (Bleibt wie vorher, nutzt globale Achsen) ---
    case 'x': generalTransformation(rotation('x', -angle)); break;
    case 'X': generalTransformation(rotation('x', angle)); break;
    case 'y': generalTransformation(rotation('y', -angle)); break;
    case 'Y': generalTransformation(rotation('y', angle)); break;
    case 'z': generalTransformation(rotation('z', -angle)); break;
    case 'Z': generalTransformation(rotation('z', angle)); break;

        // --- KAMERA-EIGEN-ROTATION (Aufgabe 7c) ---
        // Uses the axisRotation Matrix function (Affine Transformation for General Case)

        // A/a: Rollen um die EIGENE Blickrichtung (viewDir ist die Achse)
        // Wir drehen nur viewUp, viewDir bleibt gleich (da es die Achse ist)
    case 'a': viewUp = axisRotation(viewDir, -angle) * viewUp; break;
    case 'A': viewUp = axisRotation(viewDir, angle) * viewUp;  break;

        // B/b: Gieren um den EIGENEN Oben-Vektor (viewUp ist die Achse)
        // Wir drehen nur viewDir, viewUp bleibt gleich
    case 'b': viewDir = axisRotation(viewUp, -angle) * viewDir; break;
    case 'B': viewDir = axisRotation(viewUp, angle) * viewDir;  break;

        // C/c: Nicken um die EIGENE Seiten-Achse (Kreuzprodukt aus Up und Dir)
        // Hier müssen BEIDE Vektoren gedreht werden, da wir um die X-Achse der Kamera drehen
    case 'c':
        viewLeft = xAxis(); // Berechne aktuelle lokale X-Achse
        viewUp = axisRotation(viewLeft, -angle) * viewUp;
        viewDir = axisRotation(viewLeft, -angle) * viewDir;
        break;
    case 'C':
        viewLeft = xAxis();
        viewUp = axisRotation(viewLeft, angle) * viewUp;
        viewDir = axisRotation(viewLeft, angle) * viewDir;
        break;

    case 'r': case 'R': reset(); break;

    case 'u': eyePoint[0] -= moveStep; break;
    case 'U': eyePoint[0] += moveStep; break;
    case 'v': eyePoint[1] -= moveStep; break;
    case 'V': eyePoint[1] += moveStep; break;
    case 'w': eyePoint[2] -= moveStep; break;
    case 'W': eyePoint[2] += moveStep; break;
    }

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