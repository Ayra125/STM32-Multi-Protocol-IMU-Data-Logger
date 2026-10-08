/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "ssd1306.h"
#include "w25q128.h"
#include "stm32f4xx_hal.h"
#include "mpu6050.h"
#include <string.h>
#include <stdio.h>

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
I2C_HandleTypeDef hi2c1;

SPI_HandleTypeDef hspi1;

UART_HandleTypeDef huart2;

/* USER CODE BEGIN PV */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_I2C1_Init(void);
static void MX_SPI1_Init(void);
static void MX_USART2_UART_Init(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */
/* Led set up*/


/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
static const char *HAL_StatusToString(HAL_StatusTypeDef status)
{
    switch (status)
    {
        case HAL_OK:
            return "HAL_OK";

        case HAL_ERROR:
            return "HAL_ERROR";

        case HAL_BUSY:
            return "HAL_BUSY";

        case HAL_TIMEOUT:
            return "HAL_TIMEOUT";

        default:
            return "HAL_UNKNOWN";
    }
}
static void UART_ReportStatus(const char *operation,
                              HAL_StatusTypeDef status)
{
    char message[96];

    snprintf(message,
             sizeof(message),
             "%s: %s\r\n",
             operation,
             HAL_StatusToString(status));

    HAL_UART_Transmit(&huart2,
                      (uint8_t *)message,
                      (uint16_t)strlen(message),
                      100);
}
/* Boot-time flash self-test. Uses sector 1 so the logger's sector 0 is untouched.
 * Erase, confirm every byte reads 0xFF (so a failed erase cannot pass on stale data),
 * write a 64-byte pattern, read it back, compare. */
#define FLASH_SELFTEST_ADDR 0x001000u
#define FLASH_SELFTEST_LEN  64u

static HAL_StatusTypeDef Flash_SelfTest(void)
{
    uint8_t pattern[FLASH_SELFTEST_LEN];
    uint8_t readback[FLASH_SELFTEST_LEN];
    char msg[80];
    HAL_StatusTypeDef status;

    for (uint32_t i = 0; i < FLASH_SELFTEST_LEN; i++) {
        pattern[i] = (uint8_t)(0xA5u ^ i);
    }

    status = W25Q128_EraseSector(&hspi1, FLASH_SELFTEST_ADDR);
    if (status != HAL_OK) { UART_ReportStatus("Self-test erase", status); return status; }

    status = W25Q128_Read(&hspi1, FLASH_SELFTEST_ADDR, readback, FLASH_SELFTEST_LEN);
    if (status != HAL_OK) { UART_ReportStatus("Self-test read after erase", status); return status; }
    for (uint32_t i = 0; i < FLASH_SELFTEST_LEN; i++) {
        if (readback[i] != 0xFF) {
            snprintf(msg, sizeof(msg), "Self-test: byte %lu not erased (0x%02X)\r\n",
                     (unsigned long)i, readback[i]);
            HAL_UART_Transmit(&huart2, (uint8_t *)msg, (uint16_t)strlen(msg), 100);
            return HAL_ERROR;
        }
    }

    status = W25Q128_Write(&hspi1, FLASH_SELFTEST_ADDR, pattern, FLASH_SELFTEST_LEN);
    if (status != HAL_OK) { UART_ReportStatus("Self-test write", status); return status; }

    status = W25Q128_Read(&hspi1, FLASH_SELFTEST_ADDR, readback, FLASH_SELFTEST_LEN);
    if (status != HAL_OK) { UART_ReportStatus("Self-test readback", status); return status; }
    for (uint32_t i = 0; i < FLASH_SELFTEST_LEN; i++) {
        if (readback[i] != pattern[i]) {
            snprintf(msg, sizeof(msg), "Self-test: byte %lu wrote 0x%02X read 0x%02X\r\n",
                     (unsigned long)i, pattern[i], readback[i]);
            HAL_UART_Transmit(&huart2, (uint8_t *)msg, (uint16_t)strlen(msg), 100);
            return HAL_ERROR;
        }
    }

    {
        static const char ok[] = "Flash self-test OK: erased to 0xFF, wrote 64 bytes, readback matched\r\n";
        HAL_UART_Transmit(&huart2, (uint8_t *)ok, (uint16_t)(sizeof(ok) - 1u), 100);
    }
    return HAL_OK;
}
/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_I2C1_Init();
  MX_SPI1_Init();
  MX_USART2_UART_Init();
  /* USER CODE BEGIN 2 */
uint8_t init_ok = 1;
HAL_StatusTypeDef mpu_init_status = MPU6050_Init(&hi2c1);
if (mpu_init_status != HAL_OK)
{
    UART_ReportStatus("MPU6050 Init", mpu_init_status);
    init_ok = 0;
}
HAL_StatusTypeDef w25q128_init_status = W25Q128_Init(&hspi1);
if (w25q128_init_status != HAL_OK)
{
    UART_ReportStatus("W25Q128 Init", w25q128_init_status);
    init_ok = 0;
}
HAL_StatusTypeDef ssd1306_init_status = SSD1306_Init(&hi2c1);
if (ssd1306_init_status != HAL_OK)
{
    UART_ReportStatus("SSD1306 Init", ssd1306_init_status);
    init_ok = 0;
}
HAL_StatusTypeDef initial_erase_status = W25Q128_EraseSector(&hspi1, 0x000000);
if (initial_erase_status != HAL_OK)
{
    UART_ReportStatus("Initial Flash Erase", initial_erase_status);
    init_ok = 0;
}
if (Flash_SelfTest() != HAL_OK)
{
    init_ok = 0;
}
if (init_ok)
{
    HAL_UART_Transmit(&huart2, (uint8_t*)"All peripherals initialized\r\n", strlen("All peripherals initialized\r\n"), 100);
}
  /* USER CODE END 2 */
 
  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  int16_t gx, gy, gz, x, y, z;
  char bufferA[60];
  char bufferG[60];
  uint32_t nextWriteLog=0;
  while (1)
  {
    if(nextWriteLog>=4096){
      HAL_StatusTypeDef EraseSectorA = W25Q128_EraseSector(&hspi1, 0x000000);
      if(EraseSectorA != HAL_OK) UART_ReportStatus("Flash Erase", EraseSectorA);
      if(EraseSectorA == HAL_OK)nextWriteLog = 0;
    }
    HAL_StatusTypeDef accelStatus = MPU6050_ReadAccel(&hi2c1, &x, &y, &z);
    HAL_StatusTypeDef gyroStatus = MPU6050_ReadGYRO(&hi2c1,&gx, &gy, &gz);
    HAL_StatusTypeDef clear = SSD1306_Clear(&hi2c1);
if (accelStatus == HAL_OK && clear == HAL_OK) {
    snprintf(bufferA,sizeof(bufferA),"MPU6050 Read Accel: Ax:%d Ay:%d, Az:%d",x,y,z);
    HAL_StatusTypeDef SetCursorA = SSD1306_SetCursor(&hi2c1,0,0);
    HAL_StatusTypeDef WriteStringA = SSD1306_WriteString(&hi2c1,bufferA);
    if(SetCursorA == HAL_OK && WriteStringA == HAL_OK){
      HAL_UART_Transmit(&huart2,(uint8_t*)bufferA,strlen(bufferA),100);
      HAL_UART_Transmit(&huart2,(uint8_t*)"\r\n",2,100);
    }
  if(SetCursorA != HAL_OK) UART_ReportStatus("OLED Accel Set Cursor", SetCursorA);
  if(WriteStringA != HAL_OK) UART_ReportStatus("OLED Accel Write", WriteStringA);
} 
if (gyroStatus == HAL_OK && clear == HAL_OK) {
    snprintf(bufferG,sizeof(bufferG),"MPU6050 Read Gyro: Gx:%d Gy:%d, Gz:%d",gx,gy,gz);
     HAL_StatusTypeDef SetCursorG =  SSD1306_SetCursor(&hi2c1,1,0);
     HAL_StatusTypeDef WriteStringG = SSD1306_WriteString(&hi2c1,bufferG);
     if(SetCursorG == HAL_OK && WriteStringG == HAL_OK){
      HAL_UART_Transmit(&huart2,(uint8_t*)bufferG,strlen(bufferG),100);
      HAL_UART_Transmit(&huart2,(uint8_t*)"\r\n",2,100);
     }
  if(SetCursorG != HAL_OK) UART_ReportStatus("OLED Gyro Set Cursor", SetCursorG);
  if(WriteStringG != HAL_OK) UART_ReportStatus("OLED Gyro Write", WriteStringG);
}
  if(accelStatus != HAL_OK) UART_ReportStatus("MPU6050 Read Accel", accelStatus);
  if(gyroStatus != HAL_OK) UART_ReportStatus("MPU6050 Read Gyro", gyroStatus);
  if (clear != HAL_OK) UART_ReportStatus("OLED Clear", clear);
   if(accelStatus == HAL_OK && gyroStatus == HAL_OK){
    int16_t record[6];
    record[0]=x;
    record[1]=y;
    record[2]=z;
    record[3]=gx;
    record[4]=gy;
    record[5]=gz;
     HAL_StatusTypeDef W25Q128_WriteS =  W25Q128_Write(&hspi1,nextWriteLog,(uint8_t*)record,12);
    if(W25Q128_WriteS != HAL_OK) UART_ReportStatus("W25Q128 Write", W25Q128_WriteS);
    else if(W25Q128_WriteS == HAL_OK) nextWriteLog += 16;
   } 
   HAL_Delay(100);
  }
 
  /* USER CODE END 3 */
}

 /*
  * @brief System Clock Configuration
  * @retval None
*/
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Configure the main internal regulator output voltage
  */
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE3);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSI;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_1) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief I2C1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_I2C1_Init(void)
{

  /* USER CODE BEGIN I2C1_Init 0 */

  /* USER CODE END I2C1_Init 0 */

  /* USER CODE BEGIN I2C1_Init 1 */

  /* USER CODE END I2C1_Init 1 */
  hi2c1.Instance = I2C1;
  hi2c1.Init.ClockSpeed = 100000;
  hi2c1.Init.DutyCycle = I2C_DUTYCYCLE_2;
  hi2c1.Init.OwnAddress1 = 0;
  hi2c1.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
  hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
  hi2c1.Init.OwnAddress2 = 0;
  hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
  hi2c1.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
  if (HAL_I2C_Init(&hi2c1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN I2C1_Init 2 */

  /* USER CODE END I2C1_Init 2 */

}

/**
  * @brief SPI1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_SPI1_Init(void)
{

  /* USER CODE BEGIN SPI1_Init 0 */

  /* USER CODE END SPI1_Init 0 */

  /* USER CODE BEGIN SPI1_Init 1 */

  /* USER CODE END SPI1_Init 1 */
  /* SPI1 parameter configuration*/
  hspi1.Instance = SPI1;
  hspi1.Init.Mode = SPI_MODE_MASTER;
  hspi1.Init.Direction = SPI_DIRECTION_2LINES;
  hspi1.Init.DataSize = SPI_DATASIZE_8BIT;
  hspi1.Init.CLKPolarity = SPI_POLARITY_LOW;
  hspi1.Init.CLKPhase = SPI_PHASE_1EDGE;
  hspi1.Init.NSS = SPI_NSS_SOFT;
  hspi1.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_2;
  hspi1.Init.FirstBit = SPI_FIRSTBIT_MSB;
  hspi1.Init.TIMode = SPI_TIMODE_DISABLE;
  hspi1.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;
  hspi1.Init.CRCPolynomial = 10;
  if (HAL_SPI_Init(&hspi1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN SPI1_Init 2 */

  /* USER CODE END SPI1_Init 2 */

}

/**
  * @brief USART2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART2_UART_Init(void)
{

  /* USER CODE BEGIN USART2_Init 0 */

  /* USER CODE END USART2_Init 0 */

  /* USER CODE BEGIN USART2_Init 1 */

  /* USER CODE END USART2_Init 1 */
  huart2.Instance = USART2;
  huart2.Init.BaudRate = 115200;
  huart2.Init.WordLength = UART_WORDLENGTH_8B;
  huart2.Init.StopBits = UART_STOPBITS_1;
  huart2.Init.Parity = UART_PARITY_NONE;
  huart2.Init.Mode = UART_MODE_TX_RX;
  huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart2.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart2) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART2_Init 2 */

  /* USER CODE END USART2_Init 2 */

}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  /* USER CODE BEGIN MX_GPIO_Init_1 */

  /* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /* USER CODE BEGIN MX_GPIO_Init_2 */
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  GPIO_InitStruct.Pin = SPI1_CS_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(SPI1_CS_GPIO_Port, &GPIO_InitStruct);
  HAL_GPIO_WritePin(SPI1_CS_GPIO_Port, SPI1_CS_Pin, GPIO_PIN_SET);
  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
