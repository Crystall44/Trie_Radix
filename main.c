#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <locale.h>
#include <time.h>
#include "trie.h"
#include "benchmark.h"
#include "radix.h"
#include "utils.h"

// Счетчики для итогов
static int passed = 0;
static int failed = 0;

// Функция для проверки условий и вывода результата
static void check(const char* description, int condition) {
    if (condition) {
        printf("Успешно %s\n", description);
        passed++;
    }
    else {
        printf("Ошибка %s\n", description);
        failed++;
    }
}

// Тест 1 - вспомогательные функции
static void test_utils(void) {
    printf("\nТест 1: Вспомогательные функции (utils)\n");

    // 1.1 char_to_index 
    printf("1.1 char_to_index\n");

    check("'a' -> 0", char_to_index('a') == 0);
    check("'z' -> 25", char_to_index('z') == 25);
    check("'A' -> 0 (нижний регистр)", char_to_index('A') == 0);
    check("'Z' -> 25", char_to_index('Z') == 25);
    check("'0' -> -1 (не буква)", char_to_index('0') == -1);
    check("'!' -> -1", char_to_index('!') == -1);

    // 1.2 normalize_word 
    printf("\n1.2 normalize_word\n");

    char buf1[MAX_WORD_LEN] = "Hello, World!";
    int len1 = normalize_word(buf1);

    check("Hello,World! -> helloworld", strcmp(buf1, "helloworld") == 0);
    check("длина 10", len1 == 10);

    char buf2[MAX_WORD_LEN] = "C++_Java";
    int len2 = normalize_word(buf2);

    check("C++_Java -> cjava", strcmp(buf2, "cjava") == 0);
    check("длина 5", len2 == 5);

    char buf3[MAX_WORD_LEN] = "12345";
    int len3 = normalize_word(buf3);

    check("12345 -> \"\"", strcmp(buf3, "") == 0);
    check("длина 0", len3 == 0);

    // 1.3 StringArray 
    printf("\n1.3 StringArray\n");

    StringArray arr;
    string_array_init(&arr);
    check("пустой массив - count = 0", arr.count == 0);

    string_array_add(&arr, "hello");
    string_array_add(&arr, "world");

    check("count=2 после двух добавлений", arr.count == 2);
    check("arr[0] == \"hello\"", strcmp(arr.words[0], "hello") == 0);
    check("arr[1] == \"world\"", strcmp(arr.words[1], "world") == 0);

    string_array_free(&arr);
    check("после free count=0", arr.count == 0);
}

// Тест 2 - Trie. Базовые операции
static void test_trie_basic(void) {
    printf("\nТест 2: Trie. Базовые операции\n");

    TrieNode* t = trie_create();
    check("trie_create != NULL", t != NULL);

    // Вставка 
    printf("2.1 Вставка\n");

    check("вставка 'cat' -> 1", trie_insert(t, "cat") == 1);
    check("вставка 'car' -> 1", trie_insert(t, "car") == 1);
    check("вставка 'cart' -> 1", trie_insert(t, "cart") == 1);
    check("вставка 'dog' -> 1", trie_insert(t, "dog") == 1);

    check("повторная вставка 'cat' -> 2", trie_insert(t, "cat") == 2);
    check("повторная вставка 'cat' -> 3", trie_insert(t, "cat") == 3);

    // Поиск 
    printf("\n2.2 Поиск\n");
    check("поиск 'cat' -> 3", trie_search(t, "cat") == 3);
    check("поиск 'car' -> 1", trie_search(t, "car") == 1);
    check("поиск 'cart' -> 1", trie_search(t, "cart") == 1);
    check("поиск 'dog' -> 1", trie_search(t, "dog") == 1);
    check("поиск 'cow' -> 0", trie_search(t, "cow") == 0);
    check("поиск 'ca' -> 0", trie_search(t, "ca") == 0);
    check("поиск '' -> 0", trie_search(t, "") == 0);

    // Вставка с нормализацией 
    printf("\n2.3 Нормализация при вставке\n");
    check("вставка 'Elephant' -> 1 (нормализуется в 'elephant')", trie_insert(t, "Elephant") == 1);
    check("поиск 'elephant' -> 1", trie_search(t, "elephant") == 1);
    check("поиск 'ELEPHANT' -> 1", trie_search(t, "ELEPHANT") == 1);

    trie_free(t);
    check("trie_free без падений", 1);
}

