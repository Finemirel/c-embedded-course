#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>

enum {
    ST_MOTOR_EN = 1u << 0,   // мотор включён
    ST_HOMED    = 1u << 1,   // нашёл ноль по датчику Холла
    ST_MAGNET   = 1u << 2,   // электромагнит включён
    ST_MOVING   = 1u << 3,   // робот движется
    ST_ERROR    = 1u << 7,   // произошла ошибка
};

#define READY_MASK  (ST_MOTOR_EN | ST_HOMED | ST_ERROR)
#define READY_VALUE (ST_MOTOR_EN | ST_HOMED)

typedef struct NameAndMask{
  const uint8_t mask;
  const char * name;
} NameAndMask;

static NameAndMask list[] = {{ST_MOTOR_EN, "MOTOR_EN"}, {ST_HOMED, "HOMED"}, {ST_MAGNET, "MAGNET"},{ST_MOVING, "MOVING"}, {ST_ERROR, "ERROR"}};

static uint32_t GPIOC_ODR = 0x00A5;
static const int8_t LED_PIN = 13;
static uint32_t GPIOC_CRH = 0x44444444;

void print_bin(uint32_t v, int8_t bits);

void pin_set(uint32_t * reg, uint8_t pin);
void pin_reset(uint32_t * reg, uint8_t pin);
void pin_toggle(uint32_t * reg, uint8_t pin);
int8_t pin_read(uint32_t * reg, uint8_t pin);
void led_on(uint32_t * reg);
void led_off(uint32_t * reg);
void led_blink(uint32_t * reg, uint32_t times);
void print_status_led(void);
void print_status(uint8_t s);
int ready_to_move(uint8_t s);

void field_write(uint32_t * reg, unsigned shift, unsigned width, uint32_t value);
uint32_t field_read(uint32_t reg, unsigned shift, unsigned width);

int main(int argc, char * argv[]) {
    if (argc != 2) {
      fprintf(stderr, "Usage: %s <part 1-5>\n", argv[0]);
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
      print_bin(0x00A5, 16);
      print_bin(0x2000, 16);
      break;
    }
    case 2: {
      printf("Part %ld\n", part);
      print_bin(GPIOC_ODR, 16);
      print_status_led();
      led_off(&GPIOC_ODR);
      print_bin(GPIOC_ODR, 16);
      led_on(&GPIOC_ODR);
      print_bin(GPIOC_ODR, 16);
      pin_toggle(&GPIOC_ODR, LED_PIN);
      print_bin(GPIOC_ODR, 16);
      print_status_led();
      print_bin(GPIOC_ODR, 16);
      led_blink(&GPIOC_ODR, 3);
      print_bin(GPIOC_ODR, 16);
      break;
    }
    case 3: {
      printf("Part %ld\n", part);
      print_bin(GPIOC_CRH, 32);
      uint32_t value = field_read(GPIOC_CRH, 20, 4);
      printf("value = %u\n", value);
      field_write(&GPIOC_CRH, 20, 4, 2);
      print_bin(GPIOC_CRH, 32);
      value = field_read(GPIOC_CRH, 20, 4);
      printf("value = %u\n", value);
      print_bin(GPIOC_CRH, 32);
      puts(GPIOC_CRH == 0x44244444u ? "OK" : "FAIL");
      break;
    }
    case 4: {
      printf("Part %ld\n", part);
      uint8_t arr[6] = {0xFF, 0x03, 0x83, 0x01, 0x0F, 0x80};
      int expected[6] = {0, 1, 0, 0, 1, 0};
      for(size_t i = 0; i < sizeof(arr)/sizeof(arr[0]); i++) {
        printf("byte_status = %08b\n", arr[i]);
        print_status(arr[i]);
        if(ready_to_move(arr[i])) {
          puts("Robot is ready");
        } else {
          puts("Robot is not ready");
        }
        puts(ready_to_move(arr[i]) == expected[i] ? "OK" : "FAIL");
      }
      break;
    }
    case 5: {
      printf("Part %ld\n", part);
      uint8_t sensors = 0xFF;
      //promoted bitwise complement of an unsigned value is always nonzero
      /*Оператор ~ инвертирует все биты типа операнда после целочисленного
      продвижения, а не только те биты, которые отводены под число*/
      if (~sensors == (~0 - 0xFF)) {
      // if ((uint8_t)~sensors == 0)   // вернуть результат в 8 бит
        puts("все сработали");
      } else {
        puts("не все");
      }
      /*int8_t sensors = 0xFF;
      //promoted bitwise complement of an unsigned value is always nonzero
      if (~sensors == 0) {
        puts("все сработали");
      } else {
        puts("не все");
      }*/
      /*
      s                   Реальная ошибка?  Что делает строка
      ST_MOTOR_EN (0x01)  нет               печатает ERROR! (ложная тревога)
      ST_ERROR (0x80)     да                0x80 & 1 = 0, молчит

        if ((s & ST_ERROR) == ST_ERROR)   // точная форма, нужна для многобитовой маски
        if (s & ST_ERROR)                 // для одного бита достаточно и так
      */
      uint8_t s = ST_MOTOR_EN;           // ошибки нет
      if ((s & ST_ERROR) == ST_ERROR) {
        puts("ERROR!");
      }
      break;
    }
    default: {
      fprintf(stderr, "Unknown part: %ld\n", part);
      break;
    }
  }

    return 0;
}

