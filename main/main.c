#include <stdio.h>
#include "driver/gpio.h"
#include "driver/spi_master.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_err.h"
#include "reader.h"
#include "pages.h"

enum { DC=3, RESET=10, MOSI=7, CLOCK_PIN=6, CS=4 };
static const int keys[] = {0, 1, 5};
static spi_device_handle_t lcd;
static Reader state = {.dark=true};
static const int count = sizeof pages / sizeof pages[0];

static void send_bytes(int data, const void *buf, int len) {
    ESP_ERROR_CHECK(gpio_set_level(DC, data));
    spi_transaction_t t = {.length=len*8, .tx_buffer=buf};
    ESP_ERROR_CHECK(spi_device_polling_transmit(lcd, &t));
}
static void command(uint8_t c) { send_bytes(0, &c, 1); }

static void start_display(void) {
    spi_bus_config_t bus = {.mosi_io_num=MOSI, .sclk_io_num=CLOCK_PIN,
        .miso_io_num=-1, .quadwp_io_num=-1, .quadhd_io_num=-1};
    spi_device_interface_config_t dev = {.clock_speed_hz=10000000,
        .spics_io_num=CS, .queue_size=1, .mode=0};
    ESP_ERROR_CHECK(spi_bus_initialize(SPI2_HOST, &bus, SPI_DMA_CH_AUTO));
    ESP_ERROR_CHECK(spi_bus_add_device(SPI2_HOST, &dev, &lcd));
    gpio_config_t outputs = {.mode=GPIO_MODE_OUTPUT,
        .pin_bit_mask=(1ULL<<DC)|(1ULL<<RESET)};
    ESP_ERROR_CHECK(gpio_config(&outputs));
    gpio_set_level(RESET,0);
    vTaskDelay(pdMS_TO_TICKS(30));
    gpio_set_level(RESET,1);
    vTaskDelay(pdMS_TO_TICKS(150));
    command(0x11); // Sleep out
    vTaskDelay(pdMS_TO_TICKS(150));
    command(0x3A);
    send_bytes(1,(uint8_t[]){0x55},1); // RGB565
    command(0x36);
    send_bytes(1,(uint8_t[]){0},1);
    command(0x21); // Panel inversion
    command(0x29);
    vTaskDelay(pdMS_TO_TICKS(50));
}

static void draw(void) {
    static uint16_t row[240];
    command(0x2A);
    send_bytes(1,(uint8_t[]){0,0,0,239},4);
    command(0x2B);
    send_bytes(1,(uint8_t[]){0,0,1,63},4);
    command(0x2C);
    for (int y=0; y<320; y++) {
        for (int x=0; x<240; x++) {
            bool ink = pages[state.page][30*y+x/8] & (128>>(x%8));
            row[x] = (ink == state.dark) ? 0xffff : 0;
        }
        send_bytes(1,row,sizeof row);
    }
    printf("Page %d/%d dark=%d\n", state.page+1,count,state.dark);
}

void app_main(void) {
    gpio_config_t buttons = {.mode=GPIO_MODE_INPUT,.pull_up_en=GPIO_PULLUP_ENABLE};
    for (int i=0;i<3;i++) buttons.pin_bit_mask |= 1ULL<<keys[i];
    ESP_ERROR_CHECK(gpio_config(&buttons));
    start_display();
    draw();
    // Require three matching samples before accepting a change.
    int samples[3]={0};
    bool held[3]={0};
    while (1) {
        vTaskDelay(pdMS_TO_TICKS(20));
        for (int i=0;i<3;i++) {
            bool down = !gpio_get_level(keys[i]);
            if (down == held[i]) samples[i]=0;
            else if (++samples[i] == 3) {
                held[i]=down;
                samples[i]=0;
                if (down) {
                    press(&state,i,count);
                    draw();
                }
            }
        }
    }
}
