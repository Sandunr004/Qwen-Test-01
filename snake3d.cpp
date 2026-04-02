/*
 * 3D Snake Game in C++
 * Uses OpenGL, GLUT, and GLM for 3D rendering
 * 
 * Controls:
 *   Arrow Keys / WASD - Move the snake
 *   Space - Pause/Resume
 *   R - Restart game
 *   ESC - Exit
 * 
 * Compile: g++ -o snake3d snake3d.cpp -lGL -lGLU -lglut -lGLEW -lglfw -lm
 */

#include <GL/glew.h>
#include <GL/freeglut.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <iostream>
#include <vector>
#include <deque>
#include <cstdlib>
#include <ctime>
#include <string>
#include <sstream>

// Window dimensions
const int WINDOW_WIDTH = 800;
const int WINDOW_HEIGHT = 600;

// Game board settings
const int BOARD_SIZE = 20;
const float CUBE_SIZE = 1.0f;

// Game speed (milliseconds between updates)
const int GAME_SPEED = 150;

// Colors
glm::vec3 COLOR_SNAKE_HEAD(0.0f, 1.0f, 0.0f);      // Green
glm::vec3 COLOR_SNAKE_BODY(0.0f, 0.8f, 0.0f);      // Dark green
glm::vec3 COLOR_FOOD(1.0f, 0.0f, 0.0f);            // Red
glm::vec3 COLOR_BOARD(0.3f, 0.3f, 0.5f);           // Blue-gray
glm::vec3 COLOR_GRID(0.5f, 0.5f, 0.5f);            // Gray
glm::vec3 COLOR_BACKGROUND(0.1f, 0.1f, 0.2f);      // Dark blue
glm::vec3 COLOR_TEXT(1.0f, 1.0f, 1.0f);            // White

// Direction enum
enum Direction {
    UP,
    DOWN,
    LEFT,
    RIGHT,
    FORWARD,
    BACKWARD
};

// 3D Position struct
struct Position3D {
    int x, y, z;
    
    Position3D(int x = 0, int y = 0, int z = 0) : x(x), y(y), z(z) {}
    
    bool operator==(const Position3D& other) const {
        return x == other.x && y == other.y && z == other.z;
    }
    
    bool operator!=(const Position3D& other) const {
        return !(*this == other);
    }
};

// Game state
class SnakeGame3D {
private:
    std::deque<Position3D> snake;
    Position3D food;
    Direction currentDirection;
    Direction nextDirection;
    int score;
    bool gameOver;
    bool paused;
    int lastUpdateTime;
    
public:
    SnakeGame3D() {
        reset();
    }
    
    void reset() {
        snake.clear();
        // Start with a snake of length 3 in the center
        snake.push_back(Position3D(BOARD_SIZE/2, BOARD_SIZE/2, BOARD_SIZE/2));
        snake.push_back(Position3D(BOARD_SIZE/2 - 1, BOARD_SIZE/2, BOARD_SIZE/2));
        snake.push_back(Position3D(BOARD_SIZE/2 - 2, BOARD_SIZE/2, BOARD_SIZE/2));
        
        currentDirection = RIGHT;
        nextDirection = RIGHT;
        score = 0;
        gameOver = false;
        paused = false;
        
        spawnFood();
    }
    
    void spawnFood() {
        do {
            food.x = rand() % BOARD_SIZE;
            food.y = rand() % BOARD_SIZE;
            food.z = rand() % BOARD_SIZE;
        } while (isOnSnake(food));
    }
    
    bool isOnSnake(const Position3D& pos) {
        for (const auto& segment : snake) {
            if (segment == pos) return true;
        }
        return false;
    }
    
    void setDirection(Direction dir) {
        // Prevent 180-degree turns
        switch (currentDirection) {
            case UP:
                if (dir != DOWN) nextDirection = dir;
                break;
            case DOWN:
                if (dir != UP) nextDirection = dir;
                break;
            case LEFT:
                if (dir != RIGHT) nextDirection = dir;
                break;
            case RIGHT:
                if (dir != LEFT) nextDirection = dir;
                break;
            case FORWARD:
                if (dir != BACKWARD) nextDirection = dir;
                break;
            case BACKWARD:
                if (dir != FORWARD) nextDirection = dir;
                break;
        }
    }
    