void print_bin(uint32_t v, int8_t bits) {
  if(bits > 32 || bits < 1) {
    printf("Size not correct\n");
    return;
  }
  int8_t count = bits%4;
  for (int8_t i = bits - 1; i >= 0; i--) {
    printf("%b", (v >> i)&0x1u);
    count++;
    if(count == 4) {
      printf(" ");
      count = 0;
    }
  }
  printf("\n");
}

void pin_set(uint32_t * reg, uint8_t pin) {
  *reg = *reg | (1u << pin);
}

void pin_reset(uint32_t * reg, uint8_t pin) {
  *reg &= ~(1u << pin);
}

void pin_toggle(uint32_t * reg, uint8_t pin) {
  *reg = *reg ^ (1u << pin);
}

int8_t pin_read(uint32_t * reg, uint8_t pin) {
  int8_t result = 0;
  if((*reg & (1u << pin)) > 0) {
    result = 1;
  }
  return result;
}

void led_on(uint32_t * reg) {
  pin_reset(reg, LED_PIN);
  puts("Led is on!");
}

void led_off(uint32_t * reg) {
  pin_set(reg, LED_PIN);
  puts("Led is off!");
}

void led_blink(uint32_t * reg, uint32_t times) {
  uint32_t first_state = *reg;
  for(uint32_t i = 0; i < times; i++) {
    pin_toggle(reg, LED_PIN);
    print_status_led();
    pin_toggle(reg, LED_PIN);
    print_status_led();
  }
  puts(*reg == first_state ? "OK" : "FAIL");
}

void print_status_led(void) {
  int8_t result = pin_read(&GPIOC_ODR, LED_PIN);
  if(result == 1) {
    puts("LED IS OFF");
  } else {
    puts("LED IS ON");
  }
}

void field_write(uint32_t * reg, unsigned shift, unsigned width, uint32_t value) {
  uint32_t mask = ((1u << width) - 1u) << shift;
  *reg &= ~mask;
  *reg |= (value << shift);
}

uint32_t field_read(uint32_t reg, unsigned shift, unsigned width) {
  uint32_t mask = ((1u << width) - 1u);
  uint32_t value = (reg >> shift) & mask;
  return value;
}

void print_status(uint8_t s) {
  for(unsigned long i = 0; i < sizeof(list)/sizeof(list[0]); i++) {
    if(s & list[i].mask) {
      printf("%s\n", list[i].name);
    }
  }
}

int ready_to_move(uint8_t s) {
  return (s & READY_MASK) == READY_VALUE;
}