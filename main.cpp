/*
 * Spinning 3D Objects - OpenGL Mini Project
 * Controls:
 *   1/2/3/4  - Switch shapes (Cube, Pyramid, Octahedron, Torus)
 *   SPACE    - Pause/Resume rotation
 *   W/S      - Increase/Decrease rotation speed
 *   A/D      - Cycle through lighting modes
 *   R        - Reset orientation
 *   ESC      - Quit
 */

#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <iostream>
#include <vector>
#include <cmath>

#include "shader.h"

// ─── Window ──────────────────────────────────────────────────────────────────
const int SCR_W = 900, SCR_H = 700;

// ─── State ───────────────────────────────────────────────────────────────────
int   currentShape  = 0;   // 0=Cube, 1=Pyramid, 2=Octahedron, 3=Torus
int   lightingMode  = 0;   // 0=Phong, 1=Flat, 2=Wireframe
bool  paused        = false;
float speed         = 1.0f;
float rotX          = 0.0f, rotY = 0.0f;
float lastTime      = 0.0f;

// ─── Shape data ──────────────────────────────────────────────────────────────
struct Mesh {
    unsigned int VAO, VBO, EBO;
    int indexCount;
};

// Each vertex: position(3) + normal(3) + color(3)
void uploadMesh(Mesh& m,
                const std::vector<float>& verts,
                const std::vector<unsigned int>& indices) {
    glGenVertexArrays(1, &m.VAO);
    glGenBuffers(1, &m.VBO);
    glGenBuffers(1, &m.EBO);

    glBindVertexArray(m.VAO);

    glBindBuffer(GL_ARRAY_BUFFER, m.VBO);
    glBufferData(GL_ARRAY_BUFFER, verts.size()*sizeof(float), verts.data(), GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m.EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size()*sizeof(unsigned int), indices.data(), GL_STATIC_DRAW);

    // position
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 9*sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    // normal
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 9*sizeof(float), (void*)(3*sizeof(float)));
    glEnableVertexAttribArray(1);
    // color
    glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, 9*sizeof(float), (void*)(6*sizeof(float)));
    glEnableVertexAttribArray(2);

    glBindVertexArray(0);
    m.indexCount = (int)indices.size();
}

// ── Cube ─────────────────────────────────────────────────────────────────────
Mesh buildCube() {
    // 6 faces × 4 vertices, each with unique normal
    float s = 0.8f;
    struct Face { float nx,ny,nz; float r,g,b; float vx[4][3]; };
    Face faces[6] = {
        { 0,0, 1, 0.49f,0.47f,0.87f, {{-s,-s,s},{s,-s,s},{s,s,s},{-s,s,s}} }, // front  purple
        { 0,0,-1, 0.36f,0.79f,0.64f, {{s,-s,-s},{-s,-s,-s},{-s,s,-s},{s,s,-s}} }, // back  teal
        {-1,0, 0, 0.84f,0.35f,0.19f, {{-s,-s,-s},{-s,-s,s},{-s,s,s},{-s,s,-s}} }, // left  coral
        { 1,0, 0, 0.83f,0.33f,0.49f, {{s,-s,s},{s,-s,-s},{s,s,-s},{s,s,s}} }, // right pink
        { 0, 1,0, 0.22f,0.54f,0.87f, {{-s,s,s},{s,s,s},{s,s,-s},{-s,s,-s}} }, // top   blue
        { 0,-1,0, 0.59f,0.77f,0.22f, {{-s,-s,-s},{s,-s,-s},{s,-s,s},{-s,-s,s}} }, // bot  green
    };

    std::vector<float> verts;
    std::vector<unsigned int> idx;
    unsigned int base = 0;
    for (auto& f : faces) {
        for (int i = 0; i < 4; i++) {
            verts.insert(verts.end(), {f.vx[i][0],f.vx[i][1],f.vx[i][2],
                                       f.nx,f.ny,f.nz, f.r,f.g,f.b});
        }
        idx.insert(idx.end(), {base,base+1,base+2, base,base+2,base+3});
        base += 4;
    }
    Mesh m; uploadMesh(m, verts, idx); return m;
}

