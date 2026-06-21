#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <cmath>
#include <iostream>
#include <vector>

const unsigned int SCR_WIDTH = 800;
const unsigned int SCR_HEIGHT = 600;

struct Vertex {
    glm::vec3 position;
    glm::vec3 normal;
};

const char* vertexShaderSource = R"(
#version 330 core

layout(location = 0) in vec3 aPos;
layout(location = 1) in vec3 aNormal;

out vec3 Normal;
out vec3 FragPos;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

void main()
{
    FragPos = vec3(model * vec4(aPos, 1.0));

    Normal = mat3(transpose(inverse(model))) * aNormal;

    gl_Position = projection * view * model * vec4(aPos, 1.0);
}
)";

const char* fragmentShaderSource = R"(
#version 330 core

in vec3 Normal;
in vec3 FragPos;

out vec4 FragColor;

uniform vec3 objectColor;
uniform vec3 viewPos;

void main()
{
    vec3 norm = normalize(Normal);

    vec3 lightDir = normalize(vec3(1.0, 1.0, 1.0));
    vec3 viewDir = normalize(viewPos - FragPos);

    float diff = max(dot(norm, lightDir), 0.0);

    float ambientStrength = 0.20;
    vec3 ambient = ambientStrength * objectColor;

    vec3 lightColor = vec3(1.0, 1.0, 1.0);

    vec3 diffuse = diff * lightColor * objectColor;

    vec3 halfwayDir = normalize(lightDir + viewDir);

    float spec = pow(max(dot(norm, halfwayDir), 0.0), 16.0);

    float specularStrength = 0.50;
    vec3 specular = specularStrength * spec * lightColor;

    vec3 result = ambient + diffuse + specular;

    FragColor = vec4(result, 1.0);
}
)";

void framebuffer_size_callback(GLFWwindow* window, int width, int height)
{
    glViewport(0, 0, width, height);
}

void processInput(GLFWwindow* window)
{
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);
}

unsigned int compileShader(unsigned int type, const char* source)
{
    unsigned int shader = glCreateShader(type);
    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);

    int success;
    char infoLog[512];

    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);

    if (!success) {
        glGetShaderInfoLog(shader, 512, nullptr, infoLog);
        std::cerr << "Erro ao compilar shader:\n" << infoLog << std::endl;
    }

    return shader;
}

unsigned int createShaderProgram()
{
    unsigned int vertexShader = compileShader(GL_VERTEX_SHADER, vertexShaderSource);
    unsigned int fragmentShader = compileShader(GL_FRAGMENT_SHADER, fragmentShaderSource);

    unsigned int shaderProgram = glCreateProgram();

    glAttachShader(shaderProgram, vertexShader);
    glAttachShader(shaderProgram, fragmentShader);
    glLinkProgram(shaderProgram);

    int success;
    char infoLog[512];

    glGetProgramiv(shaderProgram, GL_LINK_STATUS, &success);

    if (!success) {
        glGetProgramInfoLog(shaderProgram, 512, nullptr, infoLog);
        std::cerr << "Erro ao linkar shader program:\n" << infoLog << std::endl;
    }

    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    return shaderProgram;
}

// =====================================================
// CRIAÇÃO DA ESFERA
// =====================================================
//
// A esfera é construída usando coordenadas esféricas:
//
// x = r * sen(phi) * cos(theta)
// y = r * cos(phi)
// z = r * sen(phi) * sen(theta)
//
// theta: percorre a circunferência do anel.
// phi: define a altura e o raio de cada anel.
//
// A esfera é dividida em:
// - slices: divisões ao redor da circunferência.
// - stacks: divisões da esfera do polo superior ao polo inferior.
//
void createSphere(
    std::vector<Vertex>& vertices,
    std::vector<unsigned int>& indices,
    float radius,
    unsigned int slices,
    unsigned int stacks
) {
    vertices.clear();
    indices.clear();

    const float PI = 3.14159265359f;

    float phiStep = PI / static_cast<float>(stacks);
    float thetaStep = 2.0f * PI / static_cast<float>(slices);

    // =====================================================
    // GERAÇÃO DOS VÉRTICES
    // =====================================================
    //
    // O laço externo percorre os anéis da esfera.
    // O laço interno percorre os pontos de cada anel.
    //
    // i = 0 representa o polo superior.
    // i = stacks representa o polo inferior.
    //
    for (unsigned int i = 0; i <= stacks; ++i) {
        float phi = i * phiStep;

        for (unsigned int j = 0; j <= slices; ++j) {
            float theta = j * thetaStep;

            Vertex vertex;

            vertex.position.x =
                radius * std::sin(phi) * std::cos(theta);

            vertex.position.y =
                radius * std::cos(phi);

            vertex.position.z =
                radius * std::sin(phi) * std::sin(theta);

            vertex.normal = glm::normalize(vertex.position);

            vertices.push_back(vertex);
        }
    }

    // Quantidade de vértices em cada anel.
    // Usamos slices + 1 para repetir o primeiro ponto no final,
    // fechando corretamente a circunferência.
    unsigned int ringVertexCount = slices + 1;

    // =====================================================
    // GERAÇÃO DOS ÍNDICES
    // =====================================================
    //
    // Cada região entre dois anéis consecutivos forma pequenos
    // quadriláteros. Como o OpenGL trabalha bem com triângulos,
    // cada quadrilátero é dividido em dois triângulos.
    //
    for (unsigned int i = 0; i < stacks; ++i) {
        for (unsigned int j = 0; j < slices; ++j) {
            unsigned int i0 = i * ringVertexCount + j;
            unsigned int i1 = (i + 1) * ringVertexCount + j;
            unsigned int i2 = (i + 1) * ringVertexCount + (j + 1);
            unsigned int i3 = i * ringVertexCount + (j + 1);

            // Primeiro triângulo
            indices.push_back(i0);
            indices.push_back(i1);
            indices.push_back(i2);

            // Segundo triângulo
            indices.push_back(i0);
            indices.push_back(i2);
            indices.push_back(i3);
        }
    }
}

