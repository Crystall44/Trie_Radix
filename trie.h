#ifndef TRIE_H
#define TRIE_H

#include "utils.h"

// Узел классического trie
typedef struct TrieNode {
	struct TrieNode* children[ALPHABET_SIZE];
	int is_end; // 1 = конец слова
	int count; // Сколько раз вставлено
} TrieNode;

// Создание корневого узла
TrieNode* trie_create(void);

// Вставить слово, возвращает итоговое количество вхождений
int trie_insert(TrieNode* root, const char* word);

// Ищет точное совпадение. Возвращает число вхождений
int trie_search(const TrieNode* root, const char* word);

// Удаляет одно вхождение слова
int trie_delete(TrieNode* root, const char* word);

// Рекурсивно освобождает все дерево
void trie_free(TrieNode* root);

// Собирает все слова, начинающиеся с prefix в массив result
// Если prefix пустой то собирает все слова
void trie_collect(const TrieNode* root, const char* prefix, StringArray* result, int max_words);

#endif