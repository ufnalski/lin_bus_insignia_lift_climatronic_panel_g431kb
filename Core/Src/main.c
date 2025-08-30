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
#include "dma.h"
#include "i2c.h"
#include "rng.h"
#include "tim.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ssd1306.h"

// https://github.com/nayuki/QR-Code-generator
// https://www.nayuki.io/page/qr-code-generator-library
#include "qrcodegen.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define LIN_SEND_PERIOD 100
#define TX_BUFFER_SIZE 11
#define RX_BUFFER_SIZE_BUTTONS 12 // including break and checksum
#define RX_BUFFER_SIZE_DIAGNOSTICS 8 // including break and checksum

#define BUTTONS_KNOBS_CLIMATRONIC_LIN_MSG_ID 0x34
#define DIAGNOSTICS_CLIMATRONIC_LIN_MSG_ID 0x35 // diagnostics? bridge from CAN bus?
#define BACKLIGHT_CLIMATRONIC_LIN_MSG_ID 0x37  // 6 bytes
#define LEDS_AND_DISPLAY_CLIMATRONIC_LIN_MSG_ID 0x36  // 7 bytes

#define RANDOMIZE_LEDS

#define ENC_KNOB_CNT_MIN 0 // 0
#define ENC_KNOB_CNT_MAX 511 // 127

#define RANDOMIZATION_PERIOD 1000
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

COM_InitTypeDef BspCOMInit;

/* USER CODE BEGIN PV */
// All the Opel Insignia climatronic panel related code put in the main file (main.c)
// - do not do it this way unless it is just a quick Friday night hack
// you are not going to revisit or share with the community ;)
enum OpelInsigniaLiftClimatronicButton
{
	BUTTON_NONE = 0,
	BUTTON_COOLING_AC,
	BUTTON_AIR_RECIRCULATION,
	KNOB_TEMP_ADJUST_DOWN,
	KNOB_TEMP_ADJUST_UP,
	BUTTON_WINDSCREEN_AIR_DISTR_SELECT,
	BUTTON_HEAD_AIR_DISTR_SELECT,
	BUTTON_FOOT_WELL_AIR_DISTR_SELECT,
	BUTTON_AUTO,
	KNOB_BLOWER_SPEED_ADJUST_DOWN,
	KNOB_BLOWER_SPEED_ADJUST_UP,
	BUTTON_FRONT_DEFROST,
	BUTTON_REAR_DEFROST,
	BUTTON_ON_OFF
};

enum OpelInsigniaLiftKnobTurnStyle
{
	STYLE_NOT_APPLICABLE = 0, STYLE_SLOW, STYLE_NORMAL, STYLE_FAST, STYLE_PANIC
};

static const char *const button_actions[] =
{ [BUTTON_NONE] = "none                                                  ",
		[KNOB_TEMP_ADJUST_DOWN] = "temperature down                      ",
		[KNOB_TEMP_ADJUST_UP] = "temperature up                          ",
		[BUTTON_AUTO] = "automatic                                       ",
		[BUTTON_AIR_RECIRCULATION] = "air recirculation                  ",
		[BUTTON_WINDSCREEN_AIR_DISTR_SELECT] = "windscreen air distrib.  ",
		[BUTTON_FRONT_DEFROST] = "front rapid defrost                    ",
		[KNOB_BLOWER_SPEED_ADJUST_DOWN] = "blower speed down             ",
		[KNOB_BLOWER_SPEED_ADJUST_UP] = "blower speed up                 ",
		[BUTTON_FOOT_WELL_AIR_DISTR_SELECT] = "foot well air distrib.    ",
		[BUTTON_REAR_DEFROST] = "rear defrost                            ",
		[BUTTON_HEAD_AIR_DISTR_SELECT] = "head air distrib.              ",
		[BUTTON_COOLING_AC] = "cooling                                   ",
		[BUTTON_ON_OFF] = "ON/OFF                                        " };

static const char *const turn_styles[] =
{ [STYLE_NOT_APPLICABLE] = "not applicable                                ",
		[STYLE_SLOW] = "slow speed                                        ",
		[STYLE_NORMAL] = "normal speed                                    ",
		[STYLE_FAST] = "fast speed                                        ",
		[STYLE_PANIC] = "panic mode                                       " };

