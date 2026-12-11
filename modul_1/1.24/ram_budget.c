#include <stdint.h>

uint8_t  uart_rx_buf[2048];  //.bss 2048 byte
uint8_t  uart_tx_buf[2048];  //.bss 2048 byte
uint16_t adc_samples[4096];  //.bss 8192 byte
const float sin_table[1024] = {0.0f, 0.00614f, 0.01227f}; /* таблица посчитана заранее, в работе не меняется */
//.data 4096 byte after add const -> .rodata 4096 byte

const char help_text[512]  = "Commands: move <steps>, home, grab, release, status";
//.data 512 byte after const -> .rodata 512 byte

int32_t  motor_steps = 200;   /* меняется в рантайме */  //.data 4 byte
uint32_t error_count;           //.bss 4 byte

/*before const foat... 16904 (bss 12292 + sin_table 4096 + help_text 512 + motor_steps 4) + 4096 reserve fo local var byte RAM
21000 - 20480 = 520 byte not enough,
after 16904 byte RAM: bss 12292 byte + help_text 512 byte + motor_steps 4 byte + 4096 byte reserve for local var
20480 - 16904 =  3576 byte free
after const char help_text[512]
RAM + 512 byte = 4088 byte free
*/
/*
before const float
   text    data     bss     dec     hex filename
     32    4612   12292   16936    4228 ram_budget.o

after const float
   text    data     bss     dec     hex filename
   4128     516   12292   16936    4228 ram_budget.o

after const char
   text    data     bss     dec     hex filename
   4640       4   12292   16936    4228 ram_budget.o
*/
