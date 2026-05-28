#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

typedef struct {
    float x1, y1, z1;
    float x2, y2, z2;
} Obstacle;

typedef struct {
    float x, y, z;
} Point3D;

// Параметры карты и траектории
int L, W, H;
int K;
float Ax, Ay, Az;
float Bx, By, Bz;
int num_obstacles = 0;
Obstacle* obstacles = NULL;

int path_len = 0;
Point3D* path = NULL;

// Переменные вращения камеры
float cam_yaw = 45.0f;   // Угол вращения вокруг оси Z (в градусах)
float cam_pitch = 30.0f; // Угол наклона камеры (в градусах)
float cam_zoom = 1.5f;   // Множитель расстояния камеры
double last_mouse_x, last_mouse_y;
int mouse_pressed = 0;

// Загрузка карты из data/map.txt
int load_map() {
    FILE* file = fopen("data/map.txt", "r");
    if (!file) {
        printf("Не удалось открыть data/map.txt для визуализации.\n");
        return 0;
    }
    
    int ax_i, ay_i, az_i;
    int bx_i, by_i, bz_i;
    
    if (fscanf(file, "%d %d %d", &L, &W, &H) != 3 ||
        fscanf(file, "%d", &K) != 1 ||
        fscanf(file, "%d %d %d", &ax_i, &ay_i, &az_i) != 3 ||
        fscanf(file, "%d %d %d", &bx_i, &by_i, &bz_i) != 3 ||
        fscanf(file, "%d", &num_obstacles) != 1) {
        printf("Неверный формат data/map.txt\n");
        fclose(file);
        return 0;
    }
    
    Ax = (float)ax_i; Ay = (float)ay_i; Az = (float)az_i;
    Bx = (float)bx_i; By = (float)by_i; Bz = (float)bz_i;
    
    obstacles = malloc(num_obstacles * sizeof(Obstacle));
    for (int i = 0; i < num_obstacles; i++) {
        fscanf(file, "%f %f %f %f %f %f", 
               &obstacles[i].x1, &obstacles[i].y1, &obstacles[i].z1,
               &obstacles[i].x2, &obstacles[i].y2, &obstacles[i].z2);
    }
    fclose(file);
    return 1;
}

// Загрузка пути из data/path.txt
int load_path() {
    FILE* file = fopen("data/path.txt", "r");
    if (!file) {
        printf("Не удалось открыть data/path.txt для визуализации. Показываем только карту.\n");
        return 0;
    }
    
    int capacity = 100;
    path = malloc(capacity * sizeof(Point3D));
    
    float px, py, pz;
    while (fscanf(file, "%f %f %f", &px, &py, &pz) == 3) {
        if (path_len >= capacity) {
            capacity *= 2;
            path = realloc(path, capacity * sizeof(Point3D));
        }
        path[path_len].x = px;
        path[path_len].y = py;
        path[path_len].z = pz;
        path_len++;
    }
    fclose(file);
    return 1;
}

// Отрисовка параллелепипеда
void draw_box(float x1, float y1, float z1, float x2, float y2, float z2) {
    glBegin(GL_QUADS);
    
    // Передняя грань (+Y)
    glNormal3f(0.0f, 1.0f, 0.0f);
    glVertex3f(x1, y2, z1);
    glVertex3f(x2, y2, z1);
    glVertex3f(x2, y2, z2);
    glVertex3f(x1, y2, z2);
    
    // Задняя грань (-Y)
    glNormal3f(0.0f, -1.0f, 0.0f);
    glVertex3f(x1, y1, z1);
    glVertex3f(x1, y1, z2);
    glVertex3f(x2, y1, z2);
    glVertex3f(x2, y1, z1);
    
    // Левая грань (-X)
    glNormal3f(-1.0f, 0.0f, 0.0f);
    glVertex3f(x1, y1, z1);
    glVertex3f(x1, y2, z1);
    glVertex3f(x1, y2, z2);
    glVertex3f(x1, y1, z2);
    
    // Правая грань (+X)
    glNormal3f(1.0f, 0.0f, 0.0f);
    glVertex3f(x2, y1, z1);
    glVertex3f(x2, y1, z2);
    glVertex3f(x2, y2, z2);
    glVertex3f(x2, y2, z1);
    
    // Верхняя грань (+Z)
    glNormal3f(0.0f, 0.0f, 1.0f);
    glVertex3f(x1, y1, z2);
    glVertex3f(x1, y2, z2);
    glVertex3f(x2, y2, z2);
    glVertex3f(x2, y1, z2);
    
    // Нижняя грань (-Z)
    glNormal3f(0.0f, 0.0f, -1.0f);
    glVertex3f(x1, y1, z1);
    glVertex3f(x2, y1, z1);
    glVertex3f(x2, y2, z1);
    glVertex3f(x1, y2, z1);
    
    glEnd();
}

