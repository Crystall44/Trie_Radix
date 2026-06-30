#define _CRT_SECURE_NO_WARNINGS
#define _CRT_NONSTDC_NO_WARNINGS
#include "utils.h"
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

// Преобразует символ в индекс от 0 до 25
int char_to_index(char c) {
	// Приведение к нижнему регистру
	if (c >= 'A' && c <= 'Z') c = (char)(c + ('a' - 'A'));

	// Проверка что символ это строчная латинская буква
	if (c < 'a' || c > 'z') return -1;
	return c - 'a';
}

// Очищает и нормализует строку
int normalize_word(char* word) {
	int read = 0, write = 0;

	// Проходим по каждому символу, пока не встретим '\0'
	while (word[read] != '\0') {
		char c = word[read];

		// Если заглавная буква то приводим к строчной и записываем
		if (c >= 'A' && c <= 'Z') {
			word[write++] = (char)(c + ('a' - 'A'));
		}
		else if (c >= 'a' && c <= 'z') {
			// Строчную просто копируем
			word[write++] = c;
		}

		// Иначе пропускаем символ
		read++;
	}

	word[write] = '\0';
	return write;
}

void string_array_init(StringArray* arr) {
	arr->words = NULL;
	arr->count = 0;
	arr->capacity = 0;
}

// Добавляет копию строки word в динамический массив
void string_array_add(StringArray* arr, const char* word) {
	// Нужно ли расширять массив
	if (arr->count >= arr->capacity) {
		// Если да то вычисляем новую емкость
		int new_cap = (arr->capacity == 0) ? 16 : arr->capacity * 2;

		// Пробуем перевыделить память под массив
		char** tmp = realloc(arr->words, new_cap * sizeof(char*));

		if (!tmp) return;
		arr->words = tmp;
		arr->capacity = new_cap;
	}

	// Создаем копию строки в динамической памяти. strdup = malloc + strcpy
	arr->words[arr->count] = strdup(word);
	if (arr->words[arr->count]) {
		arr->count++;
	}
}

// Освобождает всю память, занятую динамическим массивом строк
void string_array_free(StringArray* arr) {
	for (int i = 0; i < arr->count; i++) {
		free(arr->words[i]);
	}
	free(arr->words);
	arr->words = NULL;
	arr->count = 0;
	arr->capacity = 0;
}