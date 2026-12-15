#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <iostream>
#include <vector>
#include <string>
#include <fstream>
#include <sstream>
#include <cmath>

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

const unsigned int SCR_WIDTH = 800;
const unsigned int SCR_HEIGHT = 600;

float deltaTime = 0.0f;
float lastFrame = 0.0f;

//Ivander Channathan 412025030
// State kamera
glm::vec3 cameraPos = glm::vec3(0.4f, 0.9f, 9.0f);
glm::vec3 cameraFront = glm::vec3(0.0f, -0.104528f, -0.994522f);
glm::vec3 cameraUp = glm::vec3(0.0f, 1.0f, 0.0f);

bool firstMouse = true;
float yaw = -90.0f;
float pitch = -6.0f;
float lastX = (float)SCR_WIDTH / 2.0;
float lastY = (float)SCR_HEIGHT / 2.0;

enum ProjectionMode { PERSPECTIVE, ORTHOGRAPHIC };
ProjectionMode currMode = PERSPECTIVE;
float fov = 45.0f;

// Posisi lampu (sementara)
glm::vec3 lightPos(-2.5f, 4.0f, 5.0f);

// Praymazao Riyasuli Sadanga 412025017

    struct Vertex{
    glm::vec3 Position;
    glm::vec2 TexCoords;
    glm::vec3 Normal;
};

class Mesh {
public:
    std::vector<Vertex> vertices;
    std::vector<unsigned int> indices;
    unsigned int VAO;

    Mesh(std::vector<Vertex> vertices, std::vector<unsigned int> indices){
        this->vertices = vertices;
        this->indices = indices;
        setupMesh();
    }

    void Draw(unsigned int shaderProgram){
        glBindVertexArray(VAO);
        glDrawElements(GL_TRIANGLES, indices.size(), GL_UNSIGNED_INT, 0);
        glBindVertexArray(0);
    }

    void cleanup(){
        glDeleteVertexArrays(1, &VAO);
        glDeleteBuffers(1, &VBO);
        glDeleteBuffers(1, &EBO);
    }

private:
    unsigned int VBO, EBO;
    void setupMesh(){
        glGenVertexArrays(1, &VAO);
        glGenBuffers(1, &VBO);
        glGenBuffers(1, &EBO);

        glBindVertexArray(VAO);

        glBindBuffer(GL_ARRAY_BUFFER, VBO);
        glBufferData(GL_ARRAY_BUFFER,
            vertices.size() * sizeof(Vertex),
            vertices.data(),
            GL_STATIC_DRAW);

        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER,
            indices.size() * sizeof(unsigned int),
            indices.data(),
            GL_STATIC_DRAW);

        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE,
            sizeof(Vertex), (void*)0);

        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE,
            sizeof(Vertex), (void*)offsetof(Vertex, TexCoords));

        glEnableVertexAttribArray(2);
        glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE,
            sizeof(Vertex), (void*)offsetof(Vertex, Normal));

        glBindVertexArray(0);
    }
};

