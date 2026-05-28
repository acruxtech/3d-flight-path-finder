#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <math.h>

#ifdef _WIN32
#include <direct.h>
#else
#include <sys/stat.h>
#include <sys/types.h>
#endif

typedef struct {
    int x1, y1, z1;
    int x2, y2, z2;
} Obstacle;

// Функция для проверки пересечения двух интервалов
int intervals_overlap(int a1, int a2, int b1, int b2) {
    return (a1 <= b2 && b1 <= a2);
}

// Проверка расстояния между новым препятствием и существующим.
// Нам нужно, чтобы зазор между ними был не менее K (размер ЛА).
int check_clearance(Obstacle o1, Obstacle o2, int K) {
    // Раздуваем o1 на K во все стороны
    int ox1 = o1.x1 - K, ox2 = o1.x2 + K;
    int oy1 = o1.y1 - K, oy2 = o1.y2 + K;
    int oz1 = o1.z1 - K, oz2 = o1.z2 + K;
    
    // Если раздутый o1 пересекается с o2, значит зазор меньше K
    return ! (intervals_overlap(ox1, ox2, o2.x1, o2.x2) &&
              intervals_overlap(oy1, oy2, o2.y1, o2.y2) &&
              intervals_overlap(oz1, oz2, o2.z1, o2.z2));
}