enum OpelInsigniaLiftClimatronicButton button_action_index = BUTTON_NONE;
enum OpelInsigniaLiftKnobTurnStyle turn_style_index = STYLE_NOT_APPLICABLE;

uint8_t txData[TX_BUFFER_SIZE];
uint8_t rxData[RX_BUFFER_SIZE_BUTTONS];
uint8_t rxDataDiag[RX_BUFFER_SIZE_DIAGNOSTICS];

uint32_t LinSendSoftTimer;

uint8_t encoder_reading = 0;

volatile uint8_t lin_data_received_flag = 0;

extern DMA_HandleTypeDef hdma_usart1_rx;

uint8_t lcd_line[64];
uint32_t uart_message_length;

uint8_t toggle_variable;

volatile uint8_t rng_flag = 0;
uint32_t roll_a_die_raw32;
uint32_t roll_a_die_raw32_prev;
uint32_t RngReadSoftTimer;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */
// https://controllerstech.com/stm32-uart-8-lin-protocol-part-1/
// https://controllerstech.com/stm32-uart-9-lin-protocol-part-2/
// https://controllerstech.com/stm32-uart-10-lin-protocol-part-3/
uint8_t Pid_Calc(uint8_t ID);
uint8_t Checksum_Calc(uint8_t PID, uint8_t *data, uint8_t size);

void SetSingleBit(uint8_t *_message, uint8_t _length, uint8_t _position);