bool loadObj(const char* path,
    std::vector<Vertex> &out_vert,
    std::vector<unsigned int> &out_ind){
    std::cout << "Loading Obj File : " << path << " ...\n";
    std::vector<glm::vec3> tmp_positions;
    std::vector<glm::vec2> tmp_texcoords;
    std::vector<glm::vec3> tmp_normals;
    std::ifstream file(path);

    if(!file.is_open()){
        std::cout << "Error Loading Obj File : " << path << "!\n";
        return false;
    }

    std::string line;
    while(std::getline(file, line)){
        std::istringstream iss(line);
        std::string prefix;
        iss >> prefix;
        if(prefix == "v"){
            glm::vec3 pos;
            iss >> pos.x >> pos.y >> pos.z;
            tmp_positions.push_back(pos);
        }

        else if(prefix == "vt"){
            glm::vec2 tex;
            iss >> tex.x >> tex.y;
            tmp_texcoords.push_back(tex);
        }

        else if(prefix == "vn"){
            glm::vec3 norm;
            iss >> norm.x >> norm.y >> norm.z;
            tmp_normals.push_back(norm);
        }
        else if(prefix == "f"){
            std::vector<unsigned int> faceIndices;
            std::string vertexData;
            while(iss >> vertexData){
                std::istringstream viss(vertexData);
                std::string vidStr, vtidStr, vnidStr;
                std::getline(viss, vidStr, '/');
                std::getline(viss, vtidStr, '/');
                std::getline(viss, vnidStr, '/');
                if(vidStr.empty() || vtidStr.empty() || vnidStr.empty()){
                    std::cout << "Format OBJ tidak didukung!\n";
                    return false;
                }

                unsigned int vidx = std::stoi(vidStr) - 1;
                unsigned int vtidx = std::stoi(vtidStr) - 1;
                unsigned int vnidx = std::stoi(vnidStr) - 1;

                if(vidx >= tmp_positions.size() ||
                   vtidx >= tmp_texcoords.size() ||
                   vnidx >= tmp_normals.size()){
                    std::cout << "Index OBJ tidak valid!\n";
                    return false;
                }

                Vertex vertx;

                vertx.Position = tmp_positions[vidx];
                vertx.TexCoords = tmp_texcoords[vtidx];
                vertx.Normal = tmp_normals[vnidx];
                out_vert.push_back(vertx);
                faceIndices.push_back(
                    static_cast<unsigned int>(out_vert.size() - 1)
                );
            }
            // Triangulasi face
            for(size_t i = 1; i + 1 < faceIndices.size(); i++){
                out_ind.push_back(faceIndices[0]);
                out_ind.push_back(faceIndices[i]);
                out_ind.push_back(faceIndices[i + 1]);
            }
        }
    }
    file.close();
    if(out_vert.empty() || out_ind.empty()){
        std::cout << "Model OBJ kosong atau tidak valid!\n";
        return false;
    }
    std::cout << "Model berhasil dimuat, Total Vertices: "
              << out_vert.size() << "\n";
    return true;
}

// Shader Phong: dipinjam 
const char *vertexShaderSource = R"(
    #version 330 core
    layout (location = 0) in vec3 aPos;
    layout (location = 1) in vec2 aTexCoord;
    layout (location = 2) in vec3 aNormal;
    out vec3 FragPos;
    out vec3 Normal;
    out vec2 TexCoord;
    uniform mat4 model;
    uniform mat4 view;
    uniform mat4 projection;

    void main()
    {
       FragPos = vec3(model * vec4(aPos, 1.0));
       Normal = mat3(transpose(inverse(model))) * aNormal;
       TexCoord = aTexCoord;
       gl_Position = projection * view * model * vec4(aPos, 1.0);
    }
)";

const char *fragmentShaderSource = R"(
    #version 330 core
    out vec4 FragColor;
    in vec3 FragPos;
    in vec3 Normal;
    in vec2 TexCoord;

    uniform sampler2D texture1;
    uniform vec3 lightPos;
    uniform vec3 viewPos;
    uniform vec3 lightColor;
    void main()
    {
        float ambientStrength = 0.1;
        vec3 ambient = ambientStrength * lightColor;

        vec3 norm = normalize(Normal);
        vec3 lightDir = normalize(lightPos - FragPos);
        float diff = max(dot(norm, lightDir), 0.0);
        vec3 diffuse = diff * lightColor;

        float specularStrength = 0.5;
        vec3 viewDir = normalize(viewPos - FragPos);
        vec3 reflectDir = reflect(-lightDir, norm);
        float spec = pow(max(dot(viewDir, reflectDir), 0.0), 32);
        vec3 specular = specularStrength * spec * lightColor;

        vec3 result = (ambient + diffuse + specular) * texture(texture1, TexCoord).rgb;
        FragColor = vec4(result, 1.0);
    }
)";

void framebuffer_size_callback(GLFWwindow* window, int width, int height) {
    glViewport(0, 0, width, height);
}

// Input kamera (Ivander)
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