// ── Pyramid ──────────────────────────────────────────────────────────────────
Mesh buildPyramid() {
    float h = 1.2f, b = 0.9f;
    glm::vec3 apex(0,h,0);
    glm::vec3 base[4] = {{-b,-0.6f,-b},{b,-0.6f,-b},{b,-0.6f,b},{-b,-0.6f,b}};

    auto normal = [](glm::vec3 a, glm::vec3 b, glm::vec3 c) {
        return glm::normalize(glm::cross(b-a, c-a));
    };

    struct {glm::vec3 a,b,c; glm::vec3 col;} tris[] = {
        {apex,base[0],base[1], {0.49f,0.47f,0.87f}},
        {apex,base[1],base[2], {0.36f,0.79f,0.64f}},
        {apex,base[2],base[3], {0.84f,0.35f,0.19f}},
        {apex,base[3],base[0], {0.83f,0.33f,0.49f}},
        {base[0],base[2],base[1], {0.22f,0.54f,0.87f}},
        {base[0],base[3],base[2], {0.22f,0.54f,0.87f}},
    };

    std::vector<float> verts;
    std::vector<unsigned int> idx;
    unsigned int i = 0;
    for (auto& t : tris) {
        glm::vec3 n = normal(t.a, t.b, t.c);
        for (auto& v : {t.a, t.b, t.c}) {
            verts.insert(verts.end(), {v.x,v.y,v.z, n.x,n.y,n.z, t.col.r,t.col.g,t.col.b});
        }
        idx.insert(idx.end(), {i, i+1, i+2});
        i += 3;
    }
    Mesh m; uploadMesh(m, verts, idx); return m;
}

// ── Octahedron ───────────────────────────────────────────────────────────────
Mesh buildOctahedron() {
    float r = 1.0f;
    glm::vec3 pts[6] = {{0,r,0},{0,-r,0},{r,0,0},{-r,0,0},{0,0,r},{0,0,-r}};
    struct {int a,b,c; glm::vec3 col;} tris[] = {
        {0,2,4,{0.49f,0.47f,0.87f}},{0,4,3,{0.36f,0.79f,0.64f}},
        {0,3,5,{0.84f,0.35f,0.19f}},{0,5,2,{0.83f,0.33f,0.49f}},
        {1,4,2,{0.22f,0.54f,0.87f}},{1,3,4,{0.59f,0.77f,0.22f}},
        {1,5,3,{0.94f,0.62f,0.15f}},{1,2,5,{0.49f,0.47f,0.87f}},
    };

    std::vector<float> verts;
    std::vector<unsigned int> idx;
    unsigned int i = 0;
    for (auto& t : tris) {
        glm::vec3 n = glm::normalize(glm::cross(pts[t.b]-pts[t.a], pts[t.c]-pts[t.a]));
        for (auto vi : {t.a, t.b, t.c}) {
            verts.insert(verts.end(), {pts[vi].x,pts[vi].y,pts[vi].z,
                                       n.x,n.y,n.z, t.col.r,t.col.g,t.col.b});
        }
        idx.insert(idx.end(), {i, i+1, i+2});
        i += 3;
    }
    Mesh m; uploadMesh(m, verts, idx); return m;
}

// ── Torus ────────────────────────────────────────────────────────────────────
Mesh buildTorus(int ns = 32, int nt = 18, float R = 0.75f, float r = 0.32f) {
    std::vector<float> verts;
    std::vector<unsigned int> idx;

    glm::vec3 colors[6] = {
        {0.49f,0.47f,0.87f},{0.36f,0.79f,0.64f},{0.84f,0.35f,0.19f},
        {0.83f,0.33f,0.49f},{0.22f,0.54f,0.87f},{0.59f,0.77f,0.22f}
    };

    for (int i = 0; i <= ns; i++) {
        float phi = 2*M_PI*i/ns;
        for (int j = 0; j <= nt; j++) {
            float theta = 2*M_PI*j/nt;
            float x = (R + r*cos(theta))*cos(phi);
            float y = (R + r*cos(theta))*sin(phi);
            float z = r*sin(theta);

            float nx = cos(theta)*cos(phi);
            float ny = cos(theta)*sin(phi);
            float nz = sin(theta);

            glm::vec3 col = colors[(i+j)%6];
            verts.insert(verts.end(), {x,y,z, nx,ny,nz, col.r,col.g,col.b});
        }
    }

    for (int i = 0; i < ns; i++) {
        for (int j = 0; j < nt; j++) {
            unsigned int a = i*(nt+1)+j, b = a+1,
                         c = (i+1)*(nt+1)+j, d = c+1;
            idx.insert(idx.end(), {a,b,d, a,d,c});
        }
    }
    Mesh m; uploadMesh(m, verts, idx); return m;
}

// ─── Callbacks ───────────────────────────────────────────────────────────────
void keyCallback(GLFWwindow* w, int key, int, int action, int) {
    if (action != GLFW_PRESS && action != GLFW_REPEAT) return;
    switch (key) {
        case GLFW_KEY_ESCAPE: glfwSetWindowShouldClose(w, true); break;
        case GLFW_KEY_1: currentShape = 0; break;
        case GLFW_KEY_2: currentShape = 1; break;
        case GLFW_KEY_3: currentShape = 2; break;
        case GLFW_KEY_4: currentShape = 3; break;
        case GLFW_KEY_SPACE: paused = !paused; break;
        case GLFW_KEY_W: speed = std::min(speed+0.2f, 5.0f); break;
        case GLFW_KEY_S: speed = std::max(speed-0.2f, 0.1f); break;
        case GLFW_KEY_A: lightingMode = (lightingMode+2)%3; break;
        case GLFW_KEY_D: lightingMode = (lightingMode+1)%3; break;
        case GLFW_KEY_R: rotX = 0; rotY = 0; break;
    }
}

