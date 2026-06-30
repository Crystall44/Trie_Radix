#ifndef UTILS_H
#define UTILS_H

// Максимальная длина одного слова
#define MAX_WORD_LEN 256

// Алфавит - только a-z
#define ALPHABET_SIZE 26

// Переводит символ в индекс 0-25. Возвращает -1 для символов вне a-z
int char_to_index(char c);

// Приводит строку к нижнему регистру. Пропускает символы вне a-z, сдвигая оставшуюся часть.
int normalize_word(char* word);

// Динамический массив строк для сбора слов при обходе дерева
typedef struct {
	char** words;
	int count;
	int capacity;
} StringArray;

// Создание пустого массива
void string_array_init(StringArray* arr);

// Добавить копию строки в массив
void string_array_add(StringArray* arr, const char* word);

// Освободить память массива
void string_array_free(StringArray* arr);

#endif