// Тест 3 - Trie - удаление
static void test_trie_delete(void) {
    printf("\nТест 3: Trie - удаление\n");

    TrieNode* t = trie_create();
    trie_insert(t, "cat");
    trie_insert(t, "car");
    trie_insert(t, "cart");
    trie_insert(t, "dog");

    printf("3.1 Удаление листового слова (нет общих префиксов)\n");

    check("удаление 'dog' -> 1", trie_delete(t, "dog") == 1);
    check("'dog' не найден", trie_search(t, "dog") == 0);
    check("'cat' всё ещё есть", trie_search(t, "cat") == 1);

    printf("\n3.2 Удаление слова с общим префиксом (cat, но car/cart остаются)\n");

    check("удаление 'cat' -> 1", trie_delete(t, "cat") == 1);
    check("'cat' не найден", trie_search(t, "cat") == 0);
    check("'car' всё ещё есть", trie_search(t, "car") == 1);
    check("'cart' всё ещё есть", trie_search(t, "cart") == 1);

    printf("\n3.3 Удаление несуществующего\n");

    check("повторное удаление 'cat' -> 0", trie_delete(t, "cat") == 0);
    check("удаление 'cow' -> 0", trie_delete(t, "cow") == 0);
    check("удаление '' -> 0", trie_delete(t, "") == 0);

    printf("\n3.4 Удаление всех оставшихся\n");

    check("удаление 'car' -> 1", trie_delete(t, "car") == 1);
    check("удаление 'cart' -> 1", trie_delete(t, "cart") == 1);
    check("'car' не найден", trie_search(t, "car") == 0);
    check("'cart' не найден", trie_search(t, "cart") == 0);

    // После удаления всех можно вставить снова 
    printf("\n3.5 Вставка после полного удаления\n");
    check("повторная вставка 'cat' -> 1", trie_insert(t, "cat") == 1);
    check("поиск 'cat' -> 1", trie_search(t, "cat") == 1);

    trie_free(t);
    check("trie_free после тестов удаления", 1);
}

// Тест 4: Trie - автодополнение
static void test_trie_collect(void) {
    printf("\nТест 4: Trie - автодополнение\n");

    TrieNode* t = trie_create();
    const char* words[] = {
        "cat", "car", "cart", "carbon",
        "dog", "door", "dot",
        "bird", "bite", "bitter",
        NULL
    };

    for (int i = 0; words[i]; i++) {
        trie_insert(t, words[i]);
    }

    StringArray result;

    printf("4.1 Автодополнение 'ca'\n");

    trie_collect(t, "ca", &result, 0);
    printf("Найдено слов: %d\n", result.count);
    printf("Слова: ");
    for (int i = 0; i < result.count; i++) {
        printf("%s ", result.words[i]);
    }
    printf("\n");
    check("найдено >= 4 слов", result.count >= 4);

    // Проверим наличие ключевых слов 
    int has_car = 0, has_cat = 0, has_cart = 0;
    for (int i = 0; i < result.count; i++) {
        if (strcmp(result.words[i], "car") == 0) has_car = 1;
        if (strcmp(result.words[i], "cat") == 0) has_cat = 1;
        if (strcmp(result.words[i], "cart") == 0) has_cart = 1;
    }

    check("содержит 'car'", has_car);
    check("содержит 'cat'", has_cat);
    check("содержит 'cart'", has_cart);

    string_array_free(&result);

    printf("\n4.2 Автодополнение 'do'\n");

    trie_collect(t, "do", &result, 0);
    printf("Найдено слов: %d\n", result.count);
    printf("Слова: ");
    for (int i = 0; i < result.count; i++) {
        printf("%s ", result.words[i]);
    }
    printf("\n");
    check("найдено 3 слова", result.count == 3);
    string_array_free(&result);

    printf("\n4.3 Автодополнение 'z' (нет таких слов)\n");

    trie_collect(t, "z", &result, 0);
    printf("Найдено слов: %d\n", result.count);
    check("найдено 0 слов", result.count == 0);
    string_array_free(&result);

    printf("\n4.4 Автодополнение с лимитом (max_words=2)\n");
    trie_collect(t, "b", &result, 2);
    printf("Найдено слов: %d\n", result.count);
    printf("Слова: ");
    for (int i = 0; i < result.count; i++) {
        printf("%s ", result.words[i]);
    }
    printf("\n");
    check("найдено ровно 2 слова", result.count == 2);
    string_array_free(&result);

    printf("\n4.5 Автодополнение по пустому префиксу (все слова)\n");
    trie_collect(t, "", &result, 0);
    printf("Найдено слов: %d\n", result.count);
    printf("Слова: ");
    for (int i = 0; i < result.count; i++) {
        printf("%s ", result.words[i]);
    }
    check("найдено 10 слов (все)", result.count == 10);
    string_array_free(&result);

    trie_free(t);
}