void framebufferSizeCallback(GLFWwindow*, int w, int h) {
    glViewport(0, 0, w, h);
}

// ─── Main ────────────────────────────────────────────────────────────────────
int main() {
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_SAMPLES, 4); // MSAA

    GLFWwindow* window = glfwCreateWindow(SCR_W, SCR_H, "Spinning 3D Objects | OpenGL", nullptr, nullptr);
    if (!window) { std::cerr << "GLFW window failed\n"; glfwTerminate(); return -1; }
    glfwMakeContextCurrent(window);
    glfwSetKeyCallback(window, keyCallback);
    glfwSetFramebufferSizeCallback(window, framebufferSizeCallback);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        std::cerr << "GLAD init failed\n"; return -1;
    }

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_MULTISAMPLE);

    Shader shader("shaders/vertex.glsl", "shaders/fragment.glsl");

    Mesh meshes[4] = { buildCube(), buildPyramid(), buildOctahedron(), buildTorus() };
    const char* shapeNames[4] = {"Cube", "Pyramid", "Octahedron", "Torus"};
    const char* lightNames[3] = {"Phong Shading", "Flat Shading", "Wireframe"};

    std::cout << "\n=== Spinning 3D Objects ===\n";
    std::cout << "1/2/3/4 : Switch shape\n";
    std::cout << "SPACE   : Pause/Resume\n";
    std::cout << "W/S     : Speed up/down\n";
    std::cout << "A/D     : Lighting mode\n";
    std::cout << "R       : Reset\n";
    std::cout << "ESC     : Quit\n\n";

    while (!glfwWindowShouldClose(window)) {
        float time = (float)glfwGetTime();
        float dt = time - lastTime;
        lastTime = time;

        if (!paused) {
            rotY += dt * speed * 60.0f;
            rotX += dt * speed * 30.0f;
        }

        // Background gradient-style clear (dark navy)
        glClearColor(0.07f, 0.08f, 0.12f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        // Wireframe toggle
        glPolygonMode(GL_FRONT_AND_BACK, lightingMode == 2 ? GL_LINE : GL_FILL);

        shader.use();

        // Matrices
        glm::mat4 model = glm::mat4(1.0f);
        model = glm::rotate(model, glm::radians(rotX), glm::vec3(1,0,0));
        model = glm::rotate(model, glm::radians(rotY), glm::vec3(0,1,0));

        glm::mat4 view  = glm::lookAt(glm::vec3(0,0,3.5f), glm::vec3(0), glm::vec3(0,1,0));
        glm::mat4 proj  = glm::perspective(glm::radians(45.0f), (float)SCR_W/SCR_H, 0.1f, 100.0f);
        glm::mat4 normalMat = glm::transpose(glm::inverse(model));

        shader.setMat4("model",      model);
        shader.setMat4("view",       view);
        shader.setMat4("projection", proj);
        shader.setMat4("normalMat",  normalMat);

        // Lighting
        shader.setVec3("lightPos",   glm::vec3(3.0f, 4.0f, 3.0f));
        shader.setVec3("viewPos",    glm::vec3(0.0f, 0.0f, 3.5f));
        shader.setVec3("lightColor", glm::vec3(1.0f, 1.0f, 1.0f));
        shader.setInt("lightMode",   lightingMode);

        // Animated light orbit
        float lx = 3.5f * cos(time * 0.7f);
        float lz = 3.5f * sin(time * 0.7f);
        shader.setVec3("lightPos", glm::vec3(lx, 2.5f, lz));

        glBindVertexArray(meshes[currentShape].VAO);
        glDrawElements(GL_TRIANGLES, meshes[currentShape].indexCount, GL_UNSIGNED_INT, 0);

        // Status in title
        char title[128];
        snprintf(title, sizeof(title),
            "Shape: %s | Lighting: %s | Speed: %.1f | %s",
            shapeNames[currentShape], lightNames[lightingMode],
            speed, paused ? "PAUSED" : "");
        glfwSetWindowTitle(window, title);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    for (auto& m : meshes) {
        glDeleteVertexArrays(1, &m.VAO);
        glDeleteBuffers(1, &m.VBO);
        glDeleteBuffers(1, &m.EBO);
    }

    glfwTerminate();
    return 0;
}
