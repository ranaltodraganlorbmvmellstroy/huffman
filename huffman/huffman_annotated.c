#include <stdio.h>      // ввод-вывод: fopen, fgetc, fputc, perror, printf
#include <stdlib.h>     // malloc, free, realloc, exit
#include <stdint.h>     // фиксированные целочисленные типы: uint64_t
#include <string.h>     // memcpy, strcmp, strdup
#include <errno.h>      // errno (опционально для сообщений об ошибках)

#define ALPH 256       // количество возможных символов (вещаем байты 0..255)

/* --- Определение структуры узла дерева Хаффмана --- */
/* typedef struct Node {...} Node;  дает возможность писать Node вместо struct Node */
typedef struct Node {
unsigned char symbol;   // символ (байт) - используется только в листах
uint64_t freq;          // частота (вес) узла - сколько символов в под дереве
struct Node *left;      // указатель на левого ребёнка (NULL, если нет)
struct Node *right;     // указатель на правого ребёнка (NULL, если нет)
} Node;

/* --- Определение структуры минимальной кучи (min-heap) --- */
typedef struct MinHeap {
int size;               // текущее количество элементов в куче
int vmesimost;           // вместимсть массива (сколько выделено)
Node **array;           // динамический массив указателей на Node (Node *)
} MinHeap;

/* ---------------- ВСПОМОГАТЕЛЬНЫЕ ФУНКЦИИ ---------------- */

/* Создать новый узел Node
symbol - байт/символ, freq - его частота
возвращает укаатель на выделенный узел
*/
Node* create_node(unsigned char symbol, uint64_t freq) {
Node* n = (Node*)malloc(sizeof(Node));    // выделяем память под структуру Node
if (!n) {// проверяем успешность выделения
perror("malloc");// печатаем причину сбоя
exit(1);                              // аварийно завршаем - без памяти ничего не сделаем
}
n->symbol = symbol;// сохраняем символ в поле структуры
n->freq = freq;// сохраняем частоту
n->left = n->right = NULL;// инициализируем указфтели на детей как NULL
return n;// возвращаем указатель на созданный узел
}
/* Сводка create_node:
Назначение: создать единичный узел (лист) или временный внутренний узел*/

/* Создать пустую минимальную кучу с начальной vmesimost */
MinHeap* create_minheap(int vmesimost) {
MinHeap* h = (MinHeap*)malloc(sizeof(MinHeap));  // выделяем память под MinHeap
if (!h) { perror("malloc"); exit(1); }
h->size = 0;// пока элементов 0
h->vmesimost = vmesimost > 0 ? vmesimost : 4;      // если vmesimost некорректен - ставим запас
h->array = (Node**)malloc(sizeof(Node*) * h->vmesimost); // выделяем масасив указателей
if (!h->array) { perror("malloc"); exit(1); }
return h;
}
/* Сводка create_minheap:
Назначение: подготовить контейнер для хранения узлов с оперативной вставкой/доставанием минимума*/

/* Поменять два указателя местами (вспомогательная функция) */
void swap_node(Node **a, Node **b) {
Node *t = *a;  // временная переменная хранимт первый указатель
*a = *b;// копируем второй в первое место
*b = t;// в второе место кладём сохранённый первый
}
/* Сводка swap_node:
Назначение: простая перестановка указателей - использыуется при поддержании свойств кучи
*/

/* Восстановление свойства min-heap начиная с индекса idx (опускаем вниз элемент) */
void min_heapify(MinHeap* h, int idx) {
int smallest = idx;// предполагаем, что текущий индекс - минимальный
int l = 2*idx + 1;// индекс левого ребёнка в 0-индексном массиве
int r = 2*idx + 2;// индекс правого ребёнка
if (l < h->size && h->array[l]->freq < h->array[smallest]->freq)
smallest = l;// если левый меньше - он кандидат
if (r < h->size && h->array[r]->freq < h->array[smallest]->freq)
smallest = r;// если правый ещё меньше - обновляем
if (smallest != idx) {// если минимальный не родитель - меняем и спускаем вниз
swap_node(&h->array[smallest], &h->array[idx]);
min_heapify(h, smallest);// рекурсивно продолжаем для позиции, куда переместили
}
}
/* Сводка min_heapify:
Назначение: гарантирует, что у данного поддерева собалюдается heap-property (родитель <= дети)*/