static void showPartDatasheet(void);
static void printQr(const uint8_t qrcode[]);
static void displayQr(const uint8_t qrcode[]);
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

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
	MX_DMA_Init();
	MX_USART1_UART_Init();
	MX_TIM2_Init();
	MX_I2C3_Init();
	MX_RNG_Init();
	/* USER CODE BEGIN 2 */

	LinSendSoftTimer = HAL_GetTick();
	RngReadSoftTimer = HAL_GetTick();

	HAL_TIM_Encoder_Start_IT(&htim2, TIM_CHANNEL_ALL);
	__HAL_TIM_SET_COUNTER(&htim2, ENC_KNOB_CNT_MIN);

	// RNG
	HAL_RNG_GenerateRandomNumber_IT(&hrng);

	/* USER CODE END 2 */

	/* Initialize leds */
	BSP_LED_Init(LED_GREEN);

	/* Initialize COM1 port (115200, 8 bits (7-bit data + 1 stop bit), no parity */
	BspCOMInit.BaudRate = 115200;
	BspCOMInit.WordLength = COM_WORDLENGTH_8B;
	BspCOMInit.StopBits = COM_STOPBITS_1;
	BspCOMInit.Parity = COM_PARITY_NONE;
	BspCOMInit.HwFlowCtl = COM_HWCONTROL_NONE;
	if (BSP_COM_Init(COM1, &BspCOMInit) != BSP_ERROR_NONE)
	{
		Error_Handler();
	}

	/* USER CODE BEGIN BSP */

	/* -- Sample board code to send message over COM1 port ---- */
	printf("\r\nWelcome to the LIN bus world!\r\n");

	ssd1306_Init();

	showPartDatasheet();
	HAL_Delay(2000);

	ssd1306_Fill(Black);
	ssd1306_SetCursor(20, 0);
	ssd1306_WriteString("ufnalski.edu.pl", Font_6x8, White);
	ssd1306_SetCursor(6, 10);
	ssd1306_WriteString("Opel Insignia (lift)", Font_6x8, White);
	ssd1306_SetCursor(13, 19);
	ssd1306_WriteString("climatronic panel", Font_6x8, White);
	ssd1306_UpdateScreen();

	/* -- Sample board code to switch on leds ---- */
	BSP_LED_On(LED_GREEN);

	/* USER CODE END BSP */

	/* Infinite loop */
	/* USER CODE BEGIN WHILE */
	while (1)
	{

		/* -- Sample board code to toggle leds ---- */
		BSP_LED_Toggle(LED_GREEN);

		encoder_reading = __HAL_TIM_GET_COUNTER(&htim2) / 2;

		if ((1 == rng_flag)
				&& (HAL_GetTick() - RngReadSoftTimer > RANDOMIZATION_PERIOD))
		{
			rng_flag = 0;
			RngReadSoftTimer = HAL_GetTick();
			roll_a_die_raw32_prev = roll_a_die_raw32;
			roll_a_die_raw32 = HAL_RNG_ReadLastRandomNumber(&hrng);
			HAL_RNG_GenerateRandomNumber_IT(&hrng);
		}

		if (lin_data_received_flag == 1)
		{
			lin_data_received_flag = 0;
			HAL_GPIO_TogglePin(BLUE_LED_GPIO_Port, BLUE_LED_Pin);

			uart_message_length = sprintf((char*) lcd_line,
					"R:%02X%02X %02X%02X %02X%02X %02X%02X", rxData[3],
					rxData[4], rxData[5], rxData[6], rxData[7], rxData[8],
					rxData[9], rxData[10]);
			printf((char*) lcd_line);
			printf("\r\n");

			ssd1306_SetCursor(2, 38);
			ssd1306_WriteString((char*) lcd_line, Font_6x8, White);

			if (rxData[5] == 0x10)
			{
				button_action_index = BUTTON_AUTO;
				turn_style_index = STYLE_NOT_APPLICABLE;
			}
			else if (rxData[4] == 0x20)
			{
				button_action_index = BUTTON_AIR_RECIRCULATION;
				turn_style_index = STYLE_NOT_APPLICABLE;
			}
			else if (rxData[8] == 0x7F)
			{
				button_action_index = KNOB_TEMP_ADJUST_DOWN;
				turn_style_index = STYLE_SLOW;
			}
			else if (rxData[8] == 0x7E)
			{
				button_action_index = KNOB_TEMP_ADJUST_DOWN;
				turn_style_index = STYLE_NORMAL;
			}
			else if (rxData[8] == 0x7D)
			{
				button_action_index = KNOB_TEMP_ADJUST_DOWN;
				turn_style_index = STYLE_FAST;
			}
			else if ((rxData[8] <= 0x7C) && (rxData[8] > 0x70))
			{
				button_action_index = KNOB_TEMP_ADJUST_DOWN;
				turn_style_index = STYLE_PANIC;
			}
			else if (rxData[8] == 0x01)
			{
				button_action_index = KNOB_TEMP_ADJUST_UP;
				turn_style_index = STYLE_SLOW;
			}
			else if (rxData[8] == 0x02)
			{
				button_action_index = KNOB_TEMP_ADJUST_UP;
				turn_style_index = STYLE_NORMAL;
			}
			else if (rxData[8] == 0x03)
			{
				button_action_index = KNOB_TEMP_ADJUST_UP;
				turn_style_index = STYLE_FAST;
			}
			else if ((rxData[8] >= 0x04) && (rxData[8] < 0x0F))
			{
				button_action_index = KNOB_TEMP_ADJUST_UP;
				turn_style_index = STYLE_PANIC;
			}
			// not to be continued (:
			else

			{
				__NOP();  // keep displaying last action
			}

			ssd1306_SetCursor(2, 47);
			sprintf((char*) lcd_line, "A: %s",
					*(button_actions + button_action_index));
			ssd1306_WriteString((char*) lcd_line, Font_6x8, White);
			ssd1306_SetCursor(2, 56);
			sprintf((char*) lcd_line, "S: %s",
					*(turn_styles + turn_style_index));
			ssd1306_WriteString((char*) lcd_line, Font_6x8, White);
			ssd1306_UpdateScreen();
		}

		if (HAL_GetTick() - LinSendSoftTimer > LIN_SEND_PERIOD)
		{
			LinSendSoftTimer = HAL_GetTick();
			toggle_variable ^= 1;

			txData[0] = 0x55;  // sync field
			txData[1] = Pid_Calc(BACKLIGHT_CLIMATRONIC_LIN_MSG_ID);
			txData[2] = 0x00;
			txData[3] = 0xFF;  // backlight
			txData[4] = 0x00;
			txData[5] = 0xFF;  // activate LEDs
			txData[6] = 0x00;
			txData[7] = 0xFF;  // activate display and AUTO LED
			txData[8] = Checksum_Calc(txData[1], txData + 2, 6);  // LIN 2.x

			HAL_LIN_SendBreak(&huart1);
			HAL_UART_Transmit(&huart1, txData, 9, 10);
			HAL_Delay(5);

			txData[0] = 0x55;  // sync field
			txData[1] = Pid_Calc(LEDS_AND_DISPLAY_CLIMATRONIC_LIN_MSG_ID);
			//LED indicators and LCD gauges/pictograms/icons/symbols
#ifdef RANDOMIZE_LEDS
			txData[2] = roll_a_die_raw32 & 0xFF;
			txData[3] = (roll_a_die_raw32 >> 8) & 0xFF;
			txData[4] = (roll_a_die_raw32 >> 16) & 0xFF;
			txData[5] = (roll_a_die_raw32 >> 24) & 0xFF;
			txData[6] = roll_a_die_raw32_prev & 0xFF;
			txData[7] = (roll_a_die_raw32_prev >> 8) & 0xFF;
			txData[8] = (roll_a_die_raw32_prev >> 16) & 0xFF;
#else
			SetSingleBit(txData + 2, 7, encoder_reading);
#endif
			txData[9] = Checksum_Calc(txData[1], txData + 2, 7);  // LIN 2.x

			HAL_LIN_SendBreak(&huart1);
			HAL_UART_Transmit(&huart1, txData, 10, 10);

			ssd1306_SetCursor(2, 29);
			sprintf((char*) lcd_line, "T:%02X%02X %02X%02X %02X%02X %02X",
					txData[2], txData[3], txData[4], txData[5], txData[6],
					txData[7], txData[8]);
			ssd1306_WriteString((char*) lcd_line, Font_6x8, White);
			ssd1306_UpdateScreen();

			HAL_Delay(20);

			// ask for buttons, knobs and diagnostics
			txData[0] = 0x55;
			if (toggle_variable == 0)
			{
				txData[1] = Pid_Calc(BUTTONS_KNOBS_CLIMATRONIC_LIN_MSG_ID);
				memset(rxData, 0x00, RX_BUFFER_SIZE_BUTTONS);
				HAL_UARTEx_ReceiveToIdle_DMA(&huart1, rxData,
				RX_BUFFER_SIZE_BUTTONS);
			}
			else
			{
				txData[1] = Pid_Calc(DIAGNOSTICS_CLIMATRONIC_LIN_MSG_ID);
				memset(rxDataDiag, 0x00, RX_BUFFER_SIZE_DIAGNOSTICS);
				HAL_UARTEx_ReceiveToIdle_DMA(&huart1, rxDataDiag,
				RX_BUFFER_SIZE_DIAGNOSTICS);
			}

			__HAL_DMA_DISABLE_IT(&hdma_usart1_rx, DMA_IT_HT);
			HAL_LIN_SendBreak(&huart1);
			HAL_UART_Transmit_DMA(&huart1, txData, 2);
		}
		/* USER CODE END WHILE */

		/* USER CODE BEGIN 3 */
	}
	/* USER CODE END 3 */
}

