#include <stdio.h>
#include <stdlib.h>
#include "Alg.h"
#include "File_out.h"

int main() {
    printf("Запуск поиска траектории ЛА...\n");
    
    // Выполняем алгоритм А*
    int success = run_pathfinding("data/map.txt", "data/log.txt");
    
    if (success) {
        // Создаем 2D проекции и записываем их в data/map.txt
        write_projections("data/map.txt", "data/path.txt");
        
        // Запуск программы graph_out в зависимости от ОС
        int ret = -1;
#ifdef _WIN32
        // На Windows пробуем запустить из той же папки (VS) или из папки bin (MinGW)
        ret = system("graph_out.exe");
        if (ret != 0) {
            ret = system("bin\\graph_out.exe");
        }
#else
        // На Linux/Unix
        ret = system("./bin/graph_out");
#endif
        if (ret != 0) {
            printf("Предупреждение: не удалось автоматически запустить 3D-визуализатор.\n");
            printf("Вы можете запустить его вручную:\n");
            printf("  На Linux: ./bin/graph_out\n");
            printf("  На Windows: graph_out.exe (или bin\\graph_out.exe)\n");
        }
    } else {
        printf("Ошибка: путь не найден. Проверьте data/log.txt\n");
    }
    
    return 0;
}
