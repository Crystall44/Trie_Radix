#define _CRT_SECURE_NO_WARNINGS
#include "trie.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

// Вспомогательная: создаёт один узел, заполненный нулями
static TrieNode* create_node(void) {
    TrieNode* node = calloc(1, sizeof(TrieNode));
    return node;
}

TrieNode* trie_create(void) {
    return create_node();
}

// Вставка слова 
int trie_insert(TrieNode* root, const char* word) {
    if (!root || !word) return -1;

    // Безопасная копия + нормализация
    char buffer[MAX_WORD_LEN];
    strncpy(buffer, word, MAX_WORD_LEN - 1);

    buffer[MAX_WORD_LEN - 1] = '\0';
    int len = normalize_word(buffer);
    if (len == 0) return -1; // после очистки ничего не осталось

    TrieNode* node = root;
    for (int i = 0; i < len; i++) {
        int idx = char_to_index(buffer[i]);
        if (idx < 0) continue;  // не должно случиться, но защита

        // Создаём узел, если такого пути ещё нет
        if (!node->children[idx]) {
            node->children[idx] = create_node();
            if (!node->children[idx]) return -1; // память кончилась
        }
        node = node->children[idx];
    }

    // Отмечаем конец слова, увеличиваем счётчик
    node->is_end = 1;
    node->count++;
    return node->count;
}

// Точный поиск слова
int trie_search(const TrieNode* root, const char* word) {
    if (!root || !word) return 0;

    char buffer[MAX_WORD_LEN];
    strncpy(buffer, word, MAX_WORD_LEN - 1);
    buffer[MAX_WORD_LEN - 1] = '\0';
    int len = normalize_word(buffer);
    if (len == 0) return 0;

    const TrieNode* node = root;
    for (int i = 0; i < len; i++) {
        int idx = char_to_index(buffer[i]);

        if (idx < 0 || !node->children[idx]) return 0; // путь оборвался
        node = node->children[idx];
    }

    // Дошли до конца, проверяем флаг
    return node->is_end ? node->count : 0;
}

// Рекурсивный помощник удаления. Спускается до конца слова, снимает is_end, на обратном пути удаляет узлы, которые стали лишними
static int delete_helper(TrieNode* node, const char* word, int depth, int len) {
    if (!node) return 0;

    // Базовый случай: дошли до конца слова
    if (depth == len) {
        if (!node->is_end) return 0; // слово и так не существовало

        node->is_end = 0;
        node->count = 0;

        // Если есть дети - узел ещё нужен
        for (int i = 0; i < ALPHABET_SIZE; i++) {
            if (node->children[i]) return 0; 
        }
        return 1; // можно удалять этот узел
    }

    // Рекурсивно спускаемся
    int idx = char_to_index(word[depth]);
    if (idx < 0 || !node->children[idx]) return 0; // Слова нет

    int can_delete = delete_helper(node->children[idx], word, depth + 1, len);
    if (can_delete) {
        free(node->children[idx]); // Удаляем ребенка
        node->children[idx] = NULL;

        // если текущий узел не конец слова и без детей он тоже лишний 
        if (!node->is_end) {
            for (int i = 0; i < ALPHABET_SIZE; i++) {
                if (node->children[i]) return 0; // есть другие дети
            }

            // Детей нет, не конец слова - удаляем
            return 1;
        }
    }
    return 0;
}

// Удаление слова
int trie_delete(TrieNode* root, const char* word) {
    if (!root || !word) return 0;

    char buffer[MAX_WORD_LEN];
    strncpy(buffer, word, MAX_WORD_LEN - 1);
    buffer[MAX_WORD_LEN - 1] = '\0';
    int len = normalize_word(buffer);
    if (len == 0) return 0;

    if (!trie_search(root, buffer)) return 0; // слова нет - нечего удалять

    delete_helper(root, buffer, 0, len);
    return 1;
}

// Рекурсивно освобождает всё дерево
void trie_free(TrieNode* root) {
    if (!root) return;

    // Обход в глубину - сначала детей, потом себя
    for (int i = 0; i < ALPHABET_SIZE; i++) {
        trie_free(root->children[i]);
    }
    free(root);
}

// Рекурсивный сбор всех слов из поддерева
// buffer накапливает слово по мере спуска
// depth - текущая позиция в buffer
// result - сюда складываем готовые слова
// max_words - лимит
static void collect_words(const TrieNode* node, char* buffer, int depth, StringArray* result, int max_words) {
    if (!node) return;
    if (max_words > 0 && (int)result->count >= max_words) return;

    // Если узел это конец слова, добавляем накопленный buffer
    if (node->is_end) {
        buffer[depth] = '\0';
        string_array_add(result, buffer);
    }

    // Обходим всех детей в алфавитном порядке
    for (int i = 0; i < ALPHABET_SIZE; i++) {
        if (node->children[i]) {
            buffer[depth] = (char)('a' + i); // дописываем букву
            collect_words(node->children[i], buffer, depth + 1, result, max_words);
        }
    }
}

// Автодополнение - собирает все слова, начинающиеся с prefix
void trie_collect(const TrieNode* root, const char* prefix, StringArray* result, int max_words) {
    if (!root || !prefix || !result) return;
    string_array_init(result);

    // Нормализуем префикс
    char buffer[MAX_WORD_LEN];
    strncpy(buffer, prefix, MAX_WORD_LEN - 1);
    buffer[MAX_WORD_LEN - 1] = '\0';
    int len = normalize_word(buffer);

    // Если префикс был непустой, но после очистки стал пустым то выходим
    if (len == 0 && prefix[0] != '\0') return;

    // Спускаемся по префиксу
    const TrieNode* node = root;
    for (int i = 0; i < len; i++) {
        int idx = char_to_index(buffer[i]);
        if (idx < 0 || !node->children[idx]) return; // такого префикса нет
        node = node->children[idx];
    }

    // Собираем все слова начиная с этого узла
    char collect_buf[MAX_WORD_LEN];
    strcpy(collect_buf, buffer);
    collect_words(node, collect_buf, len, result, max_words);
}