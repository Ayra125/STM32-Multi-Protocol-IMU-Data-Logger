#include <stdio.h>
#include <string.h>
#include "w25q128.h"

#define SEQ_CAPACITY 32

GPIO_TypeDef mock_gpioa;
GPIO_TypeDef mock_gpiob;

static HAL_StatusTypeDef tx_status[SEQ_CAPACITY];
static HAL_StatusTypeDef rx_status[SEQ_CAPACITY];
static uint8_t rx_value[SEQ_CAPACITY];
static uint8_t rx_bytes[SEQ_CAPACITY][3];
static uint8_t rx_bytes_length[SEQ_CAPACITY];
static unsigned tx_calls;
static unsigned rx_calls;
static unsigned cs_low_calls;
static unsigned cs_high_calls;
static unsigned delay_calls;
static GPIO_PinState cs_state;
static uint32_t tick;
static int failed;

static void reset_mock(void)
{
    for (unsigned i = 0; i < SEQ_CAPACITY; i++) {
        tx_status[i] = HAL_OK;
        rx_status[i] = HAL_OK;
        rx_value[i] = 0;
        rx_bytes_length[i] = 0;
        memset(rx_bytes[i], 0, sizeof(rx_bytes[i]));
    }

    tx_calls = 0;
    rx_calls = 0;
    cs_low_calls = 0;
    cs_high_calls = 0;
    delay_calls = 0;
    cs_state = GPIO_PIN_SET;
    tick = 0;
}

static void set_jedec_response(unsigned call)
{
    rx_bytes_length[call] = 3;
    rx_bytes[call][0] = W25Q128_MFR_ID;
    rx_bytes[call][1] = W25Q128_MEM_TYPE_ID;
    rx_bytes[call][2] = W25Q128_CAPACITY_ID;
}

static void expect_value(const char *test, const char *field, int actual, int expected)
{
    if (actual != expected) {
        printf("FAIL %-32s %-14s got %d, expected %d\n",
               test, field, actual, expected);
        failed++;
    }
}

static void expect_cs_released(const char *test)
{
    expect_value(test, "CS final", cs_state, GPIO_PIN_SET);
    expect_value(test, "CS low/high", cs_low_calls, cs_high_calls);
}

HAL_StatusTypeDef HAL_SPI_Transmit(
    SPI_HandleTypeDef *hspi,
    const uint8_t *data,
    uint16_t size,
    uint32_t timeout)
{
    (void)hspi;
    (void)data;
    (void)size;
    (void)timeout;
    return tx_status[tx_calls++];
}

HAL_StatusTypeDef HAL_SPI_Receive(
    SPI_HandleTypeDef *hspi,
    uint8_t *data,
    uint16_t size,
    uint32_t timeout)
{
    (void)hspi;
    (void)timeout;

    unsigned call = rx_calls++;
    HAL_StatusTypeDef status = rx_status[call];

    if (status == HAL_OK && size > 0) {
        if (rx_bytes_length[call] > 0) {
            uint16_t copy_size = size;
            if (copy_size > rx_bytes_length[call]) {
                copy_size = rx_bytes_length[call];
            }
            memcpy(data, rx_bytes[call], copy_size);
        } else {
            memset(data, rx_value[call], size);
        }
    }

    return status;
}

void HAL_GPIO_WritePin(
    GPIO_TypeDef *port,
    uint16_t pin,
    GPIO_PinState state)
{
    (void)port;
    (void)pin;
    cs_state = state;

    if (state == GPIO_PIN_RESET) {
        cs_low_calls++;
    } else {
        cs_high_calls++;
    }
}

void HAL_Delay(uint32_t delay)
{
    delay_calls++;
    tick += delay;
}

uint32_t HAL_GetTick(void)
{
    return tick++;
}

static void test_init_success(void)
{
    const char *name = "Init: success";
    SPI_HandleTypeDef spi = {0};
    reset_mock();
    set_jedec_response(0);

    HAL_StatusTypeDef result = W25Q128_Init(&spi);

    expect_value(name, "result", result, HAL_OK);
    expect_value(name, "TX calls", tx_calls, 2);
    expect_value(name, "RX calls", rx_calls, 1);
    expect_value(name, "delays", delay_calls, 1);
    expect_cs_released(name);
}