int main() {
    int L, W, H;
    int K; // Размер ЛА (куб K x K x K)
    int max_obstacles;
    
    srand(time(NULL));
    
    printf("Введите размеры карты (Длина Ширина Высота): ");
    if (scanf("%d %d %d", &L, &W, &H) != 3) {
        printf("Ошибка ввода.\n");
        return 1;
    }
    
    if (L <= 0 || W <= 0 || H <= 0) {
        printf("Размеры должны быть положительными.\n");
        return 1;
    }
    
    // ЛА — всегда куб, не более 1/7 от карты
    int min_dim = L;
    if (W < min_dim) min_dim = W;
    if (H < min_dim) min_dim = H;
    
    int max_K = min_dim / 7;
    if (max_K < 1) max_K = 1;
    
    printf("Размер ЛА (макс %d): ", max_K);
    if (scanf("%d", &K) != 1) {
        printf("Ошибка ввода.\n");
        return 1;
    }
    
    if (K < 1 || K > max_K) {
        printf("Недопустимый размер ЛА. Установлен размер по умолчанию: %d\n", max_K);
        K = max_K;
    }
    
    printf("Введите желаемое количество препятствий: ");
    if (scanf("%d", &max_obstacles) != 1) {
        printf("Ошибка ввода.\n");
        return 1;
    }
    
    // Выделяем память под препятствия
    Obstacle* list = malloc(max_obstacles * sizeof(Obstacle));
    int count = 0;
    
    double map_volume = (double)L * W * H;
    double max_allowed_volume = map_volume * 0.63; // Не более 63% объема
    double current_volume = 0;
    
    int attempts = 0;
    // Ограничим общее количество попыток генерации, чтобы избежать бесконечного цикла
    while (count < max_obstacles && current_volume < max_allowed_volume && attempts < 5000) {
        attempts++;
        
        // Генерируем случайные размеры и координаты
        int ox1 = rand() % L;
        int oy1 = rand() % W;
        int oz1 = rand() % H;
        
        int o_w = 1 + rand() % (L / 4); // Длина препятствия
        int o_d = 1 + rand() % (W / 4); // Ширина препятствия
        int o_h = 1 + rand() % (H / 4); // Высота препятствия
        
        int ox2 = ox1 + o_w - 1;
        int oy2 = oy1 + o_d - 1;
        int oz2 = oz1 + o_h - 1;
        
        // Проверка выхода за границы карты
        if (ox2 >= L || oy2 >= W || oz2 >= H) continue;
        
        // Размеры не могут быть равны 1/3 стороны карты
        if (o_w == L / 3 || o_d == W / 3 || o_h == H / 3) continue;
        
        Obstacle new_o = {ox1, oy1, oz1, ox2, oy2, oz2};
        double vol = (double)o_w * o_d * o_h;
        
        // Проверяем суммарный объем
        if (current_volume + vol > max_allowed_volume) continue;
        
        // Проверяем пересечения и зазоры со всеми существующими препятствиями
        int valid = 1;
        for (int i = 0; i < count; i++) {
            if (!check_clearance(new_o, list[i], K)) {
                valid = 0;
                break;
            }
        }
        
        if (valid) {
            list[count++] = new_o;
            current_volume += vol;
        }
    }
    
    printf("Сгенерировано препятствий: %d. Общий объем: %.2f%% от карты.\n", 
           count, (current_volume / map_volume) * 100.0);
    
    // Генерация точек А и В
    // Точка А должна быть в безопасном месте (ЛА должен помещаться полностью)
    // ЛА имеет размер K x K x K. Точка А будет левым-нижним-ближним углом ЛА.
    int Ax = -1, Ay = -1, Az = -1;
    int Bx = -1, By = -1, Bz = -1;
    
    // Ищем безопасные координаты для А
    attempts = 0;
    while (attempts < 1000) {
        attempts++;
        int tx = rand() % (L - K + 1);
        int ty = rand() % (W - K + 1);
        int tz = rand() % (H - K + 1);
        
        // Проверяем пересечение ЛА в этой точке с препятствиями
        Obstacle player_box = {tx, ty, tz, tx + K - 1, ty + K - 1, tz + K - 1};
        int ok = 1;
        for (int i = 0; i < count; i++) {
            if (intervals_overlap(player_box.x1, player_box.x2, list[i].x1, list[i].x2) &&
                intervals_overlap(player_box.y1, player_box.y2, list[i].y1, list[i].y2) &&
                intervals_overlap(player_box.z1, player_box.z2, list[i].z1, list[i].z2)) {
                ok = 0;
                break;
            }
        }
        if (ok) {
            Ax = tx; Ay = ty; Az = tz;
            break;
        }
    }
    
    // Ищем безопасные координаты для В
    attempts = 0;
    while (attempts < 1000) {
        attempts++;
        int tx = rand() % (L - K + 1);
        int ty = rand() % (W - K + 1);
        int tz = rand() % (H - K + 1);
        
        // Проверяем расстояние от А, чтобы они не накладывались
        if (abs(tx - Ax) < K && abs(ty - Ay) < K && abs(tz - Az) < K) continue;
        
        Obstacle player_box = {tx, ty, tz, tx + K - 1, ty + K - 1, tz + K - 1};
        int ok = 1;
        for (int i = 0; i < count; i++) {
            if (intervals_overlap(player_box.x1, player_box.x2, list[i].x1, list[i].x2) &&
                intervals_overlap(player_box.y1, player_box.y2, list[i].y1, list[i].y2) &&
                intervals_overlap(player_box.z1, player_box.z2, list[i].z1, list[i].z2)) {
                ok = 0;
                break;
            }
        }
        if (ok) {
            Bx = tx; By = ty; Bz = tz;
            break;
        }
    }
    
    if (Ax == -1 || Bx == -1) {
        printf("Не удалось сгенерировать безопасные точки старта и финиша. Попробуйте еще раз с меньшим числом препятствий.\n");
        free(list);
        return 1;
    }
    
    // Создаем директорию data, если она не существует (кроссплатформенно)
#ifdef _WIN32
    _mkdir("data");
#else
    mkdir("data", 0777);
#endif

    // Записываем карту в файл data/map.txt
    FILE* f = fopen("data/map.txt", "w");
    if (!f) {
        printf("Ошибка при создании файла data/map.txt\n");
        free(list);
        return 1;
    }
    
    fprintf(f, "%d %d %d\n", L, W, H);
    fprintf(f, "%d\n", K);
    fprintf(f, "%d %d %d\n", Ax, Ay, Az);
    fprintf(f, "%d %d %d\n", Bx, By, Bz);
    fprintf(f, "%d\n", count);
    for (int i = 0; i < count; i++) {
        fprintf(f, "%d %d %d %d %d %d\n", list[i].x1, list[i].y1, list[i].z1, 
                                          list[i].x2, list[i].y2, list[i].z2);
    }
    
    fclose(f);
    printf("Файл map.txt успешно записан. Точки старта: (%d,%d,%d), финиша: (%d,%d,%d)\n", 
           Ax, Ay, Az, Bx, By, Bz);
    
    free(list);
    return 0;
}