/**
 * @brief System Clock Configuration
 * @retval None
 */
void SystemClock_Config(void)
{
	RCC_OscInitTypeDef RCC_OscInitStruct =
	{ 0 };
	RCC_ClkInitTypeDef RCC_ClkInitStruct =
	{ 0 };

	/** Configure the main internal regulator output voltage
	 */
	HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE1);

	/** Initializes the RCC Oscillators according to the specified parameters
	 * in the RCC_OscInitTypeDef structure.
	 */
	RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
	RCC_OscInitStruct.HSIState = RCC_HSI_ON;
	RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
	RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
	RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
	RCC_OscInitStruct.PLL.PLLM = RCC_PLLM_DIV1;
	RCC_OscInitStruct.PLL.PLLN = 12;
	RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
	RCC_OscInitStruct.PLL.PLLQ = RCC_PLLQ_DIV4;
	RCC_OscInitStruct.PLL.PLLR = RCC_PLLR_DIV2;
	if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
	{
		Error_Handler();
	}

	/** Initializes the CPU, AHB and APB buses clocks
	 */
	RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK
			| RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
	RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
	RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
	RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
	RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

	if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_3) != HAL_OK)
	{
		Error_Handler();
	}
}

/* USER CODE BEGIN 4 */
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
	if (huart->Instance == USART1)
	{
		lin_data_received_flag = 1;
//		HAL_GPIO_TogglePin(LD2_GPIO_Port, LD2_Pin);
	}
}