// Отрисовка проволочного каркаса параллелепипеда
void draw_wire_box(float x1, float y1, float z1, float x2, float y2, float z2) {
    glBegin(GL_LINES);
    
    // Нижний контур
    glVertex3f(x1, y1, z1); glVertex3f(x2, y1, z1);
    glVertex3f(x2, y1, z1); glVertex3f(x2, y2, z1);
    glVertex3f(x2, y2, z1); glVertex3f(x1, y2, z1);
    glVertex3f(x1, y2, z1); glVertex3f(x1, y1, z1);
    
    // Верхний контур
    glVertex3f(x1, y1, z2); glVertex3f(x2, y1, z2);
    glVertex3f(x2, y1, z2); glVertex3f(x2, y2, z2);
    glVertex3f(x2, y2, z2); glVertex3f(x1, y2, z2);
    glVertex3f(x1, y2, z2); glVertex3f(x1, y1, z2);
    
    // Вертикальные стойки
    glVertex3f(x1, y1, z1); glVertex3f(x1, y1, z2);
    glVertex3f(x2, y1, z1); glVertex3f(x2, y1, z2);
    glVertex3f(x2, y2, z1); glVertex3f(x2, y2, z2);
    glVertex3f(x1, y2, z1); glVertex3f(x1, y2, z2);
    
    glEnd();
}

// Callback мыши
void mouse_button_callback(GLFWwindow* window, int button, int action, int mods) {
    (void)mods;
    if (button == GLFW_MOUSE_BUTTON_LEFT) {
        if (action == GLFW_PRESS) {
            mouse_pressed = 1;
            glfwGetCursorPos(window, &last_mouse_x, &last_mouse_y);
        } else if (action == GLFW_RELEASE) {
            mouse_pressed = 0;
        }
    }
}

// Callback перемещения мыши
void cursor_position_callback(GLFWwindow* window, double xpos, double ypos) {
    (void)window;
    if (mouse_pressed) {
        float dx = (float)(xpos - last_mouse_x);
        float dy = (float)(ypos - last_mouse_y);
        cam_yaw += dx * 0.5f;
        cam_pitch += dy * 0.5f;
        
        if (cam_pitch > 89.0f) cam_pitch = 89.0f;
        if (cam_pitch < -89.0f) cam_pitch = -89.0f;
        
        last_mouse_x = xpos;
        last_mouse_y = ypos;
    }
}

// Callback прокрутки мыши для зума
void scroll_callback(GLFWwindow* window, double xoffset, double yoffset) {
    (void)window;
    (void)xoffset;
    cam_zoom -= (float)yoffset * 0.1f;
    if (cam_zoom < 0.2f) cam_zoom = 0.2f;
    if (cam_zoom > 5.0f) cam_zoom = 5.0f;
}

