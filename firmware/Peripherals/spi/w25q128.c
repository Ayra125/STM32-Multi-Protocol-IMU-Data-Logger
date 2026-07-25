#include "w25q128.h"
#define MAX_ATTEMPTS 2
HAL_StatusTypeDef W25Q128_Init(SPI_HandleTypeDef *hspi){
    HAL_StatusTypeDef status = HAL_ERROR;
    uint8_t cmd = W25Q128_REL_POWER_DOWN;
    for(uint8_t attempt = 0; attempt < MAX_ATTEMPTS; attempt++){
        HAL_GPIO_WritePin(SPI1_CS_GPIO_Port, SPI1_CS_Pin, GPIO_PIN_RESET);
         status= HAL_SPI_Transmit(hspi, &cmd, 1, 500);
        HAL_GPIO_WritePin(SPI1_CS_GPIO_Port, SPI1_CS_Pin, GPIO_PIN_SET);
        if (status == HAL_OK)
    {
        break;
    }

     if (status != HAL_BUSY)
        {
        return status;
    }

        HAL_Delay(1);
    }
    if (status != HAL_OK)
{
    return status;
}

    HAL_Delay(1);

    cmd = W25Q128_JEDEC_ID;
    uint8_t id[3] = {0};
    status = HAL_ERROR;

    for(uint8_t attempt = 0; attempt < MAX_ATTEMPTS; attempt++){
        HAL_GPIO_WritePin(SPI1_CS_GPIO_Port, SPI1_CS_Pin, GPIO_PIN_RESET);

        status = HAL_SPI_Transmit(hspi, &cmd, 1, 500);
        if(status == HAL_OK){
            status = HAL_SPI_Receive(hspi, id, sizeof(id), 500);
        }

        HAL_GPIO_WritePin(SPI1_CS_GPIO_Port, SPI1_CS_Pin, GPIO_PIN_SET);

        if(status == HAL_OK){
            break;
        }

        if(status != HAL_BUSY){
            return status;
        }

        HAL_Delay(1);
    }

    if(status != HAL_OK){
        return status;
    }

    if(id[0] != W25Q128_MFR_ID || id[1] !=W25Q128_MEM_TYPE_ID  || id[2]!=W25Q128_CAPACITY_ID)
        return HAL_ERROR;

    return HAL_OK;
}

HAL_StatusTypeDef W25Q128_Write(SPI_HandleTypeDef *hspi,uint32_t address,uint8_t *data,uint16_t size){

    if(size > 256 || (address % 256) + size > 256) return HAL_ERROR;
    HAL_StatusTypeDef status = W25Q128_WaitBusy(hspi);
    if(status != HAL_OK) return status;

    uint8_t cmd = W25Q128_WRITE_ENB;
    HAL_GPIO_WritePin(SPI1_CS_GPIO_Port, SPI1_CS_Pin, GPIO_PIN_RESET);
    status = HAL_SPI_Transmit(hspi, &cmd, 1, 500);
    HAL_GPIO_WritePin(SPI1_CS_GPIO_Port, SPI1_CS_Pin, GPIO_PIN_SET);
    if(status != HAL_OK) return status;

    uint8_t meta[4]={
        W25Q128_PAGE_PROGRAM,
        (address >> 16) & 0xFF,
        (address >> 8) & 0xFF,
        address & 0xFF,
    };
    HAL_GPIO_WritePin(SPI1_CS_GPIO_Port, SPI1_CS_Pin, GPIO_PIN_RESET);
    status = HAL_SPI_Transmit(hspi, meta, 4, 500);
    if(status == HAL_OK){
        status = HAL_SPI_Transmit(hspi, data, size, 500);
    }
    HAL_GPIO_WritePin(SPI1_CS_GPIO_Port, SPI1_CS_Pin, GPIO_PIN_SET);
    if(status != HAL_OK) return status;

    return W25Q128_WaitBusy(hspi);
}

HAL_StatusTypeDef W25Q128_Read(SPI_HandleTypeDef *hspi, uint32_t address, uint8_t *data, uint16_t size){
    HAL_StatusTypeDef status = W25Q128_WaitBusy(hspi);
    if(status != HAL_OK) return status;

    uint8_t meta[4]={
        W25Q128_READ_DATA,
        (address >> 16) & 0xFF,
        (address >> 8) & 0xFF,
        address & 0xFF,
    };
    HAL_GPIO_WritePin(SPI1_CS_GPIO_Port, SPI1_CS_Pin, GPIO_PIN_RESET);
    status = HAL_SPI_Transmit(hspi, meta, 4, 500);
    if(status == HAL_OK){
        status = HAL_SPI_Receive(hspi, data, size, 500);
    }
    HAL_GPIO_WritePin(SPI1_CS_GPIO_Port, SPI1_CS_Pin, GPIO_PIN_SET);

    return status;
}

HAL_StatusTypeDef W25Q128_EraseSector(SPI_HandleTypeDef *hspi, uint32_t address){
    HAL_StatusTypeDef status = W25Q128_WaitBusy(hspi);
    if(status != HAL_OK) return status;

    // Transaction 1 - Write Enable
    uint8_t cmd = W25Q128_WRITE_ENB;
    HAL_GPIO_WritePin(SPI1_CS_GPIO_Port, SPI1_CS_Pin, GPIO_PIN_RESET);
    status = HAL_SPI_Transmit(hspi, &cmd, 1, 500);
    HAL_GPIO_WritePin(SPI1_CS_GPIO_Port, SPI1_CS_Pin, GPIO_PIN_SET);
    if(status != HAL_OK) return status;

    // Transaction 2 - Sector Erase + address
    uint8_t erase[4] = {
        W25Q128_SECTOR_ERASE,
        (address >> 16) & 0xFF,
        (address >> 8) & 0xFF,
        address & 0xFF
    };
    HAL_GPIO_WritePin(SPI1_CS_GPIO_Port, SPI1_CS_Pin, GPIO_PIN_RESET);
    status = HAL_SPI_Transmit(hspi, erase, 4, 500);
    HAL_GPIO_WritePin(SPI1_CS_GPIO_Port, SPI1_CS_Pin, GPIO_PIN_SET);
    if(status != HAL_OK) return status;

    // Wait until done
    return W25Q128_WaitBusy(hspi);
}
HAL_StatusTypeDef W25Q128_WaitBusy(SPI_HandleTypeDef *hspi){
    uint32_t start = HAL_GetTick();
    while(1){
        uint8_t cmd = W25Q128_READ_STAT_REG_1;
        uint8_t buffer = 0x01;
        HAL_StatusTypeDef status;

        HAL_GPIO_WritePin(SPI1_CS_GPIO_Port, SPI1_CS_Pin, GPIO_PIN_RESET);
        status = HAL_SPI_Transmit(hspi, &cmd, 1, 500);
        if(status == HAL_OK){
            status = HAL_SPI_Receive(hspi, &buffer, 1, 500);
        }
        HAL_GPIO_WritePin(SPI1_CS_GPIO_Port, SPI1_CS_Pin, GPIO_PIN_SET);

        if(status != HAL_OK) return status;
        if((buffer & 0x01) == 0) return HAL_OK;
        if((HAL_GetTick() - start) > 3000) return HAL_TIMEOUT;
    }
}
