#define _CRT_SECURE_NO_WARNINGS
#define _CRT_NONSTDC_NO_DEPRECATE
#include "benchmark.h"
#include "trie.h"
#include "radix.h"
#include "utils.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <windows.h>

// Таймер
static double get_time_ms(void) {
    LARGE_INTEGER freq, counter;

    QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&counter);

    return (double)counter.QuadPart * 1000.0 / (double)freq.QuadPart;
}

// Генератор случайных слов
static void generate_random_word(char* buf, int min_len, int max_len) {
    int len = min_len + rand() % (max_len - min_len + 1);

    for (int i = 0; i < len; i++) {
        buf[i] = 'a' + (rand() % 26);
    }

    buf[len] = '\0';
}

// Создает массив уникальных слов
char** generate_unique_words(int count, int min_len, int max_len) {
    char** words = malloc(count * sizeof(char*));
    int found = 0;
    char buffer[MAX_WORD_LEN];

    while (found < count) {
        generate_random_word(buffer, min_len, max_len);

        // Проверяем, что такого слова еще нет
        int duplicate = 0;
        for (int i = 0; i < found; i++) {
            if (strcmp(words[i], buffer) == 0) {
                duplicate = 1;
                break;
            }
        }

        if (!duplicate) {
            words[found] = _strdup(buffer);
            found++;
        }
    }

    return words;
}

// Освобождает массив слов
void free_words(char** words, int count) {
    for (int i = 0; i < count; i++) {
        free(words[i]);
    }

    free(words);
}

// Замеры
void run_benchmark(void) {
    printf("\n");
    printf("Сравнение производительности: Trie vs Radix trie\n");

    srand((unsigned)time(NULL));

    // Размеры тестов
    int sizes[] = { 2000, 5000, 10000, 20000 };
    int num_tests = sizeof(sizes) / sizeof(sizes[0]);

    printf("\n| %-10s | %-18s | %-18s | %-18s | %-18s |\n", "N слов", "Trie вставка", "Radix вставка", "Trie поиск", "Radix поиск");
    printf("|------------|--------------------|--------------------|--------------------|--------------------|\n");

    for (int t = 0; t < num_tests; t++) {
        int n = sizes[t];

        // Генерируем уникальные слова
        char** words = generate_unique_words(n, 5, 10);

        // Вставка в Trie
        TrieNode* trie = trie_create();
        double start = get_time_ms();
        for (int i = 0; i < n; i++) {
            trie_insert(trie, words[i]);
        }
        double trie_insert_time = get_time_ms() - start;

        // Поиск в Trie
        start = get_time_ms();
        for (int i = 0; i < n; i++) {
            trie_search(trie, words[i]);
        }
        double trie_search_time = get_time_ms() - start;
        trie_free(trie);

        // Вставка в Radix
        RadixNode* radix = radix_create();
        start = get_time_ms();
        for (int i = 0; i < n; i++) {
            radix_insert(radix, words[i]);
        }
        double radix_insert_time = get_time_ms() - start;

        // Поиск в Radix
        start = get_time_ms();
        for (int i = 0; i < n; i++) {
            radix_search(radix, words[i]);
        }
        double radix_search_time = get_time_ms() - start;
        radix_free(radix);

        free_words(words, n);

        // Вывод результатов
        printf("| %-10d | %-18.2f | %-18.2f | %-18.2f | %-18.2f |\n",n, trie_insert_time, radix_insert_time, trie_search_time, radix_search_time);

        // Вычисляем константы (время на одно слово)
        double c_trie_insert = trie_insert_time / n;
        double c_radix_insert = radix_insert_time / n;
        double c_trie_search = trie_search_time / n;
        double c_radix_search = radix_search_time / n;

        printf("|            | Константа: %-7.4f | Константа: %-7.4f | Константа: %-7.4f | Константа: %-7.4f |\n",
            c_trie_insert, c_radix_insert, c_trie_search, c_radix_search);
        printf("|------------|--------------------|--------------------|--------------------|--------------------|\n");
    }

    printf("\n\nВыводы:\n");
    printf("Обе структуры имеют теоретическую сложность O(L)\n");
    printf("Radix Trie работает быстрее из-за меньшей константы\n");
    printf("Разница в константах - это и есть отбрасываемая часть в O-нотации\n");
}