    void update(int currentTime) {
        if (gameOver || paused) return;
        
        if (currentTime - lastUpdateTime < GAME_SPEED) return;
        
        lastUpdateTime = currentTime;
        currentDirection = nextDirection;
        
        // Calculate new head position
        Position3D head = snake.front();
        
        switch (currentDirection) {
            case UP:
                head.y++;
                break;
            case DOWN:
                head.y--;
                break;
            case LEFT:
                head.x--;
                break;
            case RIGHT:
                head.x++;
                break;
            case FORWARD:
                head.z++;
                break;
            case BACKWARD:
                head.z--;
                break;
        }
        
        // Check wall collision
        if (head.x < 0 || head.x >= BOARD_SIZE ||
            head.y < 0 || head.y >= BOARD_SIZE ||
            head.z < 0 || head.z >= BOARD_SIZE) {
            gameOver = true;
            return;
        }
        
        // Check self collision
        if (isOnSnake(head)) {
            gameOver = true;
            return;
        }
        
        // Add new head
        snake.push_front(head);
        
        // Check food collision
        if (head == food) {
            score += 10;
            spawnFood();
        } else {
            // Remove tail if no food eaten
            snake.pop_back();
        }
    }
    
    // Getters
    const std::deque<Position3D>& getSnake() const { return snake; }
    const Position3D& getFood() const { return food; }
    int getScore() const { return score; }
    bool isGameOver() const { return gameOver; }
    bool isPaused() const { return paused; }
    
    void togglePause() { paused = !paused; }
};

// Global game instance
SnakeGame3D game;

// Camera variables
float cameraAngleX = 30.0f;
float cameraAngleY = 45.0f;
float cameraDistance = 50.0f;

// Mouse state
bool g_mouseFirst = true;

// Shader program ID
GLuint shaderProgram;

// VAO and VBO IDs
GLuint cubeVAO, cubeVBO, cubeEBO;

// Matrix locations
GLuint modelLoc, viewLoc, projectionLoc;
GLuint colorLoc;

// Initialize GLEW
void initGLEW() {
    glewExperimental = GL_TRUE;
    GLenum err = glewInit();
    if (err != GLEW_OK) {
        std::cerr << "Error initializing GLEW: " << glewGetErrorString(err) << std::endl;
        exit(1);
    }
}

// Vertex shader source
const char* vertexShaderSource = R"(
#version 330 core
layout (location = 0) in vec3 aPos;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

void main() {
    gl_Position = projection * view * model * vec4(aPos, 1.0);
}
)";

// Fragment shader source
const char* fragmentShaderSource = R"(
#version 330 core
uniform vec3 color;
out vec4 FragColor;

void main() {
    FragColor = vec4(color, 1.0);
}
)";

// Compile shader
GLuint compileShader(GLenum type, const char* source) {
    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &source, NULL);
    glCompileShader(shader);
    
    GLint success;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (!success) {
        GLchar infoLog[512];
        glGetShaderInfoLog(shader, 512, NULL, infoLog);
        std::cerr << "Shader compilation error: " << infoLog << std::endl;
    }
    
    return shader;
}

// Create shader program
GLuint createShaderProgram() {
    GLuint vertexShader = compileShader(GL_VERTEX_SHADER, vertexShaderSource);
    GLuint fragmentShader = compileShader(GL_FRAGMENT_SHADER, fragmentShaderSource);
    
    GLuint program = glCreateProgram();
    glAttachShader(program, vertexShader);
    glAttachShader(program, fragmentShader);
    glLinkProgram(program);
    
    GLint success;
    glGetProgramiv(program, GL_LINK_STATUS, &success);
    if (!success) {
        GLchar infoLog[512];
        glGetProgramInfoLog(program, 512, NULL, infoLog);
        std::cerr << "Shader linking error: " << infoLog << std::endl;
    }
    
    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);
    
    return program;
}

