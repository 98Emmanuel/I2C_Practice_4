/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2025 STMicroelectronics.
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

TIM_HandleTypeDef htim6;

UART_HandleTypeDef huart2;

/* USER CODE BEGIN PV */

#define 			ADDR		0X3F
#define 			CTRL		0X04
#define 			WHOAMI		0X01
#define 			STATUS		0X05
#define 			TEMPL_OUT	0X06
#define 			TEMPH_OUT	0X07

typedef enum{
		MODE_LOW_ODR,
		MODE_ONE_SHOT_MODE,
		MODE_25HZ,
		MODE_50HZ,
		MODE_100HZ,
		MODE_200HZ} STTS22H_Mode;


typedef enum {
	STTS22H_OK,
	STTS22H_ERROR
}STTS22H_Status;

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_USART2_UART_Init(void);
static void MX_I2C1_Init(void);
static void MX_TIM6_Init(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

void I2C_Scan(){
	for(uint8_t addr = 1; addr < 127 ; addr ++){
		if(HAL_I2C_IsDeviceReady(&hi2c1, addr << 1, 1, HAL_MAX_DELAY) == HAL_OK){
			char msg[64];

			int len = snprintf(msg, sizeof(msg), "The address of the sensing device is : 0x%02X\n\r", addr);

			HAL_UART_Transmit(&huart2, (uint8_t *)msg, len, HAL_MAX_DELAY);
		}


	}
}

uint8_t I2C_ReadRegister(uint8_t addr, uint8_t reg ){

	uint8_t data;

	if(HAL_I2C_Mem_Read(&hi2c1, addr << 1, reg , I2C_MEMADD_SIZE_8BIT, &data, 1, HAL_MAX_DELAY) == HAL_OK){
		char msg1[64];

	int len1 = snprintf(msg1, sizeof(msg1), "The register default value is: 0x%02X\n\r", data);

	HAL_UART_Transmit(&huart2, (uint8_t *)msg1, len1, HAL_MAX_DELAY);
	}

	return data;
}

void WriteRegister(uint8_t addr, uint8_t reg, uint8_t value){

	if(HAL_I2C_Mem_Write(&hi2c1, addr << 1, reg, I2C_MEMADD_SIZE_8BIT, &value, 1, HAL_MAX_DELAY) == HAL_OK){

		char msg2[64];

		int len2 = snprintf (msg2, sizeof(msg2), "The register value is 0x%02X", value);

		HAL_UART_Transmit(&huart2, (uint8_t *)msg2, len2, HAL_MAX_DELAY);
	}
}

void BusyWait(){
	while(I2C_ReadRegister(ADDR, STATUS) & 0X01){
//		Busy wait
	}
}

int16_t I2C_ReadTemperature(){

	uint8_t temp_l = I2C_ReadRegister(ADDR, TEMPL_OUT);
	uint8_t temp_h = I2C_ReadRegister(ADDR, TEMPH_OUT);

	return (int16_t)(temp_h << 8 | temp_l);
}


uint8_t I2C_SetMode(STTS22H_Mode mode){
//	Always recall,that every time before you change the mode of the i2c device, that you ,must
//	change put the free run mode and the low_odr modes to low

	uint8_t reg_ctrl = 0;

	HAL_I2C_Mem_Read(&hi2c1, ADDR << 1, CTRL, I2C_MEMADD_SIZE_8BIT, &reg_ctrl, 1, HAL_MAX_DELAY);

	reg_ctrl &=~ (1 << 2);
	reg_ctrl &=~ (1 << 7);

	if (mode == MODE_LOW_ODR ){
		reg_ctrl |= (1 << 7);
	}
	else {
		reg_ctrl &=~ (1 << 7);
	}

	if(mode == MODE_ONE_SHOT_MODE){
		reg_ctrl |= (1 << 0);
	}

	else {
		reg_ctrl &=~ (1 << 0);
	}

	if(mode == MODE_25HZ || mode == MODE_50HZ || mode == MODE_100HZ || mode == MODE_200HZ){
		reg_ctrl |= (1 << 2);

		switch(mode){

		case MODE_25HZ:
		reg_ctrl &=~ (3 << 4);
		break;

		case MODE_50HZ:
		reg_ctrl &=~ (3 << 4);
		reg_ctrl |= (1 << 4);
		break;

		case MODE_100HZ:
		reg_ctrl &=~ (3 << 4);
		reg_ctrl |= (2 << 4);
		break;

		case MODE_200HZ:
		reg_ctrl &=~ (3 << 4);
		reg_ctrl |= (3 << 4);
		break;

		default:
//			return STTS22H_ERROR;
			printf("Enter the correct operating mode\n\r");

		}
	}

	char msg5[64];

	int len5 = snprintf(msg5, sizeof(msg5), "Value in control register is : 0x%02X", reg_ctrl);

	HAL_UART_Transmit(&huart2, (uint8_t *)msg5, len5, HAL_MAX_DELAY);


return reg_ctrl;



}

float STTS22H_ConvertedTemperature(){
	int16_t raw = I2C_ReadTemperature();
	return raw / 100.0f;
}

void I2C_LOW_ODR(STTS22H_Mode mode){
	uint8_t low_odr = I2C_SetMode(mode);

	HAL_I2C_Mem_Write(&hi2c1, ADDR << 1, CTRL, I2C_MEMADD_SIZE_8BIT, &low_odr, 1, HAL_MAX_DELAY);

	BusyWait();

	float temp = STTS22H_ConvertedTemperature();

	char txt[64];

	int wid = snprintf(txt, sizeof(txt), "The temperature(l) is : %.2f C", temp);

	HAL_UART_Transmit(&huart2, (uint8_t *)txt, wid, HAL_MAX_DELAY);


}

void I2C_Free_Run(STTS22H_Mode mode){

	uint8_t free_run = I2C_SetMode(mode);

	HAL_I2C_Mem_Write(&hi2c1, ADDR << 1, CTRL, I2C_MEMADD_SIZE_8BIT, &free_run, 1, HAL_MAX_DELAY);

	float temp = STTS22H_ConvertedTemperature();

	char msg6[64];

	int wid1 = snprintf(msg6, sizeof(msg6), "The temperature(f) is : %.2f C", temp);

	HAL_UART_Transmit(&huart2, (uint8_t *)msg6, wid1, HAL_MAX_DELAY);
}

void I2C_One_Shot(){
	uint8_t one_shot = I2C_SetMode(MODE_ONE_SHOT_MODE);

	HAL_I2C_Mem_Write(&hi2c1, ADDR << 1, CTRL, I2C_MEMADD_SIZE_8BIT, &one_shot, 1, HAL_MAX_DELAY);

	float temp = STTS22H_ConvertedTemperature();

	char msg7[64];

	int wid2 = snprintf(msg7, sizeof(msg7), "The temperature(o) is %0.2f C\n\r", temp);

	HAL_UART_Transmit(&huart2, (uint8_t *)msg7, wid2, HAL_MAX_DELAY);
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
  MX_USART2_UART_Init();
  MX_I2C1_Init();
  MX_TIM6_Init();
  /* USER CODE BEGIN 2 */

//  I2C_SetMode(MODE_LOW_ODR);

  HAL_TIM_Base_Start_IT(&htim6);


  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */

//	  I2C_LOW_ODR(MODE_LOW_ODR);

//	  I2C_Free_Run(MODE_25HZ);
//
//	  HAL_Delay(50);
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Configure the main internal regulator output voltage
  */
  if (HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE1) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL.PLLM = 1;
  RCC_OscInitStruct.PLL.PLLN = 10;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV7;
  RCC_OscInitStruct.PLL.PLLQ = RCC_PLLQ_DIV2;
  RCC_OscInitStruct.PLL.PLLR = RCC_PLLR_DIV2;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_4) != HAL_OK)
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
  hi2c1.Init.Timing = 0x10D19CE4;
  hi2c1.Init.OwnAddress1 = 0;
  hi2c1.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
  hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
  hi2c1.Init.OwnAddress2 = 0;
  hi2c1.Init.OwnAddress2Masks = I2C_OA2_NOMASK;
  hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
  hi2c1.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
  if (HAL_I2C_Init(&hi2c1) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Analogue filter
  */
  if (HAL_I2CEx_ConfigAnalogFilter(&hi2c1, I2C_ANALOGFILTER_ENABLE) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Digital filter
  */
  if (HAL_I2CEx_ConfigDigitalFilter(&hi2c1, 0) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN I2C1_Init 2 */

  /* USER CODE END I2C1_Init 2 */

}

/**
  * @brief TIM6 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM6_Init(void)
{

  /* USER CODE BEGIN TIM6_Init 0 */

  /* USER CODE END TIM6_Init 0 */

  TIM_MasterConfigTypeDef sMasterConfig = {0};

  /* USER CODE BEGIN TIM6_Init 1 */

  /* USER CODE END TIM6_Init 1 */
  htim6.Instance = TIM6;
  htim6.Init.Prescaler = 79;
  htim6.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim6.Init.Period = 999;
  htim6.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_Base_Init(&htim6) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim6, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM6_Init 2 */

  /* USER CODE END TIM6_Init 2 */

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
  huart2.Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;
  huart2.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;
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

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
  /* Prevent unused argument(s) compilation warning */
  UNUSED(htim);

  /* NOTE : This function should not be modified, when the callback is needed,
            the HAL_TIM_PeriodElapsedCallback could be implemented in the user file
   */

 if(htim->Instance == TIM6){
	 static uint16_t ms_counter = 0;

	 ms_counter ++;

	 if(ms_counter >= 500){
		 I2C_One_Shot();
		 ms_counter = 0;
	 }


 }
}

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

#ifdef  USE_FULL_ASSERT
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
