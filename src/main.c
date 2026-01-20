#include <stdio.h>
#include <math.h>
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <stdlib.h>
#include "draw_shapes.h"
#include "init_shapes.h"
#include "vectors.h"
#include "movement.h"

#define gravity 1.0f

GLFWwindow *window;
GLuint VAO, VBO;
int colorLocation;

int screenHeight = 800;
int screenWidth = 1000;
float screenZoom = 1.0f;

float mousePosX;
float mousePosY;

float left = -1.0f;
float right = 1.0f;
float bottom = -1.0f;
float top = 1.0f;

Body *polygon;

const char *vertexShaderSource =
    "#version 330 core\n"
    "uniform float uAspect;\n"
    "uniform float uZoom;\n"
    "layout (location = 0) in vec2 aPos;\n"
    "void main() {\n"
    "    // Scale X by aspect to match window ratio\n"
    "    gl_Position = vec4(aPos.x * uZoom, aPos.y / uAspect * uZoom, 0.0, 1.0);\n"
    "}\0";

const char *fragmentShaderSource =
    "#version 330 core\n"
    "out vec4 FragColor;\n"
    "uniform vec4 uColor;\n"
    "void main() {\n"
    "    FragColor = uColor;\n"
    "}\0";

void scrollCallback(GLFWwindow *window, double offsetX, double offsetY)
{
    if (offsetY > 0)
        screenZoom *= 1.1f;
    else
        screenZoom /= 1.1f;

    if (screenZoom < 0.1f)
        screenZoom = 0.1f;
    if (screenZoom > 10.0f)
        screenZoom = 10.0f;
}

void cursorPositionCallback(GLFWwindow *window, double posX, double posY)
{
    // Nothing to See Here!
}

void mouseButtonCallback(GLFWwindow *window, int button, int action, int mods)
{
}

void keyCallBack(GLFWwindow *window, int key, int scancode, int action, int mods)
{
    if (key == GLFW_KEY_Q && (action == GLFW_PRESS || action == GLFW_REPEAT))
    {
        // rotate(line, 0.02f);
    }
    if (key == GLFW_KEY_E && (action == GLFW_PRESS || action == GLFW_REPEAT))
    {
        // rotate(line, -0.02f);
    }
    if (key == GLFW_KEY_W)
    {
        if (action == GLFW_PRESS || action == GLFW_REPEAT)
        {
            // move(line, 0.0f, 0.01f);
        }
    }
    if (key == GLFW_KEY_S)
    {
        if (action == GLFW_PRESS || action == GLFW_REPEAT)
        {
            // move(line, 0.0f, -0.01f);
        }
    }
    if (key == GLFW_KEY_A)
    {
        if (action == GLFW_PRESS || action == GLFW_REPEAT)
        {
            // move(line, -0.01f, 0.0f);
        }
    }
    if (key == GLFW_KEY_D)
    {
        if (action == GLFW_PRESS || action == GLFW_REPEAT)
        {
            // move(line, 0.01f, 0.0f);
        }
    }
}