// Setup cube geometry
void setupCube() {
    float vertices[] = {
        // Front face
        -0.5f, -0.5f,  0.5f,
         0.5f, -0.5f,  0.5f,
         0.5f,  0.5f,  0.5f,
        -0.5f,  0.5f,  0.5f,
        // Back face
        -0.5f, -0.5f, -0.5f,
         0.5f, -0.5f, -0.5f,
         0.5f,  0.5f, -0.5f,
        -0.5f,  0.5f, -0.5f,
    };
    
    unsigned int indices[] = {
        // Front
        0, 1, 2, 2, 3, 0,
        // Back
        5, 4, 7, 7, 6, 5,
        // Left
        4, 0, 3, 3, 7, 4,
        // Right
        1, 5, 6, 6, 2, 1,
        // Top
        3, 2, 6, 6, 7, 3,
        // Bottom
        4, 5, 1, 1, 0, 4,
    };
    
    glGenVertexArrays(1, &cubeVAO);
    glGenBuffers(1, &cubeVBO);
    glGenBuffers(1, &cubeEBO);
    
    glBindVertexArray(cubeVAO);
    
    glBindBuffer(GL_ARRAY_BUFFER, cubeVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
    
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, cubeEBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);
    
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    
    glBindVertexArray(0);
}

// Draw a cube at the specified position with the given color
void drawCube(float x, float y, float z, const glm::vec3& color) {
    glm::mat4 model = glm::mat4(1.0f);
    model = glm::translate(model, glm::vec3(x, y, z));
    model = glm::scale(model, glm::vec3(CUBE_SIZE, CUBE_SIZE, CUBE_SIZE));
    
    glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(model));
    glUniform3fv(colorLoc, 1, glm::value_ptr(color));
    
    glBindVertexArray(cubeVAO);
    glDrawElements(GL_TRIANGLES, 36, GL_UNSIGNED_INT, 0);
    glBindVertexArray(0);
}

// Draw the game board (grid)
void drawBoard() {
    glUseProgram(0); // Use fixed-function pipeline for lines
    
    glColor3fv(glm::value_ptr(COLOR_GRID));
    
    float offset = BOARD_SIZE / 2.0f;
    
    // Draw grid on all three planes
    glBegin(GL_LINES);
    
    // XY plane grids (for each Z level)
    for (int z = 0; z <= BOARD_SIZE; z++) {
        float zz = z - offset;
        for (int i = 0; i <= BOARD_SIZE; i++) {
            float pos = i - offset;
            glVertex3f(-offset, pos, zz);
            glVertex3f(offset, pos, zz);
            glVertex3f(pos, -offset, zz);
            glVertex3f(pos, offset, zz);
        }
    }
    
    glEnd();
    
    glUseProgram(shaderProgram); // Switch back to shader
}

// Draw the snake
void drawSnake() {
    const auto& snake = game.getSnake();
    
    // Draw head
    if (!snake.empty()) {
        const auto& head = snake.front();
        drawCube(head.x - BOARD_SIZE/2.0f + 0.5f, 
                 head.y - BOARD_SIZE/2.0f + 0.5f, 
                 head.z - BOARD_SIZE/2.0f + 0.5f, 
                 COLOR_SNAKE_HEAD);
    }
    
    // Draw body
    for (size_t i = 1; i < snake.size(); i++) {
        const auto& segment = snake[i];
        drawCube(segment.x - BOARD_SIZE/2.0f + 0.5f, 
                 segment.y - BOARD_SIZE/2.0f + 0.5f, 
                 segment.z - BOARD_SIZE/2.0f + 0.5f, 
                 COLOR_SNAKE_BODY);
    }
}

// Draw the food
void drawFood() {
    const auto& food = game.getFood();
    drawCube(food.x - BOARD_SIZE/2.0f + 0.5f, 
             food.y - BOARD_SIZE/2.0f + 0.5f, 
             food.z - BOARD_SIZE/2.0f + 0.5f, 
             COLOR_FOOD);
}

