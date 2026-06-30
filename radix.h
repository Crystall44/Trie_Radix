#ifndef RADIX_H
#define RADIX_H

#include "utils.h"

// Узел сжатого префиксного дерева
typedef struct RadixNode {
    char* label; // метка ребра (подстрока)
    struct RadixNode** children; // динамический массив указателей на детей
    int child_count; // текущее число детей
    int child_capacity;
    int is_end;
    int count;
} RadixNode;

// Создаёт корень (label = "", без детей) 
RadixNode* radix_create(void);

// Вставка слова с возможным расщеплением узлов 
int radix_insert(RadixNode* root, const char* word);

// Точный поиск 
int radix_search(const RadixNode* root, const char* word);

// Освобождение памяти 
void radix_free(RadixNode* root);

// Автодополнение: собирает слова с заданным префиксом 
void radix_collect(const RadixNode* root, const char* prefix, StringArray* result, int max_words);

#endif 