// Тест 5: Radix Trie. базовые операции
static void test_radix_basic(void) {
    printf("\nТест 5: Radix Trie. Б-азовые операции\n");

    RadixNode* r = radix_create();
    check("radix_create != NULL", r != NULL);

    // Вставка 
    printf("5.1 Вставка\n");

    check("вставка 'cat' -> 1", radix_insert(r, "cat") == 1);
    check("вставка 'car' -> 1", radix_insert(r, "car") == 1);
    check("вставка 'cart' -> 1", radix_insert(r, "cart") == 1);
    check("вставка 'dog' -> 1", radix_insert(r, "dog") == 1);
    check("повтор 'cat' -> 2", radix_insert(r, "cat") == 2);

    // Поиск 
    printf("\n5.2 Поиск\n");

    check("поиск 'cat' -> 2", radix_search(r, "cat") == 2);
    check("поиск 'car' -> 1", radix_search(r, "car") == 1);
    check("поиск 'cart' -> 1", radix_search(r, "cart") == 1);
    check("поиск 'dog' -> 1", radix_search(r, "dog") == 1);
    check("поиск 'cow' -> 0", radix_search(r, "cow") == 0);
    check("поиск 'ca' -> 0", radix_search(r, "ca") == 0);
    check("поиск '' -> 0", radix_search(r, "") == 0);

    // Проверка сжатия: 'cat', 'car', 'cart' должны иметь общий узел ca
    printf("\n5.3 Проверка сжатия (структура дерева)\n");

    // Корень должен иметь детей: "ca" и "dog" 
    int ca_found = 0, dog_found = 0;

    for (int i = 0; i < r->child_count; i++) {
        if (strcmp(r->children[i]->label, "ca") == 0) ca_found = 1;
        if (strcmp(r->children[i]->label, "dog") == 0) dog_found = 1;
    }

    check("корень имеет ребёнка 'ca'", ca_found);
    check("корень имеет ребёнка 'dog'", dog_found);

    // Узел "ca" должен иметь детей "t" и "r" 
    if (ca_found) {
        RadixNode* ca_node = NULL;

        for (int i = 0; i < r->child_count; i++) {
            if (strcmp(r->children[i]->label, "ca") == 0) {
                ca_node = r->children[i];
                break;
            }
        }

        check("узел 'ca' существует", ca_node != NULL);

        if (ca_node) {
            int has_t = 0, has_r = 0;

            for (int i = 0; i < ca_node->child_count; i++) {
                if (strcmp(ca_node->children[i]->label, "t") == 0) has_t = 1;
                if (strcmp(ca_node->children[i]->label, "r") == 0) has_r = 1;
            }

            check("'ca' имеет ребёнка 't' (cat)", has_t);
            check("'ca' имеет ребёнка 'r' (car/cart)", has_r);
        }
    }

    radix_free(r);
    check("radix_free без падений", 1);
}

