#include <GL/glew.h>
#include <GL/glut.h>
#include <iostream>
#include <cmath>
#include <vector>

int winW = 800, winH = 800;

GLuint programID = 0;
GLuint vboPos = 0, vboCol = 0, ebo = 0;
GLuint vao = 0;
GLint uniTransform = -1;

enum Mode { MODE_SCALE = 1, MODE_ROTATE = 2, MODE_TRANSLATE = 3 };
int currentMode = MODE_SCALE;

float scaleX = 1.0f, scaleY = 1.0f, scaleZ = 1.0f;
float rotX = 0.0f, rotY = 0.0f, rotZ = 0.0f; 
float transX = 0.0f, transY = 0.0f, transZ = 0.0f;

float deltaScale = 0.1f;
float deltaRotate = 5.0f;     
float deltaTranslate = 0.1f;

const char* vertexShaderSrc = R"(
#version 120
attribute vec3 position;
attribute vec3 color;
uniform mat4 transform;
varying vec3 vColor;
void main() {
    // Apply model transform (no camera/projection per assignment)
    gl_Position = transform * vec4(position, 1.0);
    vColor = color;
}
)";

const char* fragmentShaderSrc = R"(
#version 120
varying vec3 vColor;
void main() {
    gl_FragColor = vec4(vColor, 1.0);
}
)";

GLuint compileShader(GLenum type, const char* src) {
    GLuint s = glCreateShader(type);
    glShaderSource(s, 1, &src, nullptr);
    glCompileShader(s);
    GLint ok = 0;
    glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char buf[1024];
        glGetShaderInfoLog(s, sizeof(buf), nullptr, buf);
        std::cerr << "Shader compile error:\n" << buf << std::endl;
        exit(1);
    }
    return s;
}

GLuint linkProgram(GLuint vs, GLuint fs) {
    GLuint p = glCreateProgram();
    glAttachShader(p, vs);
    glAttachShader(p, fs);
    glBindAttribLocation(p, 0, "position");
    glBindAttribLocation(p, 1, "color");
    glLinkProgram(p);
    GLint ok = 0;
    glGetProgramiv(p, GL_LINK_STATUS, &ok);
    if (!ok) {
        char buf[1024];
        glGetProgramInfoLog(p, sizeof(buf), nullptr, buf);
        std::cerr << "Program link error:\n" << buf << std::endl;
        exit(1);
    }
    return p;
}

struct Mat4 {
    float m[16];
    Mat4() { for (int i=0;i<16;i++) m[i]=0.0f; }
    static Mat4 identity() {
        Mat4 r; r.m[0]=r.m[5]=r.m[10]=r.m[15]=1.0f; return r;
    }
    static Mat4 translate(float x,float y,float z) {
        Mat4 r = Mat4::identity();
        r.m[12] = x; r.m[13] = y; r.m[14] = z;
        return r;
    }
    static Mat4 scale(float x,float y,float z) {
        Mat4 r; r.m[0]=x; r.m[5]=y; r.m[10]=z; r.m[15]=1.0f; return r;
    }
    static Mat4 rotateX(float deg) {
        float a = deg * 3.14159265f/180.0f;
        float c = cosf(a), s = sinf(a);
        Mat4 r = Mat4::identity();
        r.m[5]=c; r.m[6]=s;
        r.m[9]=-s; r.m[10]=c;
        return r;
    }
    static Mat4 rotateY(float deg) {
        float a = deg * 3.14159265f/180.0f;
        float c = cosf(a), s = sinf(a);
        Mat4 r = Mat4::identity();
        r.m[0]=c; r.m[2]=-s;
        r.m[8]=s; r.m[10]=c;
        return r;
    }
    static Mat4 rotateZ(float deg) {
        float a = deg * 3.14159265f/180.0f;
        float c = cosf(a), s = sinf(a);
        Mat4 r = Mat4::identity();
        r.m[0]=c; r.m[1]=s;
        r.m[4]=-s; r.m[5]=c;
        return r;
    }
    Mat4 operator*(const Mat4& b) const {
        Mat4 r;
        for (int row=0; row<4; ++row) {
            for (int col=0; col<4; ++col) {
                float sum=0.0f;
                for (int k=0;k<4;++k) {
                    sum += m[k*4 + row] * b.m[col*4 + k];
                }
                r.m[col*4 + row] = sum;
            }
        }
        return r;
    }
};