int main(void)
{
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    window = glfwCreateWindow(screenWidth, screenHeight, "Physics Simulator", NULL, NULL);

    if (window == NULL)
    {
        printf("Failed to initialize window\n");
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(window);

    glfwSetKeyCallback(window, keyCallBack);
    glfwSetMouseButtonCallback(window, mouseButtonCallback);
    glfwSetCursorPosCallback(window, cursorPositionCallback);
    glfwSetScrollCallback(window, scrollCallback);

    gladLoadGLLoader((GLADloadproc)glfwGetProcAddress);
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
    {
        printf("Failed to initialize GLAD\n");
        return -1;
    }

    int vertexShader = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertexShader, 1, &vertexShaderSource, NULL);
    glCompileShader(vertexShader);

    int fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragmentShader, 1, &fragmentShaderSource, NULL);
    glCompileShader(fragmentShader);

    int shaderProgram = glCreateProgram();
    glAttachShader(shaderProgram, vertexShader);
    glAttachShader(shaderProgram, fragmentShader);
    glLinkProgram(shaderProgram);

    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);

    glUseProgram(shaderProgram);
    colorLocation = glGetUniformLocation(shaderProgram, "uColor");

    initDraw(VAO, VBO, colorLocation);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    polygon = init_polygon((Vec2[]){{-0.5f, -0.5f}, {0.5f, -0.5f}, {0.5f, 0.5f}, {0.0f, 0.25f}, {-0.5f, 0.5f}}, 5, COLOR_RED);

    Body *triangles[polygon->data.polygon.numVertices - 2]; // A polygon with n vertices has n-2 triangles
    int triangle_count = 0;

    // Create a list of remaining vertex indices
    int remaining[polygon->data.polygon.numVertices];
    int num_remaining = polygon->data.polygon.numVertices;
    for (int i = 0; i < num_remaining; i++)
    {
        remaining[i] = i;
    }

    // Keep clipping ears until we have a triangle
    while (num_remaining > 3)
    {
        bool ear_found = false;

        for (int i = 0; i < num_remaining; i++)
        {
            int prev_idx = (i - 1 + num_remaining) % num_remaining;
            int next_idx = (i + 1) % num_remaining;

            int a = remaining[prev_idx];
            int b = remaining[i];
            int c = remaining[next_idx];

            Vec2 va = polygon->data.polygon.vertices[a];
            Vec2 vb = polygon->data.polygon.vertices[b];
            Vec2 vc = polygon->data.polygon.vertices[c];

            // Check if this is a convex vertex (not reflex)
            Vec2 edge1 = {vb.x - va.x, vb.y - va.y};
            Vec2 edge2 = {vc.x - vb.x, vc.y - vb.y};
            float cross = edge1.x * edge2.y - edge1.y * edge2.x;

            if (cross <= 0)
            {
                continue; // Reflex vertex, skip
            }

            // Check if any other vertex is inside this triangle
            bool is_ear = true;
            for (int j = 0; j < num_remaining; j++)
            {
                if (j == prev_idx || j == i || j == next_idx)
                {
                    continue;
                }

                Vec2 p = polygon->data.polygon.vertices[remaining[j]];

                // Point-in-triangle test using cross products
                Vec2 v0 = {vc.x - vb.x, vc.y - vb.y};
                Vec2 v1 = {p.x - vb.x, p.y - vb.y};
                float d1 = v0.x * v1.y - v0.y * v1.x;

                Vec2 v2 = {va.x - vc.x, va.y - vc.y};
                Vec2 v3 = {p.x - vc.x, p.y - vc.y};
                float d2 = v2.x * v3.y - v2.y * v3.x;

                Vec2 v4 = {vb.x - va.x, vb.y - va.y};
                Vec2 v5 = {p.x - va.x, p.y - va.y};
                float d3 = v4.x * v5.y - v4.y * v5.x;

                bool has_neg = (d1 < 0) || (d2 < 0) || (d3 < 0);
                bool has_pos = (d1 > 0) || (d2 > 0) || (d3 > 0);

                if (!(has_neg && has_pos))
                {
                    // Point is inside the triangle
                    is_ear = false;
                    break;
                }
            }

            if (is_ear)
            {
                // Create triangle
                triangles[triangle_count] = malloc(sizeof(Body));
                triangles[triangle_count]->data.polygon.vertices = malloc(3 * sizeof(Vec2));
                triangles[triangle_count]->data.polygon.vertices[0] = va;
                triangles[triangle_count]->data.polygon.vertices[1] = vb;
                triangles[triangle_count]->data.polygon.vertices[2] = vc;
                triangles[triangle_count]->data.polygon.numVertices = 3;
                triangle_count++;

                // Remove vertex b from remaining list
                for (int k = i; k < num_remaining - 1; k++)
                {
                    remaining[k] = remaining[k + 1];
                }
                num_remaining--;

                ear_found = true;
                break;
            }
        }

        if (!ear_found)
        {
            // Degenerate polygon or wrong winding order
            break;
        }
    }

    // Add the final triangle
    if (num_remaining == 3)
    {
        triangles[triangle_count] = malloc(sizeof(Body));
        triangles[triangle_count]->data.polygon.vertices = malloc(3 * sizeof(Vec2));
        triangles[triangle_count]->data.polygon.vertices[0] = polygon->data.polygon.vertices[remaining[0]];
        triangles[triangle_count]->data.polygon.vertices[1] = polygon->data.polygon.vertices[remaining[1]];
        triangles[triangle_count]->data.polygon.vertices[2] = polygon->data.polygon.vertices[remaining[2]];
        triangles[triangle_count]->data.polygon.numVertices = 3;
        triangle_count++;
    }
    for (int i = 0; i < triangle_count; i++)
    {
        init_polygon(triangles[i]->data.polygon.vertices, triangles[i]->data.polygon.numVertices, COLOR_RED);
    }

    while (!glfwWindowShouldClose(window))
    {
        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        glUseProgram(shaderProgram);

        draw(polygon);

        // for (int i = 0; i < triangle_count; i++)
        // {
        //     draw(triangles[i]);
        // }

        drawAllShapes();

        int frameBufferWidth, frameBufferHeight;
        glfwGetFramebufferSize(window, &frameBufferWidth, &frameBufferHeight);

        float aspect = (float)frameBufferHeight / (float)frameBufferWidth;
        int aspectLoc = glGetUniformLocation(shaderProgram, "uAspect");
        glUniform1f(aspectLoc, aspect);

        int zoomLoc = glGetUniformLocation(shaderProgram, "uZoom");
        glUniform1f(zoomLoc, screenZoom);

        glfwSwapBuffers(window);
        glfwSwapInterval(0);
        glfwPollEvents();
    }

    glfwTerminate();
    return 0;
}