void HAL_TIM_IC_CaptureCallback(TIM_HandleTypeDef *htim)
{
	if (htim->Instance == TIM2)
	{
		if (__HAL_TIM_GET_COUNTER(&htim2) < ENC_KNOB_CNT_MIN)
		{
			__HAL_TIM_SET_COUNTER(&htim2, ENC_KNOB_CNT_MIN);
		}
		else if (__HAL_TIM_GET_COUNTER(&htim2) > ENC_KNOB_CNT_MAX)
		{
			__HAL_TIM_SET_COUNTER(&htim2, ENC_KNOB_CNT_MAX);
		}
	}
}

void HAL_RNG_ReadyDataCallback(RNG_HandleTypeDef *hrng, uint32_t random32bit)
{
	rng_flag = 1;
}

uint8_t Pid_Calc(uint8_t ID)
{
	if (ID > 0x3F)
		Error_Handler();
	uint8_t IDBuf[6];
	for (int i = 0; i < 6; i++)
	{
		IDBuf[i] = (ID >> i) & 0x01;
	}

	uint8_t P0 = (IDBuf[0] ^ IDBuf[1] ^ IDBuf[2] ^ IDBuf[4]) & 0x01;
	uint8_t P1 = ~((IDBuf[1] ^ IDBuf[3] ^ IDBuf[4] ^ IDBuf[5]) & 0x01);

	ID = ID | (P0 << 6) | (P1 << 7);
	return ID;
}

uint8_t Checksum_Calc(uint8_t PID, uint8_t *data, uint8_t size)
{
	uint8_t buffer[size + 2];
	uint16_t sum = 0;
	buffer[0] = PID;
	for (int i = 0; i < size; i++)
	{
		buffer[i + 1] = data[i];
	}

	for (int i = 0; i < size + 1; i++)
	{
		sum = sum + buffer[i];
		if (sum > 0xff)
			sum = sum - 0xff;
	}

	sum = 0xff - sum;
	return sum;
}

static void showPartDatasheet(void)
{
	//const char *text = "Enjoy your life. There is no second take on it.";
	const char *text = "https://allegro.pl/listing?string=26202384";
	enum qrcodegen_Ecc errCorLvl = qrcodegen_Ecc_LOW;  // Error correction level

	// Make and print the QR Code symbol
	uint8_t qrcode[qrcodegen_BUFFER_LEN_MAX];
	uint8_t tempBuffer[qrcodegen_BUFFER_LEN_MAX];
	bool ok = qrcodegen_encodeText(text, tempBuffer, qrcode, errCorLvl,
	qrcodegen_VERSION_MIN, qrcodegen_VERSION_MAX, qrcodegen_Mask_AUTO, true);
	if (ok)
	{
		displayQr(qrcode);
		printQr(qrcode);
	}
}

static void printQr(const uint8_t qrcode[])
{
	int size = qrcodegen_getSize(qrcode);
	int border = 4;
	for (int y = -border; y < size + border; y++)
	{
		for (int x = -border; x < size + border; x++)
		{
			printf("%s", qrcodegen_getModule(qrcode, x, y) ? "##" : "  ");
		}
		printf("\r\n");
	}
	printf("\r\n");
}

static void displayQr(const uint8_t qrcode[])
{
	int size = qrcodegen_getSize(qrcode);
	int border = 0;
	ssd1306_Fill(Black);
	for (int y = -border; y < size + border; y++)
	{
		for (int x = -border; x < size + border; x++)
		{
			if (qrcodegen_getModule(qrcode, x, y) == 1)
			{
				ssd1306_DrawPixel(2 * x + 40, 2 * y, White);
				ssd1306_DrawPixel(2 * x + 1 + 40, 2 * y + 1, White);
				ssd1306_DrawPixel(2 * x + 40, 2 * y + 1, White);
				ssd1306_DrawPixel(2 * x + 1 + 40, 2 * y, White);

				//ssd1306_FillRectangle(x, y, x+1, y+1,White);
			}
			//	printf("%s",qrcodegen_getModule(qrcode, x, y) ? "##" : "  ");
		}
		//	printf("\r\n");
	}
//	printf("\r\n");
	ssd1306_UpdateScreen();
}

void SetSingleBit(uint8_t *_message, uint8_t _length, uint8_t _position)
{
	_position %= (_length * 8);  // protection
	memset(_message, 0x00, _length);
	_message[_position / 8] = 1 << (_position % 8);
}
/* USER CODE END 4 */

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

/**
 * @}
 */

/**
 * @}
 */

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
