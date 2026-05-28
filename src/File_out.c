#include <stdio.h>
#include <stdlib.h>
#include "File_out.h"

typedef struct {
    int x1, y1, z1;
    int x2, y2, z2;
} MapObstacle;

void write_projections(const char* map_filename, const char* path_filename) {
    FILE* map_file = fopen(map_filename, "r");
    if (!map_file) {
        printf("Проекции: не удалось открыть файл карты %s\n", map_filename);
        return;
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
        printf("Проекции: неверный формат файла карты.\n");
        fclose(map_file);
        return;
    }
    
    MapObstacle* obstacles = malloc(num_obstacles * sizeof(MapObstacle));
    for (int i = 0; i < num_obstacles; i++) {
        fscanf(map_file, "%d %d %d %d %d %d", 
               &obstacles[i].x1, &obstacles[i].y1, &obstacles[i].z1, 
               &obstacles[i].x2, &obstacles[i].y2, &obstacles[i].z2);
    }
    fclose(map_file);
    
    // Создаем сетки проекций
    char** xoy = malloc(L * sizeof(char*));
    for (int i = 0; i < L; i++) {
        xoy[i] = malloc(W * sizeof(char));
        for (int j = 0; j < W; j++) xoy[i][j] = '.';
    }
    
    char** xoz = malloc(L * sizeof(char*));
    for (int i = 0; i < L; i++) {
        xoz[i] = malloc(H * sizeof(char));
        for (int j = 0; j < H; j++) xoz[i][j] = '.';
    }
    
    char** yoz = malloc(W * sizeof(char*));
    for (int i = 0; i < W; i++) {
        yoz[i] = malloc(H * sizeof(char));
        for (int j = 0; j < H; j++) yoz[i][j] = '.';
    }
    
    // Заполняем препятствиями
    for (int k = 0; k < num_obstacles; k++) {
        MapObstacle o = obstacles[k];
        for (int x = o.x1; x <= o.x2; x++) {
            for (int y = o.y1; y <= o.y2; y++) {
                xoy[x][y] = '#';
            }
        }
        for (int x = o.x1; x <= o.x2; x++) {
            for (int z = o.z1; z <= o.z2; z++) {
                xoz[x][z] = '#';
            }
        }
        for (int y = o.y1; y <= o.y2; y++) {
            for (int z = o.z1; z <= o.z2; z++) {
                yoz[y][z] = '#';
            }
        }
    }
    free(obstacles);
    
    // Заполняем траекторией ЛА
    FILE* path_file = fopen(path_filename, "r");
    if (path_file) {
        int px, py, pz;
        while (fscanf(path_file, "%d %d %d", &px, &py, &pz) == 3) {
            // Отрисовываем ЛА как куб K x K x K
            for (int dx = 0; dx < K; dx++) {
                for (int dy = 0; dy < K; dy++) {
                    for (int dz = 0; dz < K; dz++) {
                        int tx = px + dx;
                        int ty = py + dy;
                        int tz = pz + dz;
                        if (tx >= 0 && tx < L && ty >= 0 && ty < W && tz >= 0 && tz < H) {
                            xoy[tx][ty] = '*';
                            xoz[tx][tz] = '*';
                            yoz[ty][tz] = '*';
                        }
                    }
                }
            }
        }
        fclose(path_file);
    }
    
    // Помечаем старт А и финиш В
    // (Показываем левый-нижний угол ЛА для А и В)
    xoy[Ax][Ay] = 'A';
    xoz[Ax][Az] = 'A';
    yoz[Ay][Az] = 'A';
    
    xoy[Bx][By] = 'B';
    xoz[Bx][Bz] = 'B';
    yoz[By][Bz] = 'B';
    
    // Записываем проекции в конец map.txt
    FILE* map_out = fopen(map_filename, "a");
    if (!map_out) {
        printf("Проекции: не удалось открыть map.txt на запись.\n");
        // Чистим память
        for (int i = 0; i < L; i++) {
            free(xoy[i]);
        }
        free(xoy);
        for (int i = 0; i < L; i++) {
            free(xoz[i]);
        }
        free(xoz);
        for (int i = 0; i < W; i++) {
            free(yoz[i]);
        }
        free(yoz);
        return;
    }
    
    fprintf(map_out, "\n\n========================================\n");
    fprintf(map_out, "2D ПРОЕКЦИИ ТРАЕКТОРИИ И КАРТЫ\n");
    fprintf(map_out, "========================================\n\n");
    
    // Проекция XOY (вид сверху). Строки - Y (от W-1 до 0), столбцы - X (от 0 до L-1)
    fprintf(map_out, "Проекция XOY (Вид сверху: X вправо, Y вверх)\n");
    for (int y = W - 1; y >= 0; y--) {
        for (int x = 0; x < L; x++) {
            fprintf(map_out, "%c ", xoy[x][y]);
        }
        fprintf(map_out, "\n");
    }
    fprintf(map_out, "\n");
    
    // Проекция XOZ (вид сбоку). Строки - Z (от H-1 до 0), столбцы - X (от 0 до L-1)
    fprintf(map_out, "Проекция XOZ (Вид сбоку: X вправо, Z вверх)\n");
    for (int z = H - 1; z >= 0; z--) {
        for (int x = 0; x < L; x++) {
            fprintf(map_out, "%c ", xoz[x][z]);
        }
        fprintf(map_out, "\n");
    }
    fprintf(map_out, "\n");
    
    // Проекция YOZ (вид спереди). Строки - Z (от H-1 до 0), столбцы - Y (от 0 до W-1)
    fprintf(map_out, "Проекция YOZ (Вид спереди: Y вправо, Z вверх)\n");
    for (int z = H - 1; z >= 0; z--) {
        for (int y = 0; y < W; y++) {
            fprintf(map_out, "%c ", yoz[y][z]);
        }
        fprintf(map_out, "\n");
    }
    fprintf(map_out, "\n");
    
    fclose(map_out);
    
    // Чистим память
    for (int i = 0; i < L; i++) {
        free(xoy[i]);
    }
    free(xoy);
    for (int i = 0; i < L; i++) {
        free(xoz[i]);
    }
    free(xoz);
    for (int i = 0; i < W; i++) {
        free(yoz[i]);
    }
    free(yoz);
}