int main() {
    if (!load_map()) return 1;
    load_path();
    
    // Инициализация GLFW
    if (!glfwInit()) {
        printf("Не удалось инициализировать GLFW\n");
        return 1;
    }
    
    // Создание окна
    GLFWwindow* window = glfwCreateWindow(1024, 768, "3D Trajectory Visualization", NULL, NULL);
    if (!window) {
        printf("Не удалось создать окно GLFW\n");
        glfwTerminate();
        return 1;
    }
    
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1); // Вертикальная синхронизация
    
    // Инициализация GLEW
    glewExperimental = GL_TRUE;
    if (glewInit() != GLEW_OK) {
        printf("Не удалось инициализировать GLEW\n");
        glfwDestroyWindow(window);
        glfwTerminate();
        return 1;
    }
    
    // Настройка обработчиков событий мыши
    glfwSetMouseButtonCallback(window, mouse_button_callback);
    glfwSetCursorPosCallback(window, cursor_position_callback);
    glfwSetScrollCallback(window, scroll_callback);
    
    // Настройка рендеринга OpenGL
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    glEnable(GL_COLOR_MATERIAL);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    
    // Параметры освещения
    GLfloat light_pos[] = { (float)L, (float)W, (float)H * 2.0f, 1.0f };
    GLfloat light_ambient[] = { 0.3f, 0.3f, 0.3f, 1.0f };
    GLfloat light_diffuse[] = { 0.8f, 0.8f, 0.8f, 1.0f };
    glLightfv(GL_LIGHT0, GL_POSITION, light_pos);
    glLightfv(GL_LIGHT0, GL_AMBIENT, light_ambient);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, light_diffuse);
    
    float center_x = L / 2.0f;
    float center_y = W / 2.0f;
    float center_z = H / 2.0f;
    float max_dim = (float)(L > W ? (L > H ? L : H) : (W > H ? W : H));
    
    printf("\nУправление 3D-окном:\n");
    printf("- Зажмите левую кнопку мыши и двигайте, чтобы вращать камеру.\n");
    printf("- Используйте колесико мыши для приближения/удаления.\n");
    
    while (!glfwWindowShouldClose(window)) {
        int width, height;
        glfwGetFramebufferSize(window, &width, &height);
        glViewport(0, 0, width, height);
        
        glClearColor(0.12f, 0.12f, 0.15f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        
        // Настройка матрицы проекции
        glMatrixMode(GL_PROJECTION);
        glLoadIdentity();
        float aspect = (float)width / (float)height;
        // Простая матрица перспективы вручную
        float fov = 45.0f;
        float znear = 0.1f;
        float zfar = max_dim * 10.0f;
        float f = 1.0f / tanf(fov * (float)M_PI / 360.0f);
        float proj_matrix[16] = {
            f / aspect, 0, 0, 0,
            0, f, 0, 0,
            0, 0, (zfar + znear) / (znear - zfar), -1,
            0, 0, (2 * zfar * znear) / (znear - zfar), 0
        };
        glMultMatrixf(proj_matrix);
        
        // Настройка матрицы вида
        glMatrixMode(GL_MODELVIEW);
        glLoadIdentity();
        
        // Вычисляем положение камеры в сферических координатах
        float rad_pitch = cam_pitch * (float)M_PI / 180.0f;
        float rad_yaw = cam_yaw * (float)M_PI / 180.0f;
        float dist = max_dim * 1.8f * cam_zoom;
        
        float cam_x = center_x + dist * cosf(rad_pitch) * cosf(rad_yaw);
        float cam_y = center_y + dist * cosf(rad_pitch) * sinf(rad_yaw);
        float cam_z = center_z + dist * sinf(rad_pitch);
        
        // Простая реализация gluLookAt
        float f_vec[3] = { center_x - cam_x, center_y - cam_y, center_z - cam_z };
        float f_len = sqrtf(f_vec[0]*f_vec[0] + f_vec[1]*f_vec[1] + f_vec[2]*f_vec[2]);
        f_vec[0]/=f_len; f_vec[1]/=f_len; f_vec[2]/=f_len;
        
        float up_vec[3] = { 0, 0, 1 }; // Z - вверх
        // cross product cross(f, up) -> s
        float s_vec[3] = {
            f_vec[1]*up_vec[2] - f_vec[2]*up_vec[1],
            f_vec[2]*up_vec[0] - f_vec[0]*up_vec[2],
            f_vec[0]*up_vec[1] - f_vec[1]*up_vec[0]
        };
        float s_len = sqrtf(s_vec[0]*s_vec[0] + s_vec[1]*s_vec[1] + s_vec[2]*s_vec[2]);
        s_vec[0]/=s_len; s_vec[1]/=s_len; s_vec[2]/=s_len;
        
        // cross(s, f) -> u
        float u_vec[3] = {
            s_vec[1]*f_vec[2] - s_vec[2]*f_vec[1],
            s_vec[2]*f_vec[0] - s_vec[0]*f_vec[2],
            s_vec[0]*f_vec[1] - s_vec[1]*f_vec[0]
        };
        
        float view_matrix[16] = {
            s_vec[0], u_vec[0], -f_vec[0], 0,
            s_vec[1], u_vec[1], -f_vec[1], 0,
            s_vec[2], u_vec[2], -f_vec[2], 0,
            0, 0, 0, 1
        };
        glMultMatrixf(view_matrix);
        glTranslatef(-cam_x, -cam_y, -cam_z);
        
        // 1. Отрисовка сетки границ карты
        glDisable(GL_LIGHTING);
        glColor3f(0.4f, 0.4f, 0.4f);
        draw_wire_box(0, 0, 0, (float)L, (float)W, (float)H);
        
        // Вспомогательная сетка снизу
        glBegin(GL_LINES);
        for (int i = 0; i <= L; i++) {
            glVertex3f((float)i, 0, 0); glVertex3f((float)i, (float)W, 0);
        }
        for (int j = 0; j <= W; j++) {
            glVertex3f(0, (float)j, 0); glVertex3f((float)L, (float)j, 0);
        }
        glEnd();
        glEnable(GL_LIGHTING);
        
        // 2. Отрисовка препятствий (полупрозрачный серый)
        glColor4f(0.5f, 0.5f, 0.6f, 0.75f);
        for (int i = 0; i < num_obstacles; i++) {
            Obstacle o = obstacles[i];
            draw_box(o.x1, o.y1, o.z1, o.x2 + 1.0f, o.y2 + 1.0f, o.z2 + 1.0f);
        }
        
        // 3. Отрисовка точек Старта и Финиша (куб размера K x K x K)
        // Старт (Зеленый)
        glColor3f(0.1f, 0.8f, 0.1f);
        draw_box(Ax, Ay, Az, Ax + K, Ay + K, Az + K);
        
        // Финиш (Красный)
        glColor3f(0.8f, 0.1f, 0.1f);
        draw_box(Bx, By, Bz, Bx + K, By + K, Bz + K);
        
        // 4. Отрисовка траектории полета ЛА (Желтые отрезки и кубики)
        if (path_len > 0) {
            glDisable(GL_LIGHTING);
            glLineWidth(4.0f);
            glColor3f(1.0f, 0.8f, 0.0f);
            glBegin(GL_LINE_STRIP);
            for (int i = 0; i < path_len; i++) {
                // Центр ЛА на каждом шаге
                glVertex3f(path[i].x + K/2.0f, path[i].y + K/2.0f, path[i].z + K/2.0f);
            }
            glEnd();
            glEnable(GL_LIGHTING);
            
            // Рисуем узлы пути как маленькие кубики
            glColor3f(1.0f, 0.5f, 0.0f);
            for (int i = 0; i < path_len; i++) {
                float size = 0.2f;
                float cx = path[i].x + K/2.0f;
                float cy = path[i].y + K/2.0f;
                float cz = path[i].z + K/2.0f;
                draw_box(cx - size, cy - size, cz - size, cx + size, cy + size, cz + size);
            }
        }
        
        glfwSwapBuffers(window);
        glfwPollEvents();
    }
    
    // Освобождение ресурсов
    free(obstacles);
    free(path);
    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