static const GLfloat positions[] = {
    -0.5f, -0.5f, -0.5f, 
     0.5f, -0.5f, -0.5f, 
     0.5f,  0.5f, -0.5f,
    -0.5f,  0.5f, -0.5f, 
    -0.5f, -0.5f,  0.5f,  
     0.5f, -0.5f,  0.5f, 
     0.5f,  0.5f,  0.5f,  
    -0.5f,  0.5f,  0.5f   
};

static const GLfloat colors[] = {
    1.0f, 0.0f, 0.0f,
    0.0f, 1.0f, 0.0f,
    0.0f, 0.0f, 1.0f, 
    1.0f, 1.0f, 0.0f, 
    1.0f, 0.0f, 1.0f,
    0.0f, 1.0f, 1.0f, 
    1.0f, 0.5f, 0.0f, 
    0.5f, 0.0f, 0.5f 
};

static const GLushort indices[] = {
    4,5,6, 4,6,7,
    0,2,1, 0,3,2,
    0,4,7, 0,7,3,
    1,2,6, 1,6,5,
    3,7,6, 3,6,2,
    0,1,5, 0,5,4
};

void setupGeometry() {
    GLuint vs = compileShader(GL_VERTEX_SHADER, vertexShaderSrc);
    GLuint fs = compileShader(GL_FRAGMENT_SHADER, fragmentShaderSrc);
    programID = linkProgram(vs, fs);

    glDeleteShader(vs);
    glDeleteShader(fs);


    uniTransform = glGetUniformLocation(programID, "transform");

    glGenBuffers(1, &vboPos);
    glBindBuffer(GL_ARRAY_BUFFER, vboPos);
    glBufferData(GL_ARRAY_BUFFER, sizeof(positions), positions, GL_STATIC_DRAW);

    glGenBuffers(1, &vboCol);
    glBindBuffer(GL_ARRAY_BUFFER, vboCol);
    glBufferData(GL_ARRAY_BUFFER, sizeof(colors), colors, GL_STATIC_DRAW);

    glGenBuffers(1, &ebo);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
}

Mat4 buildTransform() {
    Mat4 S = Mat4::scale(scaleX, scaleY, scaleZ);

    Mat4 RX = Mat4::rotateX(rotX);
    Mat4 RY = Mat4::rotateY(rotY);
    Mat4 RZ = Mat4::rotateZ(rotZ);
    Mat4 R = RZ * (RY * RX);

    Mat4 T = Mat4::translate(transX, transY, transZ);

    Mat4 M = T * (R * S);
    return M;
}
void display() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glUseProgram(programID);

    Mat4 M = buildTransform();
    glUniformMatrix4fv(uniTransform, 1, GL_FALSE, M.m);

    glBindBuffer(GL_ARRAY_BUFFER, vboPos);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, (void*)0);

    glBindBuffer(GL_ARRAY_BUFFER, vboCol);
    glEnableVertexAttribArray(1); // color
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 0, (void*)0);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);

    glDrawElements(GL_TRIANGLES, sizeof(indices)/sizeof(GLushort), GL_UNSIGNED_SHORT, (void*)0);

    glDisableVertexAttribArray(0);
    glDisableVertexAttribArray(1);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
    glUseProgram(0);

    glutSwapBuffers();
}

