#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <iostream>
#include <cmath>

const unsigned int SCR_WIDTH = 800;
const unsigned int SCR_HEIGHT = 600;

// Waktu (bagian bersama, dipakai kamera dan nanti lampu)
float deltaTime = 0.0f;
float lastFrame = 0.0f;

//Ivander Channathan 412025030
// State kamera
glm::vec3 cameraPos = glm::vec3(0.4f, 0.9f, 9.0f);
glm::vec3 cameraFront = glm::vec3(0.0f, -0.104528f, -0.994522f);
glm::vec3 cameraUp = glm::vec3(0.0f, 1.0f, 0.0f);

// State mouse
bool firstMouse = true;
float yaw = -90.0f;
float pitch = -6.0f;
float lastX = (float)SCR_WIDTH / 2.0;
float lastY = (float)SCR_HEIGHT / 2.0;

// State proyeksi
enum ProjectionMode { PERSPECTIVE, ORTHOGRAPHIC };
ProjectionMode currMode = PERSPECTIVE;
float fov = 45.0f;

void framebuffer_size_callback(GLFWwindow* window, int width, int height) {
    glViewport(0, 0, width, height);
}

// Input kamera: ESC, WASD, toggle P/O, zoom FOV (panah atas/bawah)
void processInput(GLFWwindow *window) {
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);

    float cameraSpeed = static_cast<float>(2.5f * deltaTime);
    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
        cameraPos += cameraSpeed * cameraFront;
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
        cameraPos -= cameraSpeed * cameraFront;
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
        cameraPos -= glm::normalize(glm::cross(cameraFront, cameraUp)) * cameraSpeed;
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
        cameraPos += glm::normalize(glm::cross(cameraFront, cameraUp)) * cameraSpeed;

    if (glfwGetKey(window, GLFW_KEY_P) == GLFW_PRESS && currMode != PERSPECTIVE)
        currMode = PERSPECTIVE;

    if (glfwGetKey(window, GLFW_KEY_O) == GLFW_PRESS && currMode != ORTHOGRAPHIC)
        currMode = ORTHOGRAPHIC;

    if (currMode == PERSPECTIVE)
    {
        if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS) {
            fov -= 0.5f;
            if(fov < 1.0f) fov = 1.0f;
        }

        if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS) {
            fov += 0.5f;
            if(fov > 120.0f) fov = 120.0f;
        }
    }
}

void mouse_callback(GLFWwindow* window, double xposIn, double yposIn)
{
    float xPost = static_cast<float>(xposIn);
    float yPost = static_cast<float>(yposIn);

    if(firstMouse) {
        lastX = xPost;
        lastY = yPost;
        firstMouse = false;
    }

    float xOffset = xPost - lastX;
    float yOffset = lastY - yPost;
    lastX = xPost; lastY = yPost;

    float sensitivity = 0.1f;
    xOffset *= sensitivity; yOffset *= sensitivity;

    yaw += xOffset; pitch += yOffset;
    if (pitch > 89.0f) pitch = 89.0f;
    if (pitch < -89.0f) pitch = -89.0f;

    glm::vec3 front;
    front.x = cos(glm::radians(yaw)) * cos(glm::radians(pitch));
    front.y = sin(glm::radians(pitch));
    front.z = sin(glm::radians(yaw)) * cos(glm::radians(pitch));
    cameraFront = glm::normalize(front);
}

int main() {
    std::cout << "======= Kontrol ======\n";
    std::cout << "[W A S D]   Gerak kamera\n";
    std::cout << "[Mouse]     Arah pandang (pitch & yaw)\n";
    std::cout << "[P]         Perspective Projection\n";
    std::cout << "[O]         Orthographic Projection\n";
    std::cout << "[UP]        Zoom In (FOV)\n";
    std::cout << "[DOWN]      Zoom Out (FOV)\n";
    std::cout << "[ESC]       Keluar\n\n";

    if (!glfwInit()) return -1;

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "Menara Jam Klasik", NULL, NULL);
    if (!window) {
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSetCursorPosCallback(window, mouse_callback);
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
    glfwSwapInterval(1);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) return -1;

    glEnable(GL_DEPTH_TEST);

    while (!glfwWindowShouldClose(window)) {
        float currFrame = static_cast<float>(glfwGetTime());
        deltaTime = currFrame - lastFrame;
        lastFrame = currFrame;
        if (deltaTime > 1.0f) deltaTime = 0.1f;

        processInput(window);

        glClearColor(0.04f, 0.04f, 0.06f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        int displayWidth, displayHeight;
        glfwGetFramebufferSize(window, &displayWidth, &displayHeight);
        float aspect = static_cast<float>(displayWidth) / static_cast<float>(displayHeight);

        // Matriks kamera (nanti dikirim ke shader oleh Praymazao)
        glm::mat4 projection = glm::mat4(1.0f);
        if (currMode == PERSPECTIVE)
            projection = glm::perspective(glm::radians(fov), aspect, 0.1f, 100.0f);
        else
        {
            float orthoSize = 4.0f;
            projection = glm::ortho(-orthoSize * aspect, orthoSize * aspect, -orthoSize, orthoSize, 0.1f, 100.0f);
        }
        glm::mat4 view = glm::lookAt(cameraPos, cameraPos + cameraFront, cameraUp);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwTerminate();
    return 0;
}