int main()
{
    glfwInit();

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(
        SCR_WIDTH,
        SCR_HEIGHT,
        "Esfera 3D sem iluminacao",
        nullptr,
        nullptr
    );

    if (window == nullptr) {
        std::cerr << "Erro ao criar janela GLFW." << std::endl;
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        std::cerr << "Erro ao inicializar GLAD." << std::endl;
        return -1;
    }

    glEnable(GL_DEPTH_TEST);

    unsigned int shaderProgram = createShaderProgram();

    std::vector<Vertex> vertices;
    std::vector<unsigned int> indices;

    createSphere(
        vertices,
        indices,
        1.2f,  // raio
        32,    // fatias ao redor da esfera
        16     // divisões verticais
    );

    unsigned int VAO, VBO, EBO;

    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glGenBuffers(1, &EBO);

    glBindVertexArray(VAO);

    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(
        GL_ARRAY_BUFFER,
        vertices.size() * sizeof(Vertex),
        vertices.data(),
        GL_STATIC_DRAW
    );

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
    glBufferData(
        GL_ELEMENT_ARRAY_BUFFER,
        indices.size() * sizeof(unsigned int),
        indices.data(),
        GL_STATIC_DRAW
    );

    glVertexAttribPointer(
        0,
        3,
        GL_FLOAT,
        GL_FALSE,
        sizeof(Vertex),
        (void*)offsetof(Vertex, position)
    );
    glEnableVertexAttribArray(0);

    glVertexAttribPointer(
    1,
    3,
    GL_FLOAT,
    GL_FALSE,
    sizeof(Vertex),
    (void*)offsetof(Vertex, normal)
    );
    glEnableVertexAttribArray(1);

    glBindVertexArray(0);

    while (!glfwWindowShouldClose(window)) {
        processInput(window);

        glClearColor(0.08f, 0.08f, 0.10f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glUseProgram(shaderProgram);

        float time = static_cast<float>(glfwGetTime());

        glm::mat4 model = glm::mat4(1.0f);
        model = glm::rotate(
            model,
            time * glm::radians(25.0f),
            glm::vec3(0.0f, 1.0f, 0.0f)
        );

        glm::mat4 view = glm::lookAt(
            glm::vec3(0.0f, 1.0f, 4.5f),
            glm::vec3(0.0f, 0.0f, 0.0f),
            glm::vec3(0.0f, 1.0f, 0.0f)
        );

        int width, height;
        glfwGetFramebufferSize(window, &width, &height);

        float aspectRatio = static_cast<float>(width) / static_cast<float>(height);

        glm::mat4 projection = glm::perspective(
            glm::radians(45.0f),
            aspectRatio,
            0.1f,
            100.0f
        );

        glUniformMatrix4fv(
            glGetUniformLocation(shaderProgram, "model"),
            1,
            GL_FALSE,
            glm::value_ptr(model)
        );

        glUniformMatrix4fv(
            glGetUniformLocation(shaderProgram, "view"),
            1,
            GL_FALSE,
            glm::value_ptr(view)
        );

        glUniformMatrix4fv(
            glGetUniformLocation(shaderProgram, "projection"),
            1,
            GL_FALSE,
            glm::value_ptr(projection)
        );

        glUniform3f(
            glGetUniformLocation(shaderProgram, "objectColor"),
            0.10f,
            0.45f,
            0.90f
        );
        glUniform3f(
            glGetUniformLocation(shaderProgram, "viewPos"),
            0.0f,
            1.0f,
            4.5f
        );

        glBindVertexArray(VAO);

        // Mostra somente as arestas da esfera.
        //glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);

        glDrawElements(
            GL_TRIANGLES,
            static_cast<unsigned int>(indices.size()),
            GL_UNSIGNED_INT,
            0
        );

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glDeleteVertexArrays(1, &VAO);
    glDeleteBuffers(1, &VBO);
    glDeleteBuffers(1, &EBO);
    glDeleteProgram(shaderProgram);

    glfwTerminate();

    return 0;
}