/* Вставка узла в кучу (поднятие вверх при необходимости) */
void vstavka_heap(MinHeap* h, Node* node) {
if (h->size == h->vmesimost) {// если массив заполнен - расширяем
h->vmesimost *= 2;// увеличиваем вдвое
h->array = (Node**)realloc(h->array, sizeof(Node*) * h->vmesimost);
if (!h->array) { perror("realloc"); exit(1); }
}
int i = h->size++;// позиция для встаквки - конец текущего диапазона
h->array[i] = node;// помещаем указатель на узел
// "всплываем" элемент вверх пока оно меньше родителя, чтобы восстановить heap-property
while (i && h->array[(i-1)/2]->freq > h->array[i]->freq) {
swap_node(&h->array[i], &h->array[(i-1)/2]);
i = (i-1)/2;// переходим к родителю
}
}
/* Сводка vstavka_heap:
Назначение: добавить новый элемент и поддержать корректную структуру min-heap*/

/* Извлечение минимального (корня кучи) Возвращает указатель на Node */
Node* extract_min(MinHeap* h) {
if (h->size == 0) return NULL;// если пусто - возврцащаем NULL
Node* root = h->array[0];// минимальный элемент - в вершине
h->array[0] = h->array[--h->size];// перемещаем последний элемент на вершину
min_heapify(h, 0);// и опускаем его вниз, чтобы восстановить порядок
return root;// возвращаем исходный минимальный узел
}
/* Сводка extract_min:
Назначение: полеучить узел с наименьшей частотой*/

/* Построение дерева Хаффмана по таблице частот (freq[0..255]) */
Node* build_huffman_tree(uint64_t freq[ALPH]) {
int i;
int nonzero = 0;// количество символов с ненулевой частотой
for (i = 0; i < ALPH; ++i) {
if (freq[i]) nonzero++;// считаем скоцлько символов вообще встречается
}
if (nonzero == 0) return NULL;  // если файл пустой - дерево не строим


// создаём кучу с начальной вместимостью nonzero + небольшая подушка
MinHeap* h = create_minheap(nonzero + 4);
// для каждого символа с ненулевой частотой создаём лист и вставляем в кучу
for (i = 0; i < ALPH; ++i) {
    if (freq[i]) vstavka_heap(h, create_node((unsigned char)i, freq[i]));
}

// особый случай: если в фацйле был только один символ,
// то создаём фиктивный родитель, чтобы дерево имело хотя бы два уровня
if (h->size == 1) {
    Node* only = extract_min(h);// единственный узел
    Node* root = create_node(0, only->freq);    // создаём новый узел-родитель
    root->left = only;// помещаем единственный узел в левое поддерево
    vstavka_heap(h, root);// вставляем обратно как единственную вершину
}

// основной цикл: извлекаем два минимальных узла, объединяем и кладём обратно
while (h->size > 1) {
    Node* a = extract_min(h);// первый минимум
    Node* b = extract_min(h);// второй минимум
    Node* parent = create_node(0, a->freq + b->freq); // создаём родителя: суммарная частота
    parent->left = a;// левый ребёнок = a
    parent->right = b;// правый ребёнок = b
    vstavka_heap(h, parent);// возвращаем комбинированный узел обратно в кучу
}

Node* root = extract_min(h);                      // последний элемент - корень дерева
free(h->array);// освобождаем внутренние ресурсы кучи
free(h);
return root;// возвращаем корень построенного дерева


}
/* Сводка build_huffman_tree:
Назначение: построить оптимальное префиксное дерево Хаеффмана из таблицы частот*/

/* Генерация кодов: проход по дереву, накопление битовой строки в arr
codes[] - массив строк (по индексу символа) куда запишется код как "0"/"1" символы
*/
void generate_codes(Node* root, char* arr, int top, char *codes[ALPH]) {
if (!root) return;                                // защита: если нет узла - выходим
// если достигли листа (нет детей) - записываем строку кода
if (!root->left && !root->right) {
arr[top] = '\0';// завершающий нулевой символ для строки
// strdup дублирует буфер arr в новую динамическую строку и возвращает указатель
codes[root->symbol] = strdup(arr);            // сохраняем код для соответствующего символа
return;// выходим: для листа больше не идём глубже
}
// если есть левый ребёнок - добавляем '0' в код и рекурсивно спускаемся
if (root->left) {
arr[top] = '0';
generate_codes(root->left, arr, top+1, codes);
}
// если есть правый ребёнок - добавляем '1' и рекурсивено спускаемся
if (root->right) {
arr[top] = '1';
generate_codes(root->right, arr, top+1, codes);
}
}
/* Сводка generate_codes:
Назначение: получить для каждого символа (листа) его битовый код как строку '0'/'1'*/

