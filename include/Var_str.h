#ifndef VAR_STR_H
#define VAR_STR_H

typedef struct Node {
    int x;
    int y;
    int z;
    int dx_dir;
    int dy_dir;
    int dz_dir;
    double g;
    double h;
    double f;
    struct Node* next;
} Node;

/* 
 * Выделение динамической памяти для нового узла.
 * Результат возвращается по указателю в параметр result.
 */
void create_node(Node** result, int x, int y, int z, int dx_dir, int dy_dir, int dz_dir, double g, double h);

/*
 * Добавление узла в однонаправленный кольцевой список.
 * Список идентифицируется указателем на хвостовой элемент (tail).
 */
void insert_node(Node** tail, Node* new_node);

/*
 * Извлечение (поиск и удаление) узла с минимальным значением f из списка.
 * Результат возвращается по указателю в параметр result.
 */
void pop_min_f(Node** tail, Node** result);

/*
 * Освобождение памяти, занятой списком.
 */
void free_list(Node** tail);

/*
 * Проверка списка на пустоту.
 * Результат (1 - пуст, 0 - не пуст) возвращается в result.
 */
void is_empty(Node* tail, int* result);

#endif /* VAR_STR_H */