// Render text (simple bitmap font)
void renderText(const std::string& text, int x, int y) {
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    gluOrtho2D(0, WINDOW_WIDTH, 0, WINDOW_HEIGHT);
    
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
    
    glRasterPos2i(x, y);
    
    for (char c : text) {
        glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, c);
    }
    
    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
}

// Display callback
void display() {
    glClearColor(COLOR_BACKGROUND.r, COLOR_BACKGROUND.g, COLOR_BACKGROUND.b, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    
    glEnable(GL_DEPTH_TEST);
    
    // Setup camera
    glm::mat4 view = glm::lookAt(
        glm::vec3(cameraDistance * sin(glm::radians(cameraAngleX)) * cos(glm::radians(cameraAngleY)),
                  cameraDistance * cos(glm::radians(cameraAngleX)),
                  cameraDistance * sin(glm::radians(cameraAngleX)) * sin(glm::radians(cameraAngleY))),
        glm::vec3(0.0f, 0.0f, 0.0f),
        glm::vec3(0.0f, 1.0f, 0.0f)
    );
    
    glm::mat4 projection = glm::perspective(glm::radians(45.0f), 
                                            (float)WINDOW_WIDTH / (float)WINDOW_HEIGHT, 
                                            0.1f, 1000.0f);
    
    glUseProgram(shaderProgram);
    glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));
    glUniformMatrix4fv(projectionLoc, 1, GL_FALSE, glm::value_ptr(projection));
    
    // Draw game elements
    drawBoard();
    drawSnake();
    drawFood();
    
    glUseProgram(0);
    
    // Draw UI text
    glColor3fv(glm::value_ptr(COLOR_TEXT));
    
    std::stringstream scoreText;
    scoreText << "Score: " << game.getScore();
    renderText(scoreText.str(), 10, WINDOW_HEIGHT - 30);
    
    if (game.isPaused()) {
        renderText("PAUSED", WINDOW_WIDTH/2 - 40, WINDOW_HEIGHT/2);
    }
    
    if (game.isGameOver()) {
        renderText("GAME OVER", WINDOW_WIDTH/2 - 50, WINDOW_HEIGHT/2 + 20);
        renderText("Press R to restart", WINDOW_WIDTH/2 - 70, WINDOW_HEIGHT/2 - 20);
    }
    
    // Instructions
    renderText("Arrow Keys/WASD: Move | Space: Pause | R: Restart | Mouse: Rotate View", 10, 20);
    
    glutSwapBuffers();
}

// Timer callback for game updates
void timer(int value) {
    int currentTime = glutGet(GLUT_ELAPSED_TIME);
    game.update(currentTime);
    glutPostRedisplay();
    glutTimerFunc(GAME_SPEED, timer, 0);
}

// Keyboard callback
void keyboard(unsigned char key, int x, int y) {
    switch (key) {
        case 27: // ESC
            exit(0);
            break;
        case ' ':
        case 'p':
        case 'P':
            game.togglePause();
            break;
        case 'r':
        case 'R':
            game.reset();
            break;
        case 'w':
        case 'W':
            game.setDirection(UP);
            break;
        case 's':
        case 'S':
            game.setDirection(DOWN);
            break;
        case 'a':
        case 'A':
            game.setDirection(LEFT);
            break;
        case 'd':
        case 'D':
            game.setDirection(RIGHT);
            break;
        case 'q':
        case 'Q':
            game.setDirection(FORWARD);
            break;
        case 'e':
        case 'E':
            game.setDirection(BACKWARD);
            break;
    }
}