static void test_init_release_busy_retry(void)
{
    const char *name = "Init: release BUSY then OK";
    SPI_HandleTypeDef spi = {0};
    reset_mock();
    tx_status[0] = HAL_BUSY;
    set_jedec_response(0);

    HAL_StatusTypeDef result = W25Q128_Init(&spi);

    expect_value(name, "result", result, HAL_OK);
    expect_value(name, "TX calls", tx_calls, 3);
    expect_value(name, "delays", delay_calls, 2);
    expect_cs_released(name);
}

static void test_init_release_busy_exhausted(void)
{
    const char *name = "Init: release BUSY exhausted";
    SPI_HandleTypeDef spi = {0};
    reset_mock();
    tx_status[0] = HAL_BUSY;
    tx_status[1] = HAL_BUSY;

    HAL_StatusTypeDef result = W25Q128_Init(&spi);

    expect_value(name, "result", result, HAL_BUSY);
    expect_value(name, "TX calls", tx_calls, 2);
    expect_value(name, "delays", delay_calls, 2);
    expect_cs_released(name);
}

static void test_init_receive_timeout(void)
{
    const char *name = "Init: JEDEC RX TIMEOUT";
    SPI_HandleTypeDef spi = {0};
    reset_mock();
    rx_status[0] = HAL_TIMEOUT;

    HAL_StatusTypeDef result = W25Q128_Init(&spi);

    expect_value(name, "result", result, HAL_TIMEOUT);
    expect_value(name, "TX calls", tx_calls, 2);
    expect_value(name, "RX calls", rx_calls, 1);
    expect_cs_released(name);
}

static void test_init_receive_busy_retry(void)
{
    const char *name = "Init: JEDEC RX BUSY then OK";
    SPI_HandleTypeDef spi = {0};
    reset_mock();
    rx_status[0] = HAL_BUSY;
    set_jedec_response(1);

    HAL_StatusTypeDef result = W25Q128_Init(&spi);

    expect_value(name, "result", result, HAL_OK);
    expect_value(name, "TX calls", tx_calls, 3);
    expect_value(name, "RX calls", rx_calls, 2);
    expect_value(name, "delays", delay_calls, 2);
    expect_cs_released(name);
}

static void test_init_wrong_id(void)
{
    const char *name = "Init: wrong manufacturer ID";
    SPI_HandleTypeDef spi = {0};
    reset_mock();
    set_jedec_response(0);
    rx_bytes[0][0] = 0x00;

    HAL_StatusTypeDef result = W25Q128_Init(&spi);

    expect_value(name, "result", result, HAL_ERROR);
    expect_cs_released(name);
}

static void test_init_wrong_memory_type(void)
{
    const char *name = "Init: wrong memory type";
    SPI_HandleTypeDef spi = {0};
    reset_mock();
    set_jedec_response(0);
    rx_bytes[0][1] = 0x00;

    HAL_StatusTypeDef result = W25Q128_Init(&spi);

    expect_value(name, "result", result, HAL_ERROR);
    expect_cs_released(name);
}

static void test_init_wrong_capacity(void)
{
    const char *name = "Init: wrong capacity";
    SPI_HandleTypeDef spi = {0};
    reset_mock();
    set_jedec_response(0);
    rx_bytes[0][2] = 0x00;

    HAL_StatusTypeDef result = W25Q128_Init(&spi);

    expect_value(name, "result", result, HAL_ERROR);
    expect_cs_released(name);
}

static void test_write_propagates_timeout(void)
{
    const char *name = "Write: WRITE_EN timeout";
    SPI_HandleTypeDef spi = {0};
    uint8_t byte = 0x55;
    reset_mock();
    rx_value[0] = 0;
    tx_status[1] = HAL_TIMEOUT;

    HAL_StatusTypeDef result = W25Q128_Write(&spi, 0, &byte, 1);

    expect_value(name, "result", result, HAL_TIMEOUT);
    expect_value(name, "TX calls", tx_calls, 2);
    expect_cs_released(name);
}