/* Рекурсивная функция освобождения памяти дерева */
void free_tree(Node* root) {
if (!root) return;// если NULL - ничего делать не надо
free_tree(root->left);// сначала освобождаем левое поддерево
free_tree(root->right);// затем правое
free(root);// затем сам узел
}
/* Сводка free_tree:
Назначение: корректно рекурсивлно освободить всё дерево во избежание утечек памяти*/

/* ------------------- Битовая запись и чтение (BitWriter / BitReader) ----------------- */

/* Структура для построчной (побитовой) записи в файл */
typedef struct BitWriter {
FILE *f;// FILE* куда пишем байты
unsigned char buf;// буфер-байт, собираем биты в него
int filled;// сколько битов уже заняцто в buf (0..7)
uint64_t written_bytes;  // сколько байт реально записано (опциональная статистика)
} BitWriter;

/* Создать BitWriter для данного FILE* */
BitWriter* bw_create(FILE *f) {
BitWriter *bw = malloc(sizeof(BitWriter));
if (!bw) { perror("malloc"); exit(1); }
bw->f = f;// сохраняем указатель на файл
bw->buf = 0;// очищаем буфер
bw->filled = 0;// пока не написано ни одного бита в buf
bw->written_bytes = 0;    // пока нет записанных байт
return bw;
}

/* Записать 1 бит (значение 0 или 1) в BitWriter */
void bw_write_bit(BitWriter *bw, int bit) {
if (bit) bw->buf |= (1 << (7 - bw->filled));  // если бит=1 - ставим соответствующий бит в байте (по MSB->LSB)
bw->filled++;// увеличиваем счётчик заполненных битов
if (bw->filled == 8) {// если набрали полный байт
fputc(bw->buf, bw->f);// записываем этот байт в файл
bw->written_bytes++;                      // обновляем счётчик записанных байт
bw->buf = 0;// очищаем буфер
bw->filled = 0;// и сбрасываем заполненность
}
}
/* Сводка bw_write_bit:
Назначение: аккумулировать биты в байт и запкисать по достижении 8 бит*/

/* Записать строку битов "0101..." (используется для записи кода символа) */
void bw_write_bits(BitWriter *bw, const char *bits) {
for (const char *p = bits; *p; ++p) {
bw_write_bit(bw, *p == '1');    // каждый символ строки '0'/'1' превращаем в бит и пишем
}
}
/* Сводка bw_write_bits:
Назначение: удобный обход для записи кода символа, представленного строкой*/

/* Сбросить буфер: записать последний частично заполненный байт и вернуть количество паддинга (число неиспользованных битов) */
int bw_flush(BitWriter *bw) {
int zapolnenie = 0;                          // сколько бит осталпось не заполненными до полного байта
if (bw->filled) {                         // если есть незаписанные биты в буфере
fputc(bw->buf, bw->f);                // дописываем последний байт (остаточные биты нулевые)
bw->written_bytes++;
zapolnenie = 8 - bw->filled;            // вычисляем сколько бит были "пустыми" в конце
bw->buf = 0;
bw->filled = 0;
}
return zapolnenie;// возвращаем число zapolnenie-бит
}

/* Освободить BitWriter (основной ресурс - только паммять структуры, FILE закрывает вызывающая сторона) */
void bw_free(BitWriter *bw) {
free(bw);
}
/* Сводка BitWriter:
Назначение: удобная абстракция для записи битов в файл, аккумулирует биты в байт*/

/* ------------------- BitReader: чтение битов из файла ------------------- */

typedef struct BitReader {
FILE *f;                // FILE* откуда читаем
unsigned char buf;      // текущий байт-буфер
int filled;             // индекс следующего бита в buf (0..7) если 8 - нужно читать новый байт
int eof;                // флаг EOF
} BitReader;

/* Создать BitReader для данного FILE* */
BitReader* br_create(FILE *f) {
BitReader *br = malloc(sizeof(BitReader));
if (!br) { perror("malloc"); exit(1); }
br->f = f;
br->buf = 0;
br->filled = 8;  // запущцено так, чтобы при первом br_read_bit произошло чтение нового байта
br->eof = 0;
return br;
}

/* Прочитать 1 бит; возвращает 0 или 1, или -1 при EOF */
int br_read_bit(BitReader *br) {
if (br->filled == 8) {// если буфер пустой - читаем новый байт
int c = fgetc(br->f);// читаем байт из файла
if (c == EOF) { br->eof = 1; return -1; } // если конец файла - возвращаем -1
br->buf = (unsigned char)c;// сохраняем прочитанный байт в буфер
br->filled = 0;// следующий бит - нулевой (MSB)
}
int bit = (br->buf >> (7 - br->filled)) & 1;  // извлекаем нужный бит (MSB-first)
br->filled++;// увеличиваем смещение
return bit;// возвращаем 0 или 1
}