void keyboard(unsigned char key, int x, int y) {
    switch (key) {
        case 'x':
            if (currentMode == MODE_SCALE) scaleX = std::max(0.01f, scaleX - deltaScale);
            else if (currentMode == MODE_ROTATE) rotX -= deltaRotate;
            else if (currentMode == MODE_TRANSLATE) transX -= deltaTranslate;
            break;
        case 'X':
            if (currentMode == MODE_SCALE) scaleX += deltaScale;
            else if (currentMode == MODE_ROTATE) rotX += deltaRotate;
            else if (currentMode == MODE_TRANSLATE) transX += deltaTranslate;
            break;

        case 'y':
            if (currentMode == MODE_SCALE) scaleY = std::max(0.01f, scaleY - deltaScale);
            else if (currentMode == MODE_ROTATE) rotY -= deltaRotate;
            else if (currentMode == MODE_TRANSLATE) transY -= deltaTranslate;
            break;
        case 'Y':
            if (currentMode == MODE_SCALE) scaleY += deltaScale;
            else if (currentMode == MODE_ROTATE) rotY += deltaRotate;
            else if (currentMode == MODE_TRANSLATE) transY += deltaTranslate;
            break;

        case 'z':
            if (currentMode == MODE_SCALE) scaleZ = std::max(0.01f, scaleZ - deltaScale);
            else if (currentMode == MODE_ROTATE) rotZ -= deltaRotate;
            else if (currentMode == MODE_TRANSLATE) transZ -= deltaTranslate;
            break;
        case 'Z':
            if (currentMode == MODE_SCALE) scaleZ += deltaScale;
            else if (currentMode == MODE_ROTATE) rotZ += deltaRotate;
            else if (currentMode == MODE_TRANSLATE) transZ += deltaTranslate;
            break;

        case '+':
        case '=': 
            if (currentMode == MODE_SCALE) deltaScale += 0.01f;
            else if (currentMode == MODE_ROTATE) deltaRotate += 1.0f;
            else if (currentMode == MODE_TRANSLATE) deltaTranslate += 0.01f;
            break;
        case '-':
            if (currentMode == MODE_SCALE) deltaScale = std::max(0.001f, deltaScale - 0.01f);
            else if (currentMode == MODE_ROTATE) deltaRotate = std::max(0.1f, deltaRotate - 1.0f);
            else if (currentMode == MODE_TRANSLATE) deltaTranslate = std::max(0.001f, deltaTranslate - 0.01f);
            break;

        case 'r':
        case 'R':
            scaleX = scaleY = scaleZ = 1.0f;
            rotX = rotY = rotZ = 0.0f;
            transX = transY = transZ = 0.0f;
            deltaScale = 0.1f;
            deltaRotate = 5.0f;
            deltaTranslate = 0.1f;
            break;

        case 27:
            exit(0);
            break;
    }
    glutPostRedisplay();
}

void menuHandler(int option) {
    if (option == MODE_SCALE) currentMode = MODE_SCALE;
    else if (option == MODE_ROTATE) currentMode = MODE_ROTATE;
    else if (option == MODE_TRANSLATE) currentMode = MODE_TRANSLATE;

    if (currentMode == MODE_SCALE) std::cout << "Mode: SCALE\n";
    else if (currentMode == MODE_ROTATE) std::cout << "Mode: ROTATE\n";
    else if (currentMode == MODE_TRANSLATE) std::cout << "Mode: TRANSLATE\n";
    glutPostRedisplay();
}

void initGL() {
    GLenum err = glewInit();
    if (GLEW_OK != err) {
        std::cerr << "GLEW init error: " << glewGetErrorString(err) << std::endl;
        exit(1);
    }

    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);

    setupGeometry();
}

int main(int argc, char** argv) {
    glutInit(&argc, argv);

    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
    glutInitWindowSize(winW, winH);
    glutCreateWindow("3D Transformations and Geometry - Colored Cube (Use menu & keys)");

    initGL();

    glutDisplayFunc(display);
    glutKeyboardFunc(keyboard);

    glutCreateMenu(menuHandler);
    glutAddMenuEntry("SCALE", MODE_SCALE);
    glutAddMenuEntry("ROTATE", MODE_ROTATE);
    glutAddMenuEntry("TRANSLATE", MODE_TRANSLATE);
    glutAttachMenu(GLUT_RIGHT_BUTTON);

    std::cout <<
        "Controls:\n"
        "  Right-click menu: choose mode (SCALE / ROTATE / TRANSLATE)\n"
        "  x / X : decrease / increase X component of current transformation\n"
        "  y / Y : decrease / increase Y component\n"
        "  z / Z : decrease / increase Z component\n"
        "  +     : increase delta for CURRENT transformation\n"
        "  -     : decrease delta for CURRENT transformation\n"
        "  r     : reset all transformations\n"
        "  ESC   : quit\n"
        << std::endl;

    glutMainLoop();
    return 0;
}