static void test_write_skips_data_after_meta_failure(void)
{
    const char *name = "Write: metadata failure";
    SPI_HandleTypeDef spi = {0};
    uint8_t byte = 0x55;
    reset_mock();
    rx_value[0] = 0;
    tx_status[2] = HAL_ERROR;

    HAL_StatusTypeDef result = W25Q128_Write(&spi, 0, &byte, 1);

    expect_value(name, "result", result, HAL_ERROR);
    expect_value(name, "TX calls", tx_calls, 3);
    expect_cs_released(name);
}

static void test_read_preserves_timeout(void)
{
    const char *name = "Read: preserve timeout";
    SPI_HandleTypeDef spi = {0};
    uint8_t byte = 0;
    reset_mock();
    rx_value[0] = 0;
    tx_status[1] = HAL_TIMEOUT;

    HAL_StatusTypeDef result = W25Q128_Read(&spi, 0, &byte, 1);

    expect_value(name, "result", result, HAL_TIMEOUT);
    expect_cs_released(name);
}

static void test_erase_propagates_write_enable_error(void)
{
    const char *name = "Erase: WRITE_EN error";
    SPI_HandleTypeDef spi = {0};
    reset_mock();
    rx_value[0] = 0;
    tx_status[1] = HAL_ERROR;

    HAL_StatusTypeDef result = W25Q128_EraseSector(&spi, 0);

    expect_value(name, "result", result, HAL_ERROR);
    expect_value(name, "TX calls", tx_calls, 2);
    expect_cs_released(name);
}

static void test_wait_busy_propagates_receive_error(void)
{
    const char *name = "WaitBusy: RX error";
    SPI_HandleTypeDef spi = {0};
    reset_mock();
    rx_status[0] = HAL_ERROR;

    HAL_StatusTypeDef result = W25Q128_WaitBusy(&spi);

    expect_value(name, "result", result, HAL_ERROR);
    expect_value(name, "TX calls", tx_calls, 1);
    expect_value(name, "RX calls", rx_calls, 1);
    expect_cs_released(name);
}

static void test_write_success(void)
{
    const char *name = "Write: success";
    SPI_HandleTypeDef spi = {0};
    uint8_t byte = 0x55;
    reset_mock();
    rx_value[0] = 0;
    rx_value[1] = 0;

    HAL_StatusTypeDef result = W25Q128_Write(&spi, 0, &byte, 1);

    expect_value(name, "result", result, HAL_OK);
    expect_value(name, "TX calls", tx_calls, 5);
    expect_value(name, "RX calls", rx_calls, 2);
    expect_cs_released(name);
}

static void test_read_success(void)
{
    const char *name = "Read: success";
    SPI_HandleTypeDef spi = {0};
    uint8_t byte = 0;
    reset_mock();
    rx_value[0] = 0;
    rx_value[1] = 0x5A;

    HAL_StatusTypeDef result = W25Q128_Read(&spi, 0, &byte, 1);

    expect_value(name, "result", result, HAL_OK);
    expect_value(name, "data", byte, 0x5A);
    expect_cs_released(name);
}

static void test_erase_success(void)
{
    const char *name = "Erase: success";
    SPI_HandleTypeDef spi = {0};
    reset_mock();
    rx_value[0] = 0;
    rx_value[1] = 0;

    HAL_StatusTypeDef result = W25Q128_EraseSector(&spi, 0);

    expect_value(name, "result", result, HAL_OK);
    expect_value(name, "TX calls", tx_calls, 4);
    expect_value(name, "RX calls", rx_calls, 2);
    expect_cs_released(name);
}

int main(void)
{
    test_init_success();
    test_init_release_busy_retry();
    test_init_release_busy_exhausted();
    test_init_receive_timeout();
    test_init_receive_busy_retry();
    test_init_wrong_id();
    test_init_wrong_memory_type();
    test_init_wrong_capacity();
    test_write_propagates_timeout();
    test_write_skips_data_after_meta_failure();
    test_read_preserves_timeout();
    test_erase_propagates_write_enable_error();
    test_wait_busy_propagates_receive_error();
    test_write_success();
    test_read_success();
    test_erase_success();

    if (failed == 0) {
        printf("PASS all behavioral assertions\n");
        return 0;
    }

    printf("FAIL %d behavioral assertion(s)\n", failed);
    return 1;
}