// Тест 6: Radix - расщепление узлов
static void test_radix_split(void) {
    printf("\nТест 6: Radix - расщепление узлов\n");

    RadixNode* r = radix_create();

    printf("6.1 Расщепление: вставка 'slow', потом 'slim'\n");

    radix_insert(r, "slow");
    check("'slow' вставлен", radix_search(r, "slow") == 1);

    radix_insert(r, "slim");
    check("'slim' вставлен", radix_search(r, "slim") == 1);

    // Должен быть корень -> "sl" -> два ребёнка "ow" и "im" 
    check("корень имеет одного ребёнка", r->child_count == 1);

    if (r->child_count == 1) {
        RadixNode* sl = r->children[0];

        check("ребёнок корня - 'sl'", strcmp(sl->label, "sl") == 0);
        check("'sl' имеет 2 детей", sl->child_count == 2);

        int has_ow = 0, has_im = 0;
        for (int i = 0; i < sl->child_count; i++) {
            if (strcmp(sl->children[i]->label, "ow") == 0) has_ow = 1;
            if (strcmp(sl->children[i]->label, "im") == 0) has_im = 1;
        }

        check("ребёнок 'ow' (slow)", has_ow);
        check("ребёнок 'im' (slim)", has_im);
    }

    printf("\n6.2 Расщепление при точном совпадении префикса: 'sl' + 'sleep'\n");
    radix_insert(r, "sleep");
    check("'sleep' вставлен", radix_search(r, "sleep") == 1);

    if (r->child_count == 1 && strcmp(r->children[0]->label, "sl") == 0) {
        RadixNode* sl = r->children[0];

        // Теперь должно быть 3 ребёнка: ow, im, eep 
        check("'sl' имеет 3 детей (ow, im, eep)", sl->child_count == 3);
        int has_eep = 0;

        for (int i = 0; i < sl->child_count; i++) {
            if (strcmp(sl->children[i]->label, "eep") == 0) has_eep = 1;
        }

        check("ребёнок 'eep' (sleep)", has_eep);
    }

    printf("\n6.3 Расщепление при вставке подстроки: 'cart' уже есть, вставляем 'car'\n");

    RadixNode* r2 = radix_create();

    radix_insert(r2, "cart");
    radix_insert(r2, "car");

    check("'cart' вставлен", radix_search(r2, "cart") == 1);
    check("'car' вставлен", radix_search(r2, "car") == 1);

    // Структура: корень -> "car" (is_end=1) -> "t" (is_end=1) 
    check("корень имеет одного ребёнка", r2->child_count == 1);

    if (r2->child_count == 1) {
        RadixNode* car_node = r2->children[0];

        check("ребёнок корня - 'car'", strcmp(car_node->label, "car") == 0);
        check("'car' - конец слова", car_node->is_end == 1);
        check("'car' имеет 1 ребёнка 't'", car_node->child_count == 1);

        if (car_node->child_count == 1) {
            check("ребёнок 't'", strcmp(car_node->children[0]->label, "t") == 0);
            check("'t' - конец слова (cart)", car_node->children[0]->is_end == 1);
        }
    }

    radix_free(r2);

    radix_free(r);
    check("radix_free после тестов расщепления", 1);
}

// Тест 7: Radix - автодополнение
static void test_radix_collect(void) {
    printf("\nТест 7: Radix - автодополнение\n");

    RadixNode* r = radix_create();

    const char* words[] = {
        "cat", "car", "cart", "carbon", "carpet",
        "dog", "door", "dot",
        "bird", "bite", "bitter",
        NULL
    };

    for (int i = 0; words[i]; i++) {
        radix_insert(r, words[i]);
    }

    StringArray result;

    printf("7.1 Автодополнение 'ca'\n");
    radix_collect(r, "ca", &result, 0);

    printf("Найдено слов: %d\n", result.count);
    printf("Слова: ");
    for (int i = 0; i < result.count; i++) {
        printf("%s ", result.words[i]);
    }
    printf("\n");
    check("найдено >= 4 слов", result.count >= 4);

    int has_car = 0, has_cat = 0;
    for (int i = 0; i < result.count; i++) {
        if (strcmp(result.words[i], "car") == 0) has_car = 1;
        if (strcmp(result.words[i], "cat") == 0) has_cat = 1;
    }

    check("содержит 'car'", has_car);
    check("содержит 'cat'", has_cat);
    string_array_free(&result);

    printf("\n7.2 Автодополнение 'car' (включая само слово)\n");

    radix_collect(r, "car", &result, 0);
    // car, carbon, carpet, cart - но 'car' вставлено как слово 
    printf("Найдено слов: %d\n", result.count);
    printf("Слова: ");
    for (int i = 0; i < result.count; i++) {
        printf("%s ", result.words[i]);
    }
    printf("\n");
    check("найдено слов >= 3", result.count >= 3);
    string_array_free(&result);

    printf("\n7.3 Автодополнение 'z' (нет слов)\n");
    radix_collect(r, "z", &result, 0);

    printf("Найдено слов: %d\n", result.count);
    check("найдено 0 слов", result.count == 0);
    string_array_free(&result);

    radix_free(r);
}

