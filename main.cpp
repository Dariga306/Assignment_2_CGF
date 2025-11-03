#include <GL/glut.h>
#include <cmath>
#include <vector>
#include <cstdlib>
#include <ctime>

int width = 500, height = 500;

int mainWindow, subWindow, secondWindow;

float bgColorR = 0.0f, bgColorG = 0.0f, bgColorB = 0.5f;
float ellipseR = 1.0f, ellipseG = 0.0f, ellipseB = 0.0f;
float shapeR = 1.0f, shapeG = 1.0f, shapeB = 1.0f;
float squareR = 1.0f, squareG = 1.0f, squareB = 1.0f;

float squareAngle = 0.0f;
float triangleAngle = 0.0f;
float circleScale = 1.0f;
bool growing = true;
bool animationOn = true;

struct BreathingCircle {
    float x, y;
    float r, g, b;
    float scale;
    bool growing;
};
std::vector<BreathingCircle> circles;

void displayMain() {
    glClearColor(0.0, 0.0, 0.0, 1.0);
    glClear(GL_COLOR_BUFFER_BIT);

    glPushMatrix();
        glRotatef(squareAngle, 0.0f, 0.0f, 1.0f);
        glColor3f(squareR, squareG, squareB);
        glBegin(GL_QUADS);
            glVertex2f(-0.5f, -0.5f);
            glVertex2f( 0.5f, -0.5f);
            glVertex2f( 0.5f,  0.5f);
            glVertex2f(-0.5f,  0.5f);
        glEnd();
    glPopMatrix();

    for (auto &c : circles) {
        glPushMatrix();
            glTranslatef(c.x, c.y, 0.0f);
            glScalef(c.scale, c.scale, 1.0f);
            glColor3f(c.r, c.g, c.b);
            glBegin(GL_POLYGON);
            for (int i = 0; i < 360; i++) {
                float angle = i * 3.14159f / 180.0f;
                glVertex2f(0.1f * cos(angle), 0.1f * sin(angle));
            }
            glEnd();
        glPopMatrix();
    }

    glutSwapBuffers();
}

void displaySub() {
    glClearColor(bgColorR, bgColorG, bgColorB, 1.0);
    glClear(GL_COLOR_BUFFER_BIT);

    glColor3f(ellipseR, ellipseG, ellipseB);
    glBegin(GL_POLYGON);
    for (int i = 0; i < 360; i++) {
        float angle = i * 3.14159f / 180.0f;
        glVertex2f(0.8f * cos(angle), 0.4f * sin(angle));
    }
    glEnd();

    glutSwapBuffers();
}

void displaySecond() {
    glClearColor(0.2, 0.2, 0.2, 1.0);
    glClear(GL_COLOR_BUFFER_BIT);

    glColor3f(shapeR, shapeG, shapeB);

    glPushMatrix();
        glTranslatef(-0.4f, 0.0f, 0.0f);
        glScalef(circleScale, circleScale, 1.0f);
        glBegin(GL_POLYGON);
        for (int i = 0; i < 360; i++) {
            float angle = i * 3.14159f / 180.0f;
            glVertex2f(0.3f * cos(angle), 0.3f * sin(angle));
        }
        glEnd();
    glPopMatrix();

    glPushMatrix();
        glTranslatef(0.6f, 0.0f, 0.0f);
        glRotatef(triangleAngle, 0.0f, 0.0f, 1.0f);
        glBegin(GL_TRIANGLES);
            glVertex2f(-0.2f, -0.3f);
            glVertex2f( 0.2f, -0.3f);
            glVertex2f( 0.0f,  0.3f);
        glEnd();
    glPopMatrix();

    glutSwapBuffers();
}

void subMenuHandler(int option) {
    switch (option) {
        case 1: bgColorR = 1.0f; bgColorG = 0.0f; bgColorB = 0.0f; ellipseR = ellipseG = ellipseB = 1.0f; break;
        case 2: bgColorR = 0.0f; bgColorG = 1.0f; bgColorB = 0.0f; ellipseR = ellipseG = ellipseB = 0.0f; break;
        case 3: bgColorR = 0.0f; bgColorG = 0.0f; bgColorB = 1.0f; ellipseR = 1.0f; ellipseG = 1.0f; ellipseB = 0.0f; break;
    }
    glutPostRedisplay();
}

