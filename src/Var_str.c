#include <stdio.h>
#include <stdlib.h>
#include "Var_str.h"

void create_node(Node** result, int x, int y, int z, int dx_dir, int dy_dir, int dz_dir, double g, double h) {
    if (result == NULL) return;
    Node* node = (Node*)malloc(sizeof(Node));
    if (node != NULL) {
        node->x = x;
        node->y = y;
        node->z = z;
        node->dx_dir = dx_dir;
        node->dy_dir = dy_dir;
        node->dz_dir = dz_dir;
        node->g = g;
        node->h = h;
        node->f = g + h;
        node->next = NULL;
    }
    *result = node;
}

void insert_node(Node** tail, Node* new_node) {
    if (tail == NULL || new_node == NULL) return;
    if (*tail == NULL) {
        new_node->next = new_node;
        *tail = new_node;
    } else {
        new_node->next = (*tail)->next;
        (*tail)->next = new_node;
        *tail = new_node;
    }
}

void pop_min_f(Node** tail, Node** result) {
    if (result == NULL) return;
    if (tail == NULL || *tail == NULL) {
        *result = NULL;
        return;
    }
    
    // Случай 1: В списке только один элемент
    if ((*tail)->next == *tail) {
        *result = *tail;
        (*result)->next = NULL;
        *tail = NULL;
        return;
    }
    
    // Случай 2: Несколько элементов в списке
    Node* prev = *tail;
    Node* curr = (*tail)->next;
    Node* min_prev = prev;
    Node* min_curr = curr;
    double min_f = curr->f;
    
    do {
        if (curr->f < min_f) {
            min_f = curr->f;
            min_curr = curr;
            min_prev = prev;
        }
        prev = curr;
        curr = curr->next;
    } while (curr != (*tail)->next);
    
    // Удаляем узел из кольца
    if (min_curr == *tail) {
        // Если удаляем хвостовой узел, сдвигаем tail на предыдущий узел
        min_prev->next = min_curr->next;
        *tail = min_prev;
    } else {
        min_prev->next = min_curr->next;
    }
    
    min_curr->next = NULL;
    *result = min_curr;
}

void free_list(Node** tail) {
    if (tail == NULL || *tail == NULL) return;
    
    Node* curr = (*tail)->next;
    (*tail)->next = NULL; // Разрываем кольцо, чтобы избежать бесконечного цикла
    
    while (curr != NULL) {
        Node* temp = curr->next;
        free(curr);
        curr = temp;
    }
    *tail = NULL;
}

void is_empty(Node* tail, int* result) {
    if (result == NULL) return;
    *result = (tail == NULL) ? 1 : 0;
}