/* Освободить BitReader */
void br_free(BitReader *br) {
free(br);
}
/* Сводка BitReader:
Назначение: читать по одному биту из файла*/

/* ------------------- Функция кодирования файла (encode) ------------------- */

/* encode_file: считывает входной фйайл, строит дерево Хаффмана и записывает сжатый файл*/
int encode_file(const char *inpath, const char *outpath) {
FILE *in = fopen(inpath, "rb");             // открываем входной файл в бинарном режиме для чтения
if (!in) { perror("fopen input"); return 1; }

uint64_t freq[ALPH];// массив частот для всех возможных байтов
memset(freq, 0, sizeof(freq));// инициализируем нулями
uint64_t total = 0;// общее число прочитанных байт

int c;
while ((c = fgetc(in)) != EOF) {// читаем файл по байтам до EOF
    freq[(unsigned char)c]++;// увеличиваем счётчик для прочитанного байта
    total++;// считаем общий размер
}
if (ferror(in)) { perror("read"); fclose(in); return 1; } // проверка ошибки чтения

rewind(in);// возвращаемся в начало файла для второй фазы (записи битов)

Node *root = build_huffman_tree(freq);      // строим дерево Хаффмана по частотам
char *codes[ALPH];                          // массив указатлелей на строки с кодами
for (int i = 0; i < ALPH; ++i) codes[i] = NULL; // инициализируем NULL'ами

if (root) {
    char arr[512];                          // временный буфер для кода (максимум 512 бит для безопасности)
    generate_codes(root, arr, 0, codes);   // генерируем коды для всех символов
} else {
    fprintf(stderr, "Empty input file.\n");
    fclose(in);
    return 1;
}

FILE *out = fopen(outpath, "wb");           // открываем выходной файл в бинарном режиме
if (!out) { perror("fopen output"); fclose(in); return 1; }

/* Записываем заголовок: magiya, оригинальный размер и зарезервированное поле zapolnenie */
fwrite("HUF1", 1, 4, out);                  // "магическая метка" - позволяет проверять файл при декодировании
fwrite(&total, sizeof(total), 1, out);      // запиысываем исходный размер (uint64_t little-endian)
uint32_t zapolnenie_placeholder = 0;           // временное значение zapolnenie (запишем позже)
fwrite(&zapolnenie_placeholder, sizeof(zapolnenie_placeholder), 1, out);

/* Записываем таблицу частот: фиксированный блок 256 * 8 = 2048 байт
   Это упрощает декодирование: не нужно хранить количество различных символов и их пары
   Минус: заголовок восьмибайтовых частот всегда занимает 2048 байт
*/
for (int i = 0; i < ALPH; ++i) fwrite(&freq[i], sizeof(freq[i]), 1, out);

/* Запись битового потока */
BitWriter *bw = bw_create(out);             // создаём BitWriter для удобного посимвольного добавления бит
while ((c = fgetc(in)) != EOF) {            // читаем второй раз исходный файл по байтам
    const char *s = codes[(unsigned char)c];// получаем строковое представление кода для символа
    if (!s) { fprintf(stderr,"Error: no code for symbol %d\n", c); fclose(in); fclose(out); return 1; }
    bw_write_bits(bw, s);                   // записываем все биты строки кода в битовый буфер
}
int zapolnenie = bw_flush(bw);                 // дописываем последний частично заполненный байт и получаем zapolnenie
bw_free(bw);                                // освобождаем BitWriter (FILE закроется ниже)

/* Перезаписываем поле zapolnenie в заголовке: возвращаемся к позмиции после магии и размера*/
fseek(out, 4 + sizeof(total), SEEK_SET);   // позиция: 4 байта магии + 8 байт размера = смещение
uint32_t zapolnenie_u32 = (uint32_t)zapolnenie;   // приводим к uint32_t
fwrite(&zapolnenie_u32, sizeof(zapolnenie_u32), 1, out);

fclose(in);
fclose(out);

/* Освобождаем коды (каждый был strdup-нут) и дерево */
for (int i = 0; i < ALPH; ++i) if (codes[i]) free(codes[i]);
free_tree(root);

/* Печать небольшой статистики */
uint64_t compressed_size = 0;
FILE *fcomp = fopen(outpath, "rb");
if (fcomp) { fseek(fcomp, 0, SEEK_END); compressed_size = ftell(fcomp); fclose(fcomp); }
printf("Encoded '%s' -> '%s'\n", inpath, outpath);
printf("Original bytes: %llu\n", (unsigned long long)total);
printf("Compressed bytes: %llu (zapolnenie bits: %u)\n", (unsigned long long)compressed_size, (unsigned)zapolnenie);
if (total) {
    double ratio = (double)compressed_size / (double)total;
    printf("Compression ratio: %.3f\n", ratio);
}
return 0;

}
/* Сводка encode_file:
Назначение: читать фаsйл, строить дерево, генерировать коды, записывать заголовок и битовый поток
*/