void keyboardSecond(unsigned char key, int, int) {
    switch (key) {
        case 'r': shapeR = 1.0f; shapeG = 0.0f; shapeB = 0.0f; break;
        case 'g': shapeR = 0.0f; shapeG = 1.0f; shapeB = 0.0f; break;
        case 'b': shapeR = 0.0f; shapeG = 0.0f; shapeB = 1.0f; break;
        case 'y': shapeR = 1.0f; shapeG = 1.0f; shapeB = 0.0f; break;
        case 'o': shapeR = 1.0f; shapeG = 0.5f; shapeB = 0.0f; break;
        case 'p': shapeR = 0.5f; shapeG = 0.0f; shapeB = 0.5f; break;
        case 'w': shapeR = 1.0f; shapeG = 1.0f; shapeB = 1.0f; break;
    }
    glutPostRedisplay();
}

void idleFunc() {
    if (animationOn) {
        squareAngle += 0.1f;
        if (squareAngle > 360.0f) squareAngle -= 360.0f;

        triangleAngle -= 0.2f;
        if (triangleAngle < -360.0f) triangleAngle += 360.0f;

        if (growing) {
            circleScale += 0.001f;
            if (circleScale >= 1.3f) growing = false;
        } else {
            circleScale -= 0.001f;
            if (circleScale <= 0.7f) growing = true;
        }

        for (auto &c : circles) {
            if (c.growing) {
                c.scale += 0.002f;
                if (c.scale >= 1.5f) c.growing = false;
            } else {
                c.scale -= 0.002f;
                if (c.scale <= 0.5f) c.growing = true;
            }
        }
    }

    glutSetWindow(mainWindow); glutPostRedisplay();
    glutSetWindow(secondWindow); glutPostRedisplay();
}

void mainMenuHandler(int option) {
    switch (option) {
        case 1: animationOn = false; break;
        case 2: animationOn = true; break;
        case 3: squareR = 1.0f; squareG = 1.0f; squareB = 1.0f; break;
        case 4: squareR = 1.0f; squareG = 0.0f; squareB = 0.0f; break;
        case 5: squareR = 0.0f; squareG = 1.0f; squareB = 0.0f; break;
    }
    glutPostRedisplay();
}

void mouseMain(int button, int state, int x, int y) {
    if (button == GLUT_LEFT_BUTTON && state == GLUT_DOWN) {
        float glX = (float)(x - width/2) / (width/2);
        float glY = (float)(height/2 - y) / (height/2);

        float r = (rand() % 100) / 100.0f;
        float g = (rand() % 100) / 100.0f;
        float b = (rand() % 100) / 100.0f;

        circles.push_back({glX, glY, r, g, b, 1.0f, true});
    }
}

int main(int argc, char** argv) {
    srand(time(NULL));
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB);

    glutInitWindowSize(width, height);
    glutInitWindowPosition(100, 100);
    mainWindow = glutCreateWindow("Main Window - Rotating Square + Click Circles");
    glutDisplayFunc(displayMain);
    glutMouseFunc(mouseMain);

    subWindow = glutCreateSubWindow(mainWindow, 150, 150, 200, 200);
    glutDisplayFunc(displaySub);

    glutCreateMenu(subMenuHandler);
    glutAddMenuEntry("Red Background", 1);
    glutAddMenuEntry("Green Background", 2);
    glutAddMenuEntry("Blue Background", 3);
    glutAttachMenu(GLUT_RIGHT_BUTTON);

    glutInitWindowPosition(700, 100);
    glutInitWindowSize(400, 400);
    secondWindow = glutCreateWindow("Window 2 - Animated Circle & Triangle");
    glutDisplayFunc(displaySecond);
    glutKeyboardFunc(keyboardSecond);

    glutIdleFunc(idleFunc);

    glutSetWindow(mainWindow);
    int colorMenu = glutCreateMenu(mainMenuHandler);
    glutAddMenuEntry("White", 3);
    glutAddMenuEntry("Red", 4);
    glutAddMenuEntry("Green", 5);

    glutCreateMenu(mainMenuHandler);
    glutAddMenuEntry("Stop Animation", 1);
    glutAddMenuEntry("Start Animation", 2);
    glutAddSubMenu("Square Colors", colorMenu);
    glutAttachMenu(GLUT_RIGHT_BUTTON);

    glutMainLoop();
    return 0;
}
