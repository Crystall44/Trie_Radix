#define _CRT_SECURE_NO_WARNINGS
#define _CRT_NONSTDC_NO_WARNINGS
#include "radix.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

// Создаёт узел с заданной меткой. label копируется через strdup, calloc обнуляет все остальное
static RadixNode* create_node(const char* label) {
    RadixNode* node = calloc(1, sizeof(RadixNode));
    if (!node) return NULL;

    // strdup выделяет память и копирует строку. Если label == NULL, берём пустую строку (для корня)
    node->label = strdup(label ? label : "");

    node->children = NULL;
    node->child_count = 0;
    node->child_capacity = 0;
    node->is_end = 0;
    node->count = 0;
    return node;
}

// Корень - узел с пустой меткой 
RadixNode* radix_create(void) {
    return create_node("");
}

// Сравнивает две строки посимвольно, возвращает длину общего префикса
// Например: cart и car = 3. hello и help = 3. a и b = 0
static int common_prefix_len(const char* a, const char* b) {
    int i = 0;
    while (a[i] && b[i] && a[i] == b[i]) i++;
    return i;
}

// Добавляет ребёнка в динамический массив children[] родителя
// Если массив заполнен расширяет его вдвое
static void add_child(RadixNode* parent, RadixNode* child) {
    if (parent->child_count >= parent->child_capacity) {
        // Если массив заполнен расширяем вдвое
        int new_cap = (parent->child_capacity == 0) ? 4 : parent->child_capacity * 2;
        RadixNode** tmp = realloc(parent->children, new_cap * sizeof(RadixNode*));

        if (!tmp) return; // память кончилась
        parent->children = tmp;
        parent->child_capacity = new_cap;
    }

    // Добавляем и увеличиваем счётчик
    parent->children[parent->child_count++] = child;
}

// Вставка слова в Radix Trie с расщеплением узлов при неполном совпадении
// remeining - хвост слова, который ещё не размещен. На каждом шаге ищем ребенка с той же первой буквой
int radix_insert(RadixNode* root, const char* word) {
    if (!root || !word) return -1;

    // Копируем и чистим слово (только a-z)
    char buffer[MAX_WORD_LEN];
    strncpy(buffer, word, MAX_WORD_LEN - 1);
    buffer[MAX_WORD_LEN - 1] = '\0';
    int word_len = normalize_word(buffer);
    if (word_len == 0) return -1;

    RadixNode* node = root;
    const char* remaining = buffer; // Хвост слова, ещё не размещённый в дереве
    int rem_len = word_len;

    // Идём, пока не разместим весь хвост
    while (rem_len > 0) {
        // Ищем ребёнка с такой же первой буквой, что и у remaining
        int first_char_idx = char_to_index(remaining[0]);
        if (first_char_idx < 0) return -1;

        RadixNode* matching_child = NULL;
        for (int i = 0; i < node->child_count; i++) {
            if (node->children[i]->label[0] == remaining[0]) {
                matching_child = node->children[i];
                break;
            }
        }

        // Случай 1: подходящего ребёнка нет
        if (!matching_child) {
            // Просто создаём новый узел с оставшимся хвостом целиком
            RadixNode* new_node = create_node(remaining);
            if (!new_node) return -1;

            new_node->is_end = 1;
            new_node->count = 1;
            add_child(node, new_node);
            return 1;
        }

        // Сколько символов совпадает у хвоста и метки найденного ребёнка
        const char* child_label = matching_child->label;

        int common = common_prefix_len(remaining, child_label); // сколько совпало
        int child_label_len = (int)strlen(child_label); // длина метки ребёнка

        // Случай 2: метка ребёнка это префикс remaining
        // Пример - вставляем cart, ребёнок car
        if (common == child_label_len) {
            // "Съедаем" метку и хвост укорачивается на её длину
            remaining += common;
            rem_len -= common;
            node = matching_child;  

            if (rem_len == 0) {
                // Хвост кончился. Значит, слово уже существовало как префикс
                matching_child->is_end = 1;
                matching_child->count++;
                return matching_child->count;
            }
            // Иначе продолжаем цикл и ищем, куда деть оставшийся хвост
        }
        // Случай 3: частичное совпадение - нужно расщепление
        // Пример - в дереве cart, вставляем cast
        // common = 2 (ca), остаток старой метки = rt, остаток нового = st
        else {
            // Создаём промежуточный узел для общего префикса
            char* common_str = malloc((int)common + 1);
            if (common_str) {
                memcpy(common_str, child_label, (size_t)common);
                common_str[common] = '\0';
            }
            RadixNode* split_node = create_node(common_str);

            free(common_str); // strndup выделил память, копия уже в узле
            if (!split_node) return -1;

            // Заменяем старого ребёнка на новый промежуточный узел в родителе
            for (int i = 0; i < node->child_count; i++) {
                if (node->children[i] == matching_child) {
                    node->children[i] = split_node;
                    break;
                }
            }

            // Старый узел переиспользуем: меняем ему метку на остаток
            const char* old_suffix = child_label + common; // хвост старой метки
            char* new_old_label = strdup(old_suffix);

            free(matching_child->label); // старую метку в утиль
            matching_child->label = new_old_label; // вешаем остаток
            add_child(split_node, matching_child);

            // Если новый хвост длиннее общего префикса, то создаём узел для него
            if (rem_len > common) {
                const char* new_suffix = remaining + common;
                RadixNode* new_node = create_node(new_suffix);

                if (!new_node) return -1;
                new_node->is_end = 1;
                new_node->count = 1;
                add_child(split_node, new_node);
                return 1;
            }
            else {
                // rem_len == common - слово легло ровно в split_node
                split_node->is_end = 1;
                split_node->count = 1;
                return 1;
            }
        }
    }

    // Сюда попадаем, если слово уже было (rem_len == 0 на существующем узле)
    node->is_end = 1;
    node->count++;
    return node->count;
}