// ---------------- Praymazao: tekstur ----------------
unsigned int loadTexture(const char* path, int wrapMode) {
    unsigned int texture;
    glGenTextures(1, &texture);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, texture);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, wrapMode);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, wrapMode);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    int width, height, nrChannels;
    stbi_set_flip_vertically_on_load(true);
    unsigned char *data = stbi_load(path, &width, &height, &nrChannels, 0);
    if (data)
    {
        GLenum format = (nrChannels == 4)? GL_RGBA : GL_RGB;
        glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, data);
        glGenerateMipmap(GL_TEXTURE_2D);
    }
    else
        std::cout << "Gagal memuat tekstur" << std::endl;
    stbi_image_free(data);
    return texture;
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

    // Shader objek (sementara dari Phong; dipegang Raffael)
    unsigned int objVertexShader = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(objVertexShader, 1, &vertexShaderSource, NULL);
    glCompileShader(objVertexShader);
    unsigned int objFragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(objFragmentShader, 1, &fragmentShaderSource, NULL);
    glCompileShader(objFragmentShader);
    unsigned int objShaderProgram = glCreateProgram();
    glAttachShader(objShaderProgram, objVertexShader);
    glAttachShader(objShaderProgram, objFragmentShader);
    glLinkProgram(objShaderProgram);
    glDeleteShader(objVertexShader);
    glDeleteShader(objFragmentShader);

    // Model .obj: 3 roda gigi + bandul
    std::vector<Vertex> gear24Vertices, gear12Vertices, gear16Vertices, pendulumVertices;
    std::vector<unsigned int> gear24Indices, gear12Indices, gear16Indices, pendulumIndices;
    if(!loadObj("gear_24.obj", gear24Vertices, gear24Indices)) return -1;
    if(!loadObj("gear_12.obj", gear12Vertices, gear12Indices)) return -1;
    if(!loadObj("gear_16.obj", gear16Vertices, gear16Indices)) return -1;
    if(!loadObj("pendulum.obj", pendulumVertices, pendulumIndices)) return -1;
    Mesh gear24Mesh(gear24Vertices, gear24Indices);
    Mesh gear12Mesh(gear12Vertices, gear12Indices);
    Mesh gear16Mesh(gear16Vertices, gear16Indices);
    Mesh pendulumMesh(pendulumVertices, pendulumIndices);

    // Dinding, lantai, dan plakat (UV di luar 0-1 = tiling)
    std::vector<unsigned int> quadIndices = { 0, 1, 2, 0, 2, 3 };
    std::vector<Vertex> wallVertices = {
        { glm::vec3(-8.0f, -3.5f, -0.4f), glm::vec2(0.0f, 0.0f), glm::vec3(0.0f, 0.0f, 1.0f) },
        { glm::vec3( 8.0f, -3.5f, -0.4f), glm::vec2(4.0f, 0.0f), glm::vec3(0.0f, 0.0f, 1.0f) },
        { glm::vec3( 8.0f,  7.0f, -0.4f), glm::vec2(4.0f, 3.0f), glm::vec3(0.0f, 0.0f, 1.0f) },
        { glm::vec3(-8.0f,  7.0f, -0.4f), glm::vec2(0.0f, 3.0f), glm::vec3(0.0f, 0.0f, 1.0f) },
    };
    std::vector<Vertex> floorVertices = {
        { glm::vec3(-8.0f, -3.5f,  8.0f), glm::vec2(0.0f, 0.0f), glm::vec3(0.0f, 1.0f, 0.0f) },
        { glm::vec3( 8.0f, -3.5f,  8.0f), glm::vec2(4.0f, 0.0f), glm::vec3(0.0f, 1.0f, 0.0f) },
        { glm::vec3( 8.0f, -3.5f, -0.4f), glm::vec2(4.0f, 2.0f), glm::vec3(0.0f, 1.0f, 0.0f) },
        { glm::vec3(-8.0f, -3.5f, -0.4f), glm::vec2(0.0f, 2.0f), glm::vec3(0.0f, 1.0f, 0.0f) },
    };
    std::vector<Vertex> plaqueVertices = {
        { glm::vec3(1.8f, -3.0f, -0.38f), glm::vec2(0.0f, 0.0f), glm::vec3(0.0f, 0.0f, 1.0f) },
        { glm::vec3(5.5f, -3.0f, -0.38f), glm::vec2(1.0f, 0.0f), glm::vec3(0.0f, 0.0f, 1.0f) },
        { glm::vec3(5.5f, -1.15f, -0.38f), glm::vec2(1.0f, 1.0f), glm::vec3(0.0f, 0.0f, 1.0f) },
        { glm::vec3(1.8f, -1.15f, -0.38f), glm::vec2(0.0f, 1.0f), glm::vec3(0.0f, 0.0f, 1.0f) },
    };
    Mesh wallMesh(wallVertices, quadIndices);
    Mesh floorMesh(floorVertices, quadIndices);
    Mesh plaqueMesh(plaqueVertices, quadIndices);

    unsigned int texWall = loadTexture("wall_stone.png", GL_REPEAT);
    unsigned int texFloor = loadTexture("floor_slab.png", GL_REPEAT);
    unsigned int texBrass = loadTexture("brass.png", GL_REPEAT);
    unsigned int texPlaque = loadTexture("plaque.png", GL_CLAMP_TO_EDGE);

    // Tata letak scene: A = 24 gigi penggerak, B = 12 gigi di kiri A, C = 16 gigi di kanan-atas A
    glm::vec3 gear24Pos = glm::vec3(0.0f, 1.0f, 0.0f);
    glm::vec3 gear12Pos = glm::vec3(-1.8f, 1.0f, 0.0f);
    glm::vec3 gear16Pos = glm::vec3(1.414214f, 2.414214f, 0.0f);
    glm::vec3 pendulumPivot = glm::vec3(0.0f, -0.5f, 0.3f);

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

        glm::mat4 projection = glm::mat4(1.0f);
        if (currMode == PERSPECTIVE)
            projection = glm::perspective(glm::radians(fov), aspect, 0.1f, 100.0f);
        else
        {
            float orthoSize = 4.0f;
            projection = glm::ortho(-orthoSize * aspect, orthoSize * aspect, -orthoSize, orthoSize, 0.1f, 100.0f);
        }
        glm::mat4 view = glm::lookAt(cameraPos, cameraPos + cameraFront, cameraUp);
        glm::mat4 model = glm::mat4(1.0f);

        glUseProgram(objShaderProgram);
        // Sementara: lampu selalu menyala (putih). Raffael mengganti dengan lightOn di tahap 3.
        glUniform3f(glGetUniformLocation(objShaderProgram, "lightColor"), 1.0f, 1.0f, 1.0f);
        glUniform3f(glGetUniformLocation(objShaderProgram, "lightPos"),
            lightPos.x, lightPos.y, lightPos.z);
        glUniform3f(glGetUniformLocation(objShaderProgram, "viewPos"),
            cameraPos.x, cameraPos.y, cameraPos.z);
        glUniform1i(glGetUniformLocation(objShaderProgram, "texture1"), 0);
        glUniformMatrix4fv(glGetUniformLocation(objShaderProgram, "projection"),
            1, GL_FALSE, glm::value_ptr(projection));
        glUniformMatrix4fv(glGetUniformLocation(objShaderProgram, "view"),
            1, GL_FALSE, glm::value_ptr(view));

        // Dinding, lantai, plakat
        glUniformMatrix4fv(glGetUniformLocation(objShaderProgram, "model"),
            1, GL_FALSE, glm::value_ptr(model));
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, texWall);
        wallMesh.Draw(objShaderProgram);
        glBindTexture(GL_TEXTURE_2D, texFloor);
        floorMesh.Draw(objShaderProgram);
        glBindTexture(GL_TEXTURE_2D, texPlaque);
        plaqueMesh.Draw(objShaderProgram);

        // Roda gigi dan bandul: posisi saja (rotasi dan ayunan ditambahkan Raffael)
        glBindTexture(GL_TEXTURE_2D, texBrass);

        model = glm::translate(glm::mat4(1.0f), gear24Pos);
        glUniformMatrix4fv(glGetUniformLocation(objShaderProgram, "model"),
            1, GL_FALSE, glm::value_ptr(model));
        gear24Mesh.Draw(objShaderProgram);

        model = glm::translate(glm::mat4(1.0f), gear12Pos);
        glUniformMatrix4fv(glGetUniformLocation(objShaderProgram, "model"),
            1, GL_FALSE, glm::value_ptr(model));
        gear12Mesh.Draw(objShaderProgram);

        model = glm::translate(glm::mat4(1.0f), gear16Pos);
        glUniformMatrix4fv(glGetUniformLocation(objShaderProgram, "model"),
            1, GL_FALSE, glm::value_ptr(model));
        gear16Mesh.Draw(objShaderProgram);

        model = glm::translate(glm::mat4(1.0f), pendulumPivot);
        glUniformMatrix4fv(glGetUniformLocation(objShaderProgram, "model"),
            1, GL_FALSE, glm::value_ptr(model));
        pendulumMesh.Draw(objShaderProgram);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    gear24Mesh.cleanup();
    gear12Mesh.cleanup();
    gear16Mesh.cleanup();
    pendulumMesh.cleanup();
    wallMesh.cleanup();
    floorMesh.cleanup();
    plaqueMesh.cleanup();
    glDeleteProgram(objShaderProgram);

    glfwTerminate();
    return 0;
}