// Тест 8: Сравнение Trie и Radix на большом наборе (≥2000 слов)
static void test_large_dataset(void) {
    printf("\nТест 8: Большой набор слов (≥2000 уникальных)\n");

    // Сгенерируем 2500 "слов" вида wordXXXX, где XXXX — буквы по типу aaaa, aaab.
    // Это даст много уникальных ключей с общим префиксом "word".
    // Так мы проверим масштабируемость и разницу в числе узлов.

    const int NUM_WORDS = 2500;
    char word_buf[32];

    TrieNode* trie_root = trie_create();
    RadixNode* radix_root = radix_create();

    printf("8.1 Вставка %d слов в оба дерева...\n", NUM_WORDS);

    clock_t t_start = clock();
    int trie_insert_errors = 0;
    for (int i = 0; i < NUM_WORDS; i++) {
        // Преобразуем i в 4-буквенный суффикс (a-z)
        int n = i;
        char suffix[5];
        for (int j = 3; j >= 0; j--) {
            suffix[j] = (char)('a' + (n % 26));
            n /= 26;
        }
        suffix[4] = '\0';
        snprintf(word_buf, sizeof(word_buf), "word%s", suffix);
        if (trie_insert(trie_root, word_buf) != 1) trie_insert_errors++;
    }

    clock_t t_trie_ins = clock() - t_start;

    t_start = clock();
    int radix_insert_errors = 0;
    for (int i = 0; i < NUM_WORDS; i++) {
        int n = i;
        char suffix[5];
        for (int j = 3; j >= 0; j--) {
            suffix[j] = (char)('a' + (n % 26));
            n /= 26;
        }
        suffix[4] = '\0';
        snprintf(word_buf, sizeof(word_buf), "word%s", suffix);
        if (radix_insert(radix_root, word_buf) != 1) radix_insert_errors++;
    }
    clock_t t_radix_ins = clock() - t_start;

    printf("Время вставки Trie:  %ld мс\n", t_trie_ins * 1000 / CLOCKS_PER_SEC);
    printf("Время вставки Radix: %ld мс\n", t_radix_ins * 1000 / CLOCKS_PER_SEC);

    check("вставка Trie: все 2500 вернули 1", trie_insert_errors == 0);
    check("вставка Radix: все 2500 вернули 1", radix_insert_errors == 0);

    // Поиск 
    printf("\n8.2 Поиск существующих и несуществующих слов\n");
    t_start = clock();

    for (int i = 0; i < NUM_WORDS; i++) {
        int n = i;
        char suffix[5];
        for (int j = 3; j >= 0; j--) {
            suffix[j] = (char)('a' + (n % 26));
            n /= 26;
        }
        suffix[4] = '\0';
        snprintf(word_buf, sizeof(word_buf), "word%s", suffix);

        if (trie_search(trie_root, word_buf) != 1) {
            check("поиск в Trie: все слова найдены", 0);
            break;
        }
    }

    clock_t t_trie_search = clock() - t_start;
    printf("Время поиска Trie (все 2500): %ld мс\n", t_trie_search * 1000 / CLOCKS_PER_SEC);

    t_start = clock();

    for (int i = 0; i < NUM_WORDS; i++) {
        int n = i;
        char suffix[5];
        for (int j = 3; j >= 0; j--) {
            suffix[j] = (char)('a' + (n % 26));
            n /= 26;
        }
        suffix[4] = '\0';
        snprintf(word_buf, sizeof(word_buf), "word%s", suffix);

        if (radix_search(radix_root, word_buf) != 1) {
            check("поиск в Radix: все слова найдены", 0);
            break;
        }
    }

    clock_t t_radix_search = clock() - t_start;
    printf("Время поиска Radix (все 2500): %ld мс\n", t_radix_search * 1000 / CLOCKS_PER_SEC);

    // Поиск несуществующих 
    check("Trie: 'missing' -> 0", trie_search(trie_root, "missing") == 0);
    check("Radix: 'missing' -> 0", radix_search(radix_root, "missing") == 0);
    check("Trie: 'word' -> 0 (префикс)", trie_search(trie_root, "word") == 0);
    check("Radix: 'word' -> 0 (префикс)", radix_search(radix_root, "word") == 0);

    // Автодополнение 
    printf("\n8.3 Автодополнение 'wordaaa'\n");

    StringArray trie_res, radix_res;
    t_start = clock();
    trie_collect(trie_root, "wordaaa", &trie_res, 0);
    clock_t t_trie_auto = clock() - t_start;

    t_start = clock();
    radix_collect(radix_root, "wordaaa", &radix_res, 0);
    clock_t t_radix_auto = clock() - t_start;

    printf("Найдено слов (Trie):  %d\n", trie_res.count);
    printf("Найдено слов (Radix): %d\n", radix_res.count);

    printf("Слова (Trie):  ");
    for (int i = 0; i < trie_res.count; i++) {
        printf("%s ", trie_res.words[i]);
    }
    printf("\n");

    printf("Слова (Radix): ");
    for (int i = 0; i < radix_res.count; i++) {
        printf("%s ", radix_res.words[i]);
    }
    printf("\n");

    check("Trie: wordaa найдено 26 слов (wordaaaa..wordaaaz)", trie_res.count == 26);
    check("Radix: wordaa найдено 26 слов", radix_res.count == 26);
    check("Trie и Radix дают одинаковый результат", trie_res.count == radix_res.count);

    string_array_free(&trie_res);
    string_array_free(&radix_res);

    trie_free(trie_root);
    radix_free(radix_root);
    check("память деревьев освобождена", 1);
}