// Special keys callback (arrow keys)
void specialKeys(int key, int x, int y) {
    switch (key) {
        case GLUT_KEY_UP:
            game.setDirection(UP);
            break;
        case GLUT_KEY_DOWN:
            game.setDirection(DOWN);
            break;
        case GLUT_KEY_LEFT:
            game.setDirection(LEFT);
            break;
        case GLUT_KEY_RIGHT:
            game.setDirection(RIGHT);
            break;
        case GLUT_KEY_PAGE_UP:
            game.setDirection(FORWARD);
            break;
        case GLUT_KEY_PAGE_DOWN:
            game.setDirection(BACKWARD);
            break;
    }
}

// Mouse motion callback for camera rotation
void mouseMotion(int x, int y) {
    static int lastX = 0;
    static int lastY = 0;
    
    if (g_mouseFirst) {
        lastX = x;
        lastY = y;
        g_mouseFirst = false;
        return;
    }
    
    int dx = x - lastX;
    int dy = y - lastY;
    
    cameraAngleY += dx * 0.5f;
    cameraAngleX += dy * 0.5f;
    
    // Clamp vertical angle
    if (cameraAngleX > 89.0f) cameraAngleX = 89.0f;
    if (cameraAngleX < -89.0f) cameraAngleX = -89.0f;
    
    lastX = x;
    lastY = y;
    
    glutPostRedisplay();
}

// Mouse button callback
void mouseButton(int button, int state, int x, int y) {
    if (button == GLUT_LEFT_BUTTON && state == GLUT_DOWN) {
        g_mouseFirst = true; // Reset mouse motion tracking
    }
}

// Mouse wheel callback for zooming
void mouseWheel(int wheel, int direction, int x, int y) {
    if (direction > 0) {
        cameraDistance -= 2.0f;
    } else {
        cameraDistance += 2.0f;
    }
    
    // Clamp distance
    if (cameraDistance < 20.0f) cameraDistance = 20.0f;
    if (cameraDistance > 100.0f) cameraDistance = 100.0f;
    
    glutPostRedisplay();
}

// Reshape callback
void reshape(int width, int height) {
    glViewport(0, 0, width, height);
}

// Initialize OpenGL
void initOpenGL() {
    initGLEW();
    
    shaderProgram = createShaderProgram();
    glUseProgram(shaderProgram);
    
    // Get uniform locations
    modelLoc = glGetUniformLocation(shaderProgram, "model");
    viewLoc = glGetUniformLocation(shaderProgram, "view");
    projectionLoc = glGetUniformLocation(shaderProgram, "projection");
    colorLoc = glGetUniformLocation(shaderProgram, "color");
    
    setupCube();
    
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);
}

// Print controls
void printControls() {
    std::cout << "=== 3D Snake Game Controls ===" << std::endl;
    std::cout << "Arrow Keys / WASD: Move in X/Y plane" << std::endl;
    std::cout << "Q/E or Page Up/Down: Move in Z axis (forward/backward)" << std::endl;
    std::cout << "Space / P: Pause/Resume" << std::endl;
    std::cout << "R: Restart game" << std::endl;
    std::cout << "Mouse drag: Rotate camera" << std::endl;
    std::cout << "Mouse wheel: Zoom in/out" << std::endl;
    std::cout << "ESC: Exit" << std::endl;
    std::cout << "==============================" << std::endl;
}

int main(int argc, char** argv) {
    srand(time(NULL));
    
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
    glutInitWindowSize(WINDOW_WIDTH, WINDOW_HEIGHT);
    glutCreateWindow("3D Snake Game");
    
    initOpenGL();
    printControls();
    
    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutKeyboardFunc(keyboard);
    glutSpecialFunc(specialKeys);
    glutMotionFunc(mouseMotion);
    glutMouseFunc(mouseButton);
    glutMouseWheelFunc(mouseWheel);
    glutTimerFunc(GAME_SPEED, timer, 0);
    
    std::cout << "Starting 3D Snake Game..." << std::endl;
    std::cout << "Use arrow keys or WASD to move the snake." << std::endl;
    std::cout << "Collect red food cubes to grow and score points!" << std::endl;
    std::cout << "Avoid hitting walls or yourself!" << std::endl;
    
    glutMainLoop();
    
    return 0;
}