// Точный поиск слова. Идем по меткам:
// На каждом шаге проверяем, что хвост начинается с label ребенка
int radix_search(const RadixNode* root, const char* word) {
    if (!root || !word) return 0;

    char buffer[MAX_WORD_LEN];
    strncpy(buffer, word, MAX_WORD_LEN - 1);
    buffer[MAX_WORD_LEN - 1] = '\0';
    int word_len = normalize_word(buffer);
    if (word_len == 0) return 0;

    const RadixNode* node = root;
    const char* remaining = buffer;
    int rem_len = word_len;

    while (rem_len > 0) {
        // Ищем ребёнка с нужной первой буквой
        RadixNode* matching_child = NULL;
        for (int i = 0; i < node->child_count; i++) {
            if (node->children[i]->label[0] == remaining[0]) {
                matching_child = node->children[i];
                break;
            }
        }
        if (!matching_child) return 0; // путь оборвался

        const char* child_label = matching_child->label;
        int child_label_len = (int)strlen(child_label);

        // Хвост должен быть не короче метки и начинаться с неё
        if (rem_len < child_label_len) return 0;
        if (strncmp(remaining, child_label, (int)child_label_len) != 0) return 0;

        // Совпало - съедаем метку
        remaining += child_label_len;
        rem_len -= child_label_len;
        node = matching_child;
    }

    // Дошли до конца слова
    return (node->is_end) ? node->count : 0;
}

// Рекурсивное освобождение дерева
void radix_free(RadixNode* root) {
    if (!root) return;
    free(root->label);

    for (int i = 0; i < root->child_count; i++) {
        radix_free(root->children[i]);
    }

    free(root->children);
    free(root);
}

// Сбор слов из поддерева (аналог collect_words в Trie)
static void radix_collect_words(const RadixNode* node, char* buffer, int depth, StringArray* result, int max_words) {
    if (!node) return;
    if (max_words > 0 && (int)result->count >= max_words) return;

    // Дописываем метку узла к накопленному пути
    int label_len = (int)strlen(node->label);
    if (depth + label_len >= MAX_WORD_LEN) return; // защита от переполнения

    strcpy(buffer + depth, node->label);
    int new_depth = depth + label_len;

    // Если это конец слова - сохраняем
    if (node->is_end) {
        buffer[new_depth] = '\0';
        string_array_add(result, buffer);
    }

    // Рекурсивно обходим всех детей
    for (int i = 0; i < node->child_count; i++) {
        radix_collect_words(node->children[i], buffer, new_depth, result, max_words);
    }
}

// Собирает все слова, начинающиеся с prefix
// Отличие от Trie: префикс может "оборваться" внутри метки узла
// Например, префикс "ca", а в дереве узел с меткой "cart"
// Тогда сбор начнётся от узла "cart", но в buffer уже положен весь "ca"
void radix_collect(const RadixNode* root, const char* prefix, StringArray* result, int max_words) {
    if (!root || !prefix || !result) return;
    string_array_init(result);

    // Чистим префикс
    char buffer[MAX_WORD_LEN];
    strncpy(buffer, prefix, MAX_WORD_LEN - 1);
    buffer[MAX_WORD_LEN - 1] = '\0';
    int pref_len = normalize_word(buffer);
    if (pref_len == 0 && prefix[0] != '\0') return;

    const RadixNode* node = root;
    const char* remaining = buffer;
    int rem_len = pref_len;

    // Спускаемся по дереву, съедая префикс
    while (rem_len > 0) {
        RadixNode* matching_child = NULL;
        for (int i = 0; i < node->child_count; i++) {
            if (node->children[i]->label[0] == remaining[0]) {
                matching_child = node->children[i];
                break;
            }
        }

        if (!matching_child) return; // нет такого префикса

        const char* child_label = matching_child->label;
        int child_label_len = (int)strlen(child_label);

        if (rem_len < child_label_len) {
            // Префикс короче метки ребёнка — сбор начнётся отсюда
            // Пример - prefix=ca, метка=cart.
            if (strncmp(remaining, child_label, (size_t)rem_len) != 0) return;

            // Собираем всё поддерево с детей
            char collect_buf[MAX_WORD_LEN];
            strcpy(collect_buf, buffer); 
            for (int i = 0; i < matching_child->child_count; i++) {
                radix_collect_words(matching_child->children[i], collect_buf, pref_len, result, max_words);
            }
            return;
        }

        // Префикс длиннее или равен метке - проверяем полное совпадение
        if (strncmp(remaining, child_label, (size_t)child_label_len) != 0) return;

        remaining += child_label_len;
        rem_len -= child_label_len;
        node = matching_child;
    }

    // Префикс кончился ровно на границе узлов
    char collect_buf[MAX_WORD_LEN];
    strcpy(collect_buf, buffer);

    // Если сам узел это конец слова, добавляем префикс как отдельное слово
    if (node->is_end) {
        string_array_add(result, buffer);
    }

    for (int i = 0; i < node->child_count; i++) {
        radix_collect_words(node->children[i], collect_buf, pref_len, result, max_words);
    }
}