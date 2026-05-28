#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
#include "Var_str.h"
#include "Alg.h"

// Вспомогательная функция для расчета Евклидова расстояния в 3D
double euclidean_distance(int x1, int y1, int z1, int x2, int y2, int z2) {
    return sqrt((double)(x1 - x2) * (x1 - x2) + 
                (double)(y1 - y2) * (y1 - y2) + 
                (double)(z1 - z2) * (z1 - z2));
}

// Проверка валидности позиции ЛА (куб K x K x K) на карте
int is_valid_position(int x, int y, int z, int L, int W, int H, int K, const char* grid) {
    if (x < 0 || x + K > L) return 0;
    if (y < 0 || y + K > W) return 0;
    if (z < 0 || z + K > H) return 0;
    
    for (int dx = 0; dx < K; dx++) {
        for (int dy = 0; dy < K; dy++) {
            for (int dz = 0; dz < K; dz++) {
                if (grid[(x + dx) * W * H + (y + dy) * H + (z + dz)] == 1) {
                    return 0; // Пересекает препятствие
                }
            }
        }
    }
    return 1;
}

int run_pathfinding(const char* map_filename, const char* log_filename) {
    FILE* map_file = fopen(map_filename, "r");
    if (!map_file) {
        printf("Не удалось открыть файл карты: %s\n", map_filename);
        return 0;
    }
    
    int L, W, H;
    int K;
    int Ax, Ay, Az;
    int Bx, By, Bz;
    int num_obstacles;
    
    if (fscanf(map_file, "%d %d %d", &L, &W, &H) != 3 ||
        fscanf(map_file, "%d", &K) != 1 ||
        fscanf(map_file, "%d %d %d", &Ax, &Ay, &Az) != 3 ||
        fscanf(map_file, "%d %d %d", &Bx, &By, &Bz) != 3 ||
        fscanf(map_file, "%d", &num_obstacles) != 1) {
        printf("Неверный формат файла карты.\n");
        fclose(map_file);
        return 0;
    }
    
    // Выделяем память под 3D-сетку
    char* grid = calloc(L * W * H, sizeof(char));
    for (int i = 0; i < num_obstacles; i++) {
        int ox1, oy1, oz1, ox2, oy2, oz2;
        if (fscanf(map_file, "%d %d %d %d %d %d", &ox1, &oy1, &oz1, &ox2, &oy2, &oz2) != 6) {
            printf("Ошибка чтения препятствий в файле карты.\n");
            free(grid);
            fclose(map_file);
            return 0;
        }
        for (int x = ox1; x <= ox2; x++) {
            for (int y = oy1; y <= oy2; y++) {
                for (int z = oz1; z <= oz2; z++) {
                    grid[x * W * H + y * H + z] = 1;
                }
            }
        }
    }
    fclose(map_file);
    
    FILE* log_file = fopen(log_filename, "w");
    if (!log_file) {
        printf("Не удалось создать лог-файл: %s\n", log_filename);
        free(grid);
        return 0;
    }
    
    fprintf(log_file, "Старт А* алгоритма:\n");
    fprintf(log_file, "Карта: %dx%dx%d, ЛА размер: %d\n", L, W, H, K);
    fprintf(log_file, "Точка старта А: (%d, %d, %d)\n", Ax, Ay, Az);
    fprintf(log_file, "Точка финиша В: (%d, %d, %d)\n\n", Bx, By, Bz);
    
    // Проверка корректности начальной и конечной позиций ЛА
    if (!is_valid_position(Ax, Ay, Az, L, W, H, K, grid)) {
        fprintf(log_file, "Ошибка: Точка старта А находится внутри препятствия или вне границ.\n");
        fclose(log_file);
        free(grid);
        return 0;
    }
    if (!is_valid_position(Bx, By, Bz, L, W, H, K, grid)) {
        fprintf(log_file, "Ошибка: Точка финиша В находится внутри препятствия или вне границ.\n");
        fclose(log_file);
        free(grid);
        return 0;
    }
    
    // Массивы для отслеживания оптимальных стоимостей и родительских направлений
    double* g_score = malloc(L * W * H * sizeof(double));
    char* visited = calloc(L * W * H, sizeof(char));
    
    // Направления для восстановления пути
    int* parent_dx = malloc(L * W * H * sizeof(int));
    int* parent_dy = malloc(L * W * H * sizeof(int));
    int* parent_dz = malloc(L * W * H * sizeof(int));
    
    for (int i = 0; i < L * W * H; i++) {
        g_score[i] = 1e9; // Бесконечность
    }
    
    // Направления обхода (26 направлений в 3D)
    int dirs[26][3] = {
        // 6 осевых
        {1, 0, 0}, {-1, 0, 0}, {0, 1, 0}, {0, -1, 0}, {0, 0, 1}, {0, 0, -1},
        // 12 плоских диагоналей
        {1, 1, 0}, {1, -1, 0}, {-1, 1, 0}, {-1, -1, 0},
        {1, 0, 1}, {1, 0, -1}, {-1, 0, 1}, {-1, 0, -1},
        {0, 1, 1}, {0, 1, -1}, {0, -1, 1}, {0, -1, -1},
        // 8 пространственных диагоналей
        {1, 1, 1}, {1, 1, -1}, {1, -1, 1}, {1, -1, -1},
        {-1, 1, 1}, {-1, 1, -1}, {-1, -1, 1}, {-1, -1, -1}
    };
    
    Node* tail = NULL;
    Node* start_node = NULL;
    create_node(&start_node, Ax, Ay, Az, 0, 0, 0, 0.0, euclidean_distance(Ax, Ay, Az, Bx, By, Bz));
    insert_node(&tail, start_node);
    g_score[Ax * W * H + Ay * H + Az] = 0.0;
    
    int path_found = 0;
    long iterations = 0;
    
    while (tail != NULL) {
        iterations++;
        Node* curr = NULL;
        pop_min_f(&tail, &curr);
        
        if (curr == NULL) break;
        
        int cx = curr->x;
        int cy = curr->y;
        int cz = curr->z;
        int idx = cx * W * H + cy * H + cz;
        
        if (visited[idx]) {
            free(curr);
            continue;
        }
        
        visited[idx] = 1;
        parent_dx[idx] = curr->dx_dir;
        parent_dy[idx] = curr->dy_dir;
        parent_dz[idx] = curr->dz_dir;
        
        fprintf(log_file, "Шаг %ld: Рассматриваем точку (%d, %d, %d) c f=%.2f, g=%.2f\n", 
                iterations, cx, cy, cz, curr->f, curr->g);
        
        // Проверка достижения цели
        if (cx == Bx && cy == By && cz == Bz) {
            path_found = 1;
            free(curr);
            break;
        }
        
        // Сканируем 26 направлений
        for (int i = 0; i < 26; i++) {
            int dx = dirs[i][0];
            int dy = dirs[i][1];
            int dz = dirs[i][2];
            
            // Вектор на цель
            int target_vx = Bx - cx;
            int target_vy = By - cy;
            int target_vz = Bz - cz;
            
            // Проверка, идет ли волна в сторону цели (скалярное произведение > 0)
            int dot_product = dx * target_vx + dy * target_vy + dz * target_vz;
            if (dot_product <= 0) {
                continue; // Направление ведет от цели
            }
            
            int tx = cx + dx;
            int ty = cy + dy;
            int tz = cz + dz;
            double step_cost = sqrt((double)dx * dx + (double)dy * dy + (double)dz * dz);
            
            // Если точка валидна, идем в нее
            if (is_valid_position(tx, ty, tz, L, W, H, K, grid)) {
                double new_g = g_score[idx] + step_cost;
                int tidx = tx * W * H + ty * H + tz;
                if (new_g < g_score[tidx]) {
                    g_score[tidx] = new_g;
                    Node* next_node = NULL;
                    create_node(&next_node, tx, ty, tz, -dx, -dy, -dz, new_g, 
                                euclidean_distance(tx, ty, tz, Bx, By, Bz));
                    insert_node(&tail, next_node);
                }
            } else {
                // Если столкнулись с препятствием, пробуем отразить луч
                // Нормаль к препятствию определяется по заблокированной координате
                int rx = dx;
                int ry = dy;
                int rz = dz;
                
                // Проверяем отдельно по осям, где именно заблокирован проход
                if (!is_valid_position(cx + dx, cy, cz, L, W, H, K, grid)) rx = -dx;
                if (!is_valid_position(cx, cy + dy, cz, L, W, H, K, grid)) ry = -dy;
                if (!is_valid_position(cx, cz, cz + dz, L, W, H, K, grid)) rz = -dz;
                
                // Проверяем, свободна ли отраженная позиция
                int rtx = cx + rx;
                int rty = cy + ry;
                int rtz = cz + rz;
                
                // Отраженный луч должен также вести в сторону цели
                int r_dot_product = rx * target_vx + ry * target_vy + rz * target_vz;
                
                if (r_dot_product > 0 && is_valid_position(rtx, rty, rtz, L, W, H, K, grid)) {
                    double new_g = g_score[idx] + step_cost;
                    int rtidx = rtx * W * H + rty * H + rtz;
                    if (new_g < g_score[rtidx]) {
                        g_score[rtidx] = new_g;
                        Node* next_node = NULL;
                        create_node(&next_node, rtx, rty, rtz, -rx, -ry, -rz, new_g, 
                                    euclidean_distance(rtx, rty, rtz, Bx, By, Bz));
                        insert_node(&tail, next_node);
                        fprintf(log_file, "  -> Отражение луча от препятствия: из (%d,%d,%d) в (%d,%d,%d) направление (%d,%d,%d)\n",
                                cx, cy, cz, rtx, rty, rtz, rx, ry, rz);
                    }
                }
            }
        }
        free(curr);
    }
    
    if (path_found) {
        fprintf(log_file, "\nПуть успешно построен!\n");
        
        FILE* path_file = fopen("data/path.txt", "w");
        
        // Восстановление пути от B к A
        int px = Bx, py = By, pz = Bz;
        fprintf(log_file, "Координаты траектории ЛА (обратный порядок):\n");
        while (px != Ax || py != Ay || pz != Az) {
            fprintf(log_file, "(%d, %d, %d)\n", px, py, pz);
            if (path_file) {
                fprintf(path_file, "%d %d %d\n", px, py, pz);
            }
            int pidx = px * W * H + py * H + pz;
            int dx = parent_dx[pidx];
            int dy = parent_dy[pidx];
            int dz = parent_dz[pidx];
            px += dx;
            py += dy;
            pz += dz;
        }
        fprintf(log_file, "(%d, %d, %d)\n", Ax, Ay, Az);
        if (path_file) {
            fprintf(path_file, "%d %d %d\n", Ax, Ay, Az);
            fclose(path_file);
        }
        printf("Путь успешно найден! Подробности записаны в %s и data/path.txt\n", log_filename);
    } else {
        fprintf(log_file, "\nПуть не найден.\n");
        printf("Путь не найден. См. лог %s\n", log_filename);
    }
    
    // Очистка памяти
    free_list(&tail);
    free(g_score);
    free(visited);
    free(parent_dx);
    free(parent_dy);
    free(parent_dz);
    free(grid);
    fclose(log_file);
    
    return path_found;
}