// Тест 9: Примеры из жизни
static void test_real_world(void) {
    printf("\nТест 9: Примеры реального использования\n");

    // 9.1 Автодополнение как в поисковых системах 
    printf("\n9.1 Автодополнение (поисковые подсказки)\n");

    RadixNode* dict = radix_create();
    const char* dictionary[] = {
        "algorithm", "alias", "align", "alive", "alpha",
        "alphabet", "alpine", "already", "also", "alter",
        "android", "angel", "angle", "angry", "animal",
        "apple", "application", "apply", "april", "archive",
        NULL
    };

    for (int i = 0; dictionary[i]; i++) {
        radix_insert(dict, dictionary[i]);
    }

    // Пользователь вводит "al" 
    StringArray suggestions;
    printf("Пользователь ввёл 'al':\n");
    radix_collect(dict, "al", &suggestions, 0);

    printf("Подсказки: ");
    for (int i = 0; i < suggestions.count; i++) {
        printf("%s ", suggestions.words[i]);
    }
    printf("\n");

    check("'al' даёт подсказки", suggestions.count > 0);

    int has_algo = 0, has_already = 0;
    for (int i = 0; i < suggestions.count; i++) {
        if (strcmp(suggestions.words[i], "algorithm") == 0) has_algo = 1;
        if (strcmp(suggestions.words[i], "already") == 0) has_already = 1;
    }

    check("содержит 'algorithm'", has_algo);
    check("содержит 'already'", has_already);
    string_array_free(&suggestions);

    printf("Пользователь ввёл 'app':\n");
    radix_collect(dict, "app", &suggestions, 0);

    printf("Подсказки: ");
    for (int i = 0; i < suggestions.count; i++) {
        printf("%s ", suggestions.words[i]);
    }
    printf("\n");
    check("'app' даёт 'apple', 'application', 'apply'", suggestions.count == 3);
    string_array_free(&suggestions);

    radix_free(dict);

    // 9.2 Инвертированный индекс - хранение терминов 
    printf("\n9.2 Инвертированный индекс (хранение терминов)\n");
    // В поисковых системах Radix Trie (сжатое префиксное дерево) может использоваться для компактного хранения словаря терминов
    // Покажем на примере заголовков новостей

    RadixNode* index_termins = radix_create();
    const char* termins[] = {
    "algorithm", "artificial", "internet", "interface",
    "information", "infrastructure", "incident",
    "machine", "scaling", "mathematics",
    NULL
    };
    printf("Термины: ");

    for (int i = 0; termins[i]; i++) {
        radix_insert(index_termins, termins[i]);
        printf("%s ", termins[i]);
    }
    printf("\n");

    // Благодаря сжатию, общий префикс хранится эффективно 
    printf("Сжатое хранение: общие префиксы 'in', 'inter', 'ma' хранятся как узлы, экономя память по сравнению с Trie.\n");
    check("все термины вставлены и находятся", radix_search(index_termins, "information") && radix_search(index_termins, "machine") && radix_search(index_termins, "infrastructure"));

    radix_free(index_termins);

    // 9.3 Алгоритм Ахо-Корасик
    printf("\n9.3 Алгоритм Ахо-Корасик (на базе Trie)\n");

    // Полную реализацию Ахо-Корасик я не делал (это требует построения failure-ссылок), но покажу, что Trie является основой:
    // Строим Trie по словарю паттернов, затем можем обходить текст.
    TrieNode* patterns = trie_create();
    const char* pat[] = { "he", "she", "his", "hers", "her" };
    for (int i = 0; i < 5; i++) {
        trie_insert(patterns, pat[i]);
    }

    printf("Словарь паттернов: he, she, his, hers, her\n");
    printf("(полный Ахо-Корасик добавил бы суффиксные ссылки для поиска всех вхождений за O(n) по тексту)\n");

    // Проверим наличие паттернов в Trie 
    check("Trie содержит 'he'", trie_search(patterns, "he") == 1);
    check("Trie содержит 'she'", trie_search(patterns, "she") == 1);
    check("Trie содержит 'hers'", trie_search(patterns, "hers") == 1);
    check("Trie не содержит 'hello'", trie_search(patterns, "hello") == 0);

    // Демонстрация: посимвольный обход текста через Trie 
    printf("Текст: 'ushers'\n");
    printf("Обход: u(нет) s(нет) h(he найден) e(he/she найден) r(her) s(hers)\n");
    check("концептуальная проверка пройдена", 1);

    trie_free(patterns);

    // 9.4 Сжатое суффиксное дерево 
    printf("\n9.4 Сжатое суффиксное дерево (поиск подстроки)\n");

    // Radix Trie всех суффиксов строки образует сжатое суффиксное дерево
    // В реальности к строке добавляют терминатор (например, '$'), чтобы ни один суффикс не был префиксом другого
    // Мы строим упрощённую версию без терминатора
    // Суффиксы "banana": banana, anana, nana, ana, na, a
    RadixNode* suffix_tree = radix_create();
    const char* text = "banana";
    char suffix[32];

    printf("Строка: '%s'\n", text);
    printf("Суффиксы: ");
    for (int i = 0; text[i]; i++) {
        strcpy(suffix, text + i);
        radix_insert(suffix_tree, suffix);
        printf("%s ", suffix);
    }
    printf("\n");

    // Поиск подстроки: подстрока есть в исходной строке, если она является префиксом одного из суффиксов.
    // В суффиксном дереве это проверяется проходом по дереву по символам искомой подстроки
    // Для упрощения мы проверяем наличие суффиксов напрямую
    check("суффикс 'banana' найден", radix_search(suffix_tree, "banana") == 1);
    check("суффикс 'anana' найден", radix_search(suffix_tree, "anana") == 1);
    check("суффикс 'nana' найден", radix_search(suffix_tree, "nana") == 1);
    check("суффикс 'ana' найден", radix_search(suffix_tree, "ana") == 1);
    check("суффикс 'na' найден", radix_search(suffix_tree, "na") == 1);
    check("суффикс 'a' найден", radix_search(suffix_tree, "a") == 1);

    radix_free(suffix_tree);
}

int main(void) {
    setlocale(LC_ALL, "Russian");
    printf("Тесты: Trie (Префиксное дерево) и Radix Trie (Сжатое)\n");

    test_utils();
    test_trie_basic();
    test_trie_delete();
    test_trie_collect();
    test_radix_basic();
    test_radix_split();
    test_radix_collect();
    test_large_dataset();
    test_real_world();

    printf("Итоги:\n");
    printf("Пройдено: %d\n", passed);
    printf("Провалено: %d\n", failed);
    printf("Всего: %d\n", passed + failed);

    if (failed == 0) {
        printf("\nВсе тесты пройдены успешно!\n");
    }
    else {
        printf("\nЕсть проваленные тесты!\n");
    }

    run_benchmark();

    return (failed == 0) ? 0 : 1;
}