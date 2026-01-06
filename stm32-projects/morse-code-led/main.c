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
/* USER CODE BEGIN PV */
/* USER CODE END PV */
/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
/* USER CODE BEGIN PFP */
/* USER CODE END PFP */
/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
/* USER CODE BEGIN 0 */
#define UNIT_MS 200  // one Morse time unit in milliseconds (tune if needed)
static const char MESSAGE[] = "MARIAMLOMISHVILI1234567";
// Morse code table for A–Z
static const char *morse_letters[26] = {
   ".-",    "-...",  "-.-.",  "-..",   ".",     "..-.",  "--.",
   "....",  "..",    ".---",  "-.-",   ".-..",  "--",    "-.",
   "---",   ".--.",  "--.-",  ".-.",   "...",   "-",     "..-",
   "...-",  ".--",   "-..-",  "-.--",  "--.."
};
// Morse code table for 0–9
static const char *morse_digits[10] = {
   "-----",  ".----",  "..---",  "...--",  "....-",
   ".....",  "-....",  "--...",  "---..",  "----."
};
static void led_on(void)
{
   HAL_GPIO_WritePin(GPIOC, LD4_Pin, GPIO_PIN_SET);   // LD4 on PC8
}
static void led_off(void)
{
   HAL_GPIO_WritePin(GPIOC, LD4_Pin, GPIO_PIN_RESET);
}
static void delay_units(uint32_t units)
{
   while (units--) {
       HAL_Delay(UNIT_MS);
   }
}
static void dot(void)
{
   led_on();
   delay_units(1);
   led_off();
}
static void dash(void)
{
   led_on();
   delay_units(3);
   led_off();
}
// space between elements (dot/dash) inside same letter: 1 unit off
static void element_space(void)
{
   delay_units(1);
}
// space between letters: 3 units off
static void letter_space(void)
{
   delay_units(3);
}
// space between repeats of the whole word: 7 units off
static void word_space(void)
{
   delay_units(7);
}
// lookup Morse code for a character; returns NULL if not supported
static const char *get_morse_code(char c)
{
   if (c >= 'A' && c <= 'Z') {
       return morse_letters[c - 'A'];
   } else if (c >= 'a' && c <= 'z') {
       return morse_letters[c - 'a'];
   } else if (c >= '0' && c <= '9') {
       return morse_digits[c - '0'];
   } else {
       return NULL;
   }
}
// send one letter (just its dots/dashes and element spacing)
static void send_letter(char c)
{
   const char *code = get_morse_code(c);
   if (code == NULL) {
       return; // ignore unsupported characters
   }
   int i = 0;
   while (code[i] != '\0') {
       if (code[i] == '.') {
           dot();
       } else if (code[i] == '-') {
           dash();
       }
       i++;
       if (code[i] != '\0') {
           element_space(); // gap between elements of same letter
       }
   }
}
// send whole string as one "word" (letter spacing handled here)
static void send_string_morse(const char *s)
{
   int len = 0;
   while (s[len] != '\0') {
       len++;
   }
   for (int i = 0; i < len; i++) {
       send_letter(s[i]);
       if (i != len - 1) {
           letter_space(); // gap between letters
       }
   }
}
/* USER CODE END 0 */
/* USER CODE END 0 */
/**
 * @brief  The application entry point.
 * @retval int
 */
int main(void)
{
 /* USER CODE BEGIN 1 */
//	RCC->AHBENR |= RCC_AHBENR_GPIOCEN;
//	GPIOC-> MODER |= 0x01<< (2*8);
//	GPIOC-> OTYPER |= 0x00<< (8);
//	GPIOC-> OSPEEDR |= 0x02<< (2*8);
//	GPIOC-> PUPDR |= 0x00 << (2*8);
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
 /* USER CODE BEGIN 2 */
 /* USER CODE END 2 */
 /* Infinite loop */
 /* USER CODE BEGIN WHILE */
 while (1)
 {
   /* USER CODE END WHILE */
   /* USER CODE BEGIN 3 */
	  send_string_morse(MESSAGE);  // send your name + RedID once
	     word_space();                // long gap before repeating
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
 /** Initializes the RCC Oscillators according to the specified parameters
 * in the RCC_OscInitTypeDef structure.
 */
 RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
 RCC_OscInitStruct.HSIState = RCC_HSI_ON;
 RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
 RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
 RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
 RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL12;
 RCC_OscInitStruct.PLL.PREDIV = RCC_PREDIV_DIV1;
 if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
 {
   Error_Handler();
 }
 /** Initializes the CPU, AHB and APB buses clocks
 */
 RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                             |RCC_CLOCKTYPE_PCLK1;
 RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
 RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
 RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
 if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_1) != HAL_OK)
 {
   Error_Handler();
 }
}
/**
 * @brief GPIO Initialization Function
 * @param None
 * @retval None
 */
static void MX_GPIO_Init(void)
{
 GPIO_InitTypeDef GPIO_InitStruct = {0};
 /* USER CODE BEGIN MX_GPIO_Init_1 */
 /* USER CODE END MX_GPIO_Init_1 */
 /* GPIO Ports Clock Enable */
 __HAL_RCC_GPIOA_CLK_ENABLE();
 __HAL_RCC_GPIOC_CLK_ENABLE();
 /*Configure GPIO pin Output Level */
 HAL_GPIO_WritePin(GPIOC, LD4_Pin|LD3_Pin, GPIO_PIN_RESET);
 /*Configure GPIO pin : B1_Pin */
 GPIO_InitStruct.Pin = B1_Pin;
 GPIO_InitStruct.Mode = GPIO_MODE_EVT_RISING;
 GPIO_InitStruct.Pull = GPIO_NOPULL;
 HAL_GPIO_Init(B1_GPIO_Port, &GPIO_InitStruct);
 /*Configure GPIO pins : LD4_Pin LD3_Pin */
 GPIO_InitStruct.Pin = LD4_Pin|LD3_Pin;
 GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
 GPIO_InitStruct.Pull = GPIO_NOPULL;
 GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
 HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
 /* USER CODE BEGIN MX_GPIO_Init_2 */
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
