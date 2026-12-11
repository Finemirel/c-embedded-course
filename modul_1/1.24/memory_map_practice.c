#include <stdio.h>
#include <stdlib.h>
#include <inttypes.h>

#if defined(BIG_BSS)
static uint8_t big[1000000];
#elif defined(BIG_DATA)
static uint8_t big[1000000] = {1};
#elif defined(BIG_CONST)
static const uint8_t big[1000000] = {1};
#endif

int g_init = 42;       // .data #4
int g_zero;            // .bss #6
const int g_const = 7; // .rodata #2

static void print_maps(void);
void dig(int depth);


int main(int argc, char * argv[]) {
    if (argc != 2) {
      fprintf(stderr, "Usage: %s <part 1-3>\n", argv[0]);
      return 1;
    }
    char *end;
    long part = strtol(argv[1], &end, 10);
    if (*end != '\0') {
      fprintf(stderr, "First argument not a number: %s\n", argv[1]);
      return 1;
    }

    switch (part) {
        case 1: {
            printf("Part %ld\n", part);
            static int s_init = 5;               // .data #5
            static int s_zero;                   // .bss #7
            int local = 1;                       // .stack #9
            const char *lit = "literal";         // pointer in .stack #10 value in .rodata #3
            int *heap = malloc(sizeof *heap);    // pointer in .stack #11 value in .heap #8
            if(heap == NULL) {
                return 1;
            }
            /*не соответствует стандарту C. Стандарт не разрешает переводить указатель на функцию в void *.
            GCC пропускает это молча. С флагом -Wpedantic появится предупреждение
            ISO C forbids initialization between function pointer and 'void *'.
            Но %p формально всё равно требует void *, так что при печати приведение останется.*/
            //void *p_main = &main;                // pointer in .stack #12 value in .text #1
            int (*p_main)(int, char **) = main;
            printf("g_init: %p\n", (void *)&g_init);        // #g_init: 0x64c3bd796010  -> 64c3bd796000-64c3bd797000 rw-p 00003000 08:03 4325994
            printf("g_zero: %p\n", (void *)&g_zero);        // #g_zero: 0x64c3bd79604c  -> 64c3bd796000-64c3bd797000 rw-p 00003000 08:03 4325994
            printf("g_const: %p\n", (void *)&g_const);      // #g_const: 0x64c3bd794008 -> 64c3bd794000-64c3bd795000 r--p 00002000 08:03 4325994
            printf("s_init: %p\n", (void *)&s_init);        // #s_init: 0x64c3bd796014  -> 64c3bd796000-64c3bd797000 rw-p 00003000 08:03 4325994
            printf("s_zero: %p\n", (void *)&s_zero);        // #s_zero: 0x64c3bd796050  -> 64c3bd796000-64c3bd797000 rw-p 00003000 08:03 4325994
            printf("local: %p\n", (void *)&local);          // #local: 0x7fff4db9a81c   -> 7fff4db7a000-7fff4db9c000 rw-p 00000000 00:00 0       [stack]
            printf("lit: %p\n", (void *)&lit);              // #lit: 0x7fff4db9a828     -> 7fff4db7a000-7fff4db9c000 rw-p 00000000 00:00 0       [stack]
            printf("*lit: %p\n", (void *)lit);              // #*lit: 0x64c3bd794053    -> 64c3bd794000-64c3bd795000 r--p 00002000 08:03 4325994
            printf("heap: %p\n", (void *)&heap);            // #heap: 0x7fff4db9a830    -> 7fff4db7a000-7fff4db9c000 rw-p 00000000 00:00 0       [stack]
            printf("*heap: %p\n", (void *)heap);            // #*heap: 0x64c3ec5c26b0   -> 64c3ec5c2000-64c3ec5e3000 rw-p 00000000 00:00 0       [heap]
            printf("p_main: %p\n", (void *)&p_main);        // #p_main: 0x7fff4db9a838  -> 7fff4db7a000-7fff4db9c000 rw-p 00000000 00:00 0       [stack]
            printf("*p_main: %p\n", (void *)p_main);        // #*p_main: 0x64c3bd793289 -> 64c3bd793000-64c3bd794000 r-xp 00001000 08:03 4325994
            print_maps();
            free(heap);
            break;
        }
        case 2: {
            printf("Part %ld\n", part);
            /* #bash
                for v in plain BSS DATA CONST; do
                gcc -Wall -Wextra -O0 -DBIG_$v memory_map_practice.c -o app_$v
                done
                size app_*; ls -l app_**/
            /* #bash
                ./app_BSS 2; ./app_DATA 2; ./app_CONST 2; nm -S app_DATA | grep big
            */
            #if defined(BIG_BSS) || defined(BIG_DATA) || defined(BIG_CONST)
            printf("big at %p, big[0] = %u\n", (void *)big, big[0]);
            #endif
            /*    text      data      bss      dec     hex   filename
                   3816      688  1000104  1004608   f5440   app_BSS
                1003838      688       56  1004582   f5426   app_CONST
                   3816  1000704       56  1004576   f5420   app_DATA
                   3750      688       56     4494    118e   app_plain
            -rwxrwxr-x 1 artem artem   16704 окт 27 10:11 app_BSS
            -rwxrwxr-x 1 artem artem 1016128 окт 27 10:11 app_CONST
            -rwxrwxr-x 1 artem artem 1016720 окт 27 10:11 app_DATA
            -rwxrwxr-x 1 artem artem   16672 окт 27 10:11 app_plain*/

            /*Part 2
                big at 0x62585b19c080, big[0] = 0
            Part 2
                big at 0x5f0619a2d020, big[0] = 1
            Part 2
                big at 0x625ce510d020, big[0] = 1
            0000000000004020 00000000000f4240 d big*/

            /*(а) Почему app_BSS почти не вырос, а app_DATA вырос примерно на 1 МБ?
                В app_BSS массив не имеет явного инициализатора, поэтому его начальное содержимое равно нулю.
            Массив попадает в BSS: ему выделяется память при запуске программы, но миллион нулевых
            байтов не нужно хранить непосредственно в исполняемом файле.
                В app_DATA массив имеет инициализатор {1}. Первый элемент равен единице,
            остальные элементы равны нулю. Массив целиком относится к инициализированным изменяемым данным,
            поэтому его начальные значения сохраняются в исполняемом файле и копируются в память при загрузке.
            Из-за этого файл увеличивается примерно на 1 000 000 байт.

            (б) В какую колонку size попал BIG_CONST?
                В колонку text. Массив объявлен с const и обычно размещается в секции .rodata.
            В используемом формате вывода GNU size эта секция учитывается в колонке text,
            поэтому размер text увеличился примерно на 1 МБ.

            (в) Как это выглядело бы на Blue Pill?
                BSS расходует SRAM, но для нулевых значений массива не требуется хранить
            отдельную копию во Flash. DATA расходует и Flash, где находятся начальные значения, и SRAM,
            куда они копируются при запуске. CONST обычно хранится во Flash и не требует
            отдельной копии массива в SRAM.*/
            break;
        }
        case 3: {
            printf("Part %ld\n", part);
            dig(5);  // Стек растёт вниз
            char * mal_one = malloc(32);
            if(NULL == mal_one) {
                return 1;
            }
            char * mal_two = malloc(32);
            if(NULL == mal_two) {
                free(mal_one);
                return 1;
            }
            char * mal_three = malloc(32);
            if(NULL == mal_three) {
                free(mal_one);
                free(mal_two);
                return 1;
            }
            printf("Addres mal_one = %p, %" PRIuPTR "\n", (void *)mal_one, (uintptr_t)mal_one);
            printf("Addres mal_two = %p, %lu\n", (void *)mal_two, (unsigned long)(void *)mal_two);
            printf("Addres mal_three = %p, %lu\n", (void *)mal_three, (unsigned long)(void *)mal_three);
            // Куча растёт вверх
            free(mal_one);
            free(mal_two);
            free(mal_three);
            break;
        }
        default: {
            fprintf(stderr, "Unknown part: %ld\n", part);
            break;
        }
    }
}

static void print_maps(void) {
    FILE *f = fopen("/proc/self/maps", "r");
    if (!f) { perror("fopen"); return; }
    char line[256];
    while (fgets(line, sizeof line, f))
        fputs(line, stdout);
    fclose(f);
}

void dig(int depth) {
    char pad[100];
    pad[0] = (char)depth;
    int marker;
    printf("Call: %d - addres marker = %p, %" PRIuPTR "\n", /*6 - depth*/pad[0], (void *)&marker, (uintptr_t)(void *)&marker);
    depth--;
    if(0 < depth) {
        dig(depth);
    }
}