/* ------------------- Функция декодирования (decode) ------------------- */

/* decode_file: читает файл в формате, записанном encode_file, восстанавливает исходный файл */
int decode_file(const char *inpath, const char *outpath) {
FILE *in = fopen(inpath, "rb");            // открываем сжатый файл для чтения
if (!in) { perror("fopen input"); return 1; }

char magiya[5] = {0};// буфер для магии (4 байта + нуль)
if (fread(magiya, 1, 4, in) != 4 || strcmp(magiya, "HUF1") != 0) {
    fprintf(stderr, "Not a HUF1 file or corrupt header.\n");
    fclose(in);
    return 1;
}

uint64_t original_size = 0;
fread(&original_size, sizeof(original_size), 1, in); // читаем ожидаемый исходный размер
uint32_t zapolnenie_bits = 0;
fread(&zapolnenie_bits, sizeof(zapolnenie_bits), 1, in);   // читаем zapolnenie (сколько бит концом не используются)

uint64_t freq[ALPH];
for (int i = 0; i < ALPH; ++i) fread(&freq[i], sizeof(freq[i]), 1, in); // читаем таблицу частот

Node *root = build_huffman_tree(freq);      // восстанавливаем дерево по частотам
if (!root) { fprintf(stderr, "Empty or corrupt tree.\n"); fclose(in); return 1; }

BitReader *br = br_create(in);// создаём читатель битов
FILE *out = fopen(outpath, "wb");// открываем выходной файл для записи восстановленных байт
if (!out) { perror("fopen output"); fclose(in); return 1; }

uint64_t written = 0;                       // сколько байт уже восстановлено

// Особый случай: дерево состоит из одного листа (входной файл был из одного символа)
if (!root->left && !root->right) {
    unsigned char sym = root->left ? root->left->symbol : root->symbol;
    // Если root->left не NULL - это конструкция для случая, где мы специально создали фиктивного родителя;
    // иначе используем symbol в корне
    for (uint64_t i = 0; i < original_size; ++i) fputc(sym, out);
    written = original_size;
} else {
    // общий случай: идём по битам и спускаемся по дереву
    Node *curr = root;
    while (written < original_size) {
        int bit = br_read_bit(br);          // читаем 1 бит
        if (bit == -1) break;               // неожиданно EOF - прерываем
        if (bit == 0) curr = curr->left;    // 0 -> влево
        else curr = curr->right;            // 1 -> вправо
        if (!curr->left && !curr->right) {  // если дошли до листа
            fputc(curr->symbol, out);      // записываем символ в выходной файл
            written++;                     // увеличиваем счётчик восстановленных байт
            curr = root;                   // возвращаемся к корню для следующего символа
        }
    }
}

br_free(br);// освобождаем BitReader (FILE останется открыным и закроется ниже)
fclose(in);
fclose(out);
free_tree(root);// освобождаем структуру дерева

printf("Decoded '%s' -> '%s'\nRecovered bytes: %llu (expected %llu)\n", inpath, outpath,
       (unsigned long long)written, (unsigned long long)original_size);
    if (written != original_size) {
        fprintf(stderr, "Warning: recovered size differs from header original_size.\n");
        return 1;
    }
return 0;
}
/* Сводка decode_file:
Назначение: прочитать заголовок и таблицу частот, восстановить дерево и декодировать битовый поток
*/

/* ------------------- main: парсер командной строки ------------------- */

int main(int argc, char **argv) {
if (argc < 4) {   // проверяем количество аргументов
fprintf(stderr, "Usage:\n  %s encode <infile> <outfile>\n  %s decode <infile> <outfile>\n", argv[0], argv[0]);
return 1;
    }
    if (strcmp(argv[1], "encode") == 0) {    // если режим encode
        return encode_file(argv[2], argv[3]);
    } else if (strcmp(argv[1], "decode") == 0) { // если режим decode
        return decode_file(argv[2], argv[3]);
    } else {
        fprintf(stderr, "Unknown mode '%s'. Use 'encode' or 'decode'.\n", argv[1]);
    return 1;
    }
}