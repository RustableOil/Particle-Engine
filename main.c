#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include "linmath.h"
#include <glad/glad.h>
#include <GLFW/glfw3.h>

#define GRAVITY -9.8f

#define FRICTION 0.8f

#define MAX_PARTICLES 10

#define FRAMERATE_INTERVAL 0.1f

static const char* vertex_shader_text =
"#version 460 core\n"
"layout (location = 0) in vec2 aPos;\n"
"uniform mat4 MVP;\n"
"void main() {\n"
"    gl_Position = MPV * vec4(aPos, 0.0, 1.0);\n"
"}\n";

static const char* fragment_shader_text =
"#version 460 core\n"
"out vec4 FragColor;\n"
"void main() {\n"
"    FragColor = vec4(1.0, 1.0, 1.0, 1.0); // white\n"
"}\n";

typedef struct {
    float radius;
    float x, y, z;
    float vx, vy, vz;
    bool alive;
} PARTICLE;

typedef struct {
    vec2 pos;
} Vertex;

static PARTICLE particles[MAX_PARTICLES];

float aspect_ratio;

static int n_active = 0;
static double t_prev = 0.0;
static double t_prev_framerate = 0.0;
static float dt = 0.0f;
static float dt_framerate = 0.0f;
static int frame_count = 0;
static const int n_vertex = 180;

static const float floor_y = -1.0f;

void create_particle();
void update_particle(PARTICLE* p, float dt);
void draw_particle(PARTICLE* p, GLuint program, GLuint VAO, GLuint VBO);
void draw_scene(GLFWwindow* window, double t, GLuint program, GLuint VAO, GLuint VBO);

static void key_callback(GLFWwindow* window, int key, int scancode, int action, int mods) {
    if (action == GLFW_PRESS) {
        switch(key) {
            case GLFW_KEY_ESCAPE:
                glfwSetWindowShouldClose(window, GLFW_TRUE);
                break;
            case GLFW_KEY_P:
                if (n_active < MAX_PARTICLES) {
                    create_particle();
                } else {
                    fprintf(stdout, "Max particles reached\n");
                }
                break;
            default:
                break;
        }
    }
}

static void resize_callback(GLFWwindow* window, int width, int height) {
    glViewport(0, 0, width, height);
    aspect_ratio = height ? width / (float) height : 1.f;
}

void create_particle() {
    // fprintf(stdout, "Create particle\n");

    int i = 0;
    for (; i < MAX_PARTICLES; i++) {
        if (!particles[i].alive) {
            break;
        }
    }

    particles[i] = (PARTICLE) {
        .radius = 0.2f,
        .x = 0.f,
        .y = 0.8f,
        .z = 0.f,
        .vx = 0.f,
        .vy = 0.f,
        .vz = 0.f,
        .alive = true
    };

    n_active += 1;
}

void update_particle(PARTICLE* p, float dt) {

    if (p->vy < -0.f && p->y < floor_y + p->radius) {
        p->vy = -FRICTION * p->vy;
        p->y = (floor_y + p->radius) + FRICTION * (floor_y + p->radius - p->y);
    } else {
        p->vy = p->vy + GRAVITY * dt;

        p->x = p->x + p->vx * dt;
        p->y = p->y + p->vy * dt;
    }
}

void draw_particle(PARTICLE* p, GLuint program, GLuint VAO, GLuint VBO) {

    Vertex vertices[n_vertex];

    for (int i = 0; i < n_vertex; i++) {
        float rad = (float) i * M_PI / 180.0f;
        vertices[i] = {
            (float) p->x + (p->radius * sinf(2.0f * rad)),
            (float) p->y + (p->radius * cosf(2.0f * rad))
        };
    }

    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(vertices), vertices);

    glUseProgram(program);
    glBindVertexArray(VAO);
    glDrawArrays(GL_LINE_LOOP, 0, n_vertex);

    glBindVertexArray(0);
}

void draw_scene(GLFWwindow* window, double t, GLuint program, GLuint VAO, GLuint VBO) {

    // dt_framerate = (float) (t - t_prev_framerate);
    // if (dt_framerate > FRAMERATE_INTERVAL) {
    //     int framerate = (int) (frame_count / dt_framerate);
    //     fprintf(stdout, "FPS = %d\n", framerate);
    //     frame_count = 0;
    //     t_prev_framerate = t;
    // }

    // frame_count++;

    dt = (float) (t - t_prev);
    t_prev = t;

    glClear(GL_COLOR_BUFFER_BIT);

    const GLint mpv_location = glGetUniformLocation(program, "MPV");

    mat4x4 m, p, mpv;
    mat4x4_identity(m);
    mat4x4_rotate_Z(m, m, (float) glfwGetTime());
    mat4x4_ortho(p, -aspect_ratio, aspect_ratio, -1.f, 1.f, -1.f, 1.f);
    mat4x4_mul(mpv, p, m);

    glUniformMatrix4fv(mpv_location, 1, GL_FALSE, (const GLfloat*) &mpv);

    for (int i = 0; i < MAX_PARTICLES; i++) {
        if (particles[i].alive) {
            update_particle(&particles[i], dt);
            draw_particle(&particles[i], program, VAO, VBO);
        }
    }
}

int main(int argc, char **argv) {

    static int n_active = 0;

    int width = 640;
    int height = 480;

    GLFWwindow* window;

    if (!glfwInit()) {
        fprintf(stderr, "Failed to initialize GLFW\n");
        exit(EXIT_FAILURE);
    }

    window = glfwCreateWindow(width, height, "Particle", NULL, NULL);

    if (!window) {
        fprintf(stderr, "Failed to create GLFW window\n");
        glfwTerminate();
        exit(EXIT_FAILURE);
    }

    glfwMakeContextCurrent(window);
    gladLoadGL();
    glfwSwapInterval(1);

    glfwSetFramebufferSizeCallback(window, resize_callback);
    glfwSetKeyCallback(window, key_callback);

    glfwGetFramebufferSize(window, &width, &height);
    resize_callback(window, width, height);

    GLuint VAO, VBO;
    glGenVertexArrays(1, &VAO);
    glBindVertexArray(VAO);

    glGenBuffers(1, &VBO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(float) * 2 * n_vertex, NULL, GL_DYNAMIC_DRAW);

    const GLuint vertex_shader = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertex_shader, 1, &vertex_shader_text, NULL);
    glCompileShader(vertex_shader);

    const GLuint fragment_shader = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragment_shader, 1, &fragment_shader_text, NULL);
    glCompileShader(fragment_shader);

    const GLuint program = glCreateProgram();
    glAttachShader(program, vertex_shader);
    glAttachShader(program, fragment_shader);
    glLinkProgram(program);

    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    glBindVertexArray(0);

    while (!glfwWindowShouldClose(window)) {
        draw_scene(window, glfwGetTime(), program, VAO, VBO);
        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwDestroyWindow(window);
    glfwTerminate();

    return 0;
}
