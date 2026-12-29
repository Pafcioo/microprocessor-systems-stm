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
#include "eth.h"
#include "tim.h"
#include "usart.h"
#include "usb_otg.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "arm_math.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define IIR_NUM_STAGES 1
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
volatile float H_input = 1.0f;
volatile float H_output = 0.0f;

volatile float PI_input_error = 10.0f;
volatile float PI_output = 0.0f;
volatile float plant_output = 0.0f;
volatile float setpoint_value = 0.0f;

arm_pid_instance_f32 PI_controller;

volatile float plant_relay_output = 0.0f;
volatile float relay_output = 0.0f;

arm_biquad_casd_df1_inst_f32 iir_inst;
float32_t iir_state[4 * IIR_NUM_STAGES] = { 0.0f };

float32_t iir_coeffs[5 * IIR_NUM_STAGES] = {
    0.01207f, 0.02415f, 0.01207f, 1.945f, -0.9693f
};

arm_biquad_casd_df1_inst_f32 plant;
float32_t plant_state[4 * IIR_NUM_STAGES] = { 0.0f };

float32_t plant_coeffs[5 * IIR_NUM_STAGES] = {
    0.01207f, 0.02415f, 0.01207f, 1.945f, -0.9693f
};

arm_biquad_casd_df1_inst_f32 plant_relay;
float32_t plant_relay_state[4 * IIR_NUM_STAGES] = { 0.0f };

float32_t plant_relay_coeffs[5 * IIR_NUM_STAGES] = {
    0.01207f, 0.02415f, 0.01207f, 1.945f, -0.9693f
};

float K_P_MATLAB = 0.0f;
float K_I_MATLAB = 1.69397154393505f;
float K_D_MATLAB = 0.0f;
float Tp = 0.005;

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MPU_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
    if (htim->Instance == TIM3)
    {
        static uint32_t step_counter = 0;
        step_counter++;

        if (step_counter >= 500)
        {
            step_counter = 0;
            H_input = (H_input > 0.5f) ? 0.0f : 1.0f;
            setpoint_value = (setpoint_value > 5.0f) ? 0.0f : 10.0f;
        }

        float32_t x = H_input;
        float32_t y = 0.0f;
        arm_biquad_cascade_df1_f32(&iir_inst, &x, &y, 1);
        H_output = y;

        PI_input_error = -plant_output + setpoint_value;
        PI_output = arm_pid_f32(&PI_controller, PI_input_error);
        if(PI_output > 8.0f)
        {
          PI_output = 8.0f;
        }
        if(PI_output < 0.0f)
        {
          PI_output = 0.0f;
        }
        float32_t a = PI_output;
        float32_t b = 0.0f;
        arm_biquad_cascade_df1_f32(&plant, &a, &b, 1);
        plant_output = b;

        relay_output = 0.0f;
        float relay_input_error = setpoint_value - plant_relay_output;

        if (relay_input_error > 7.0f) {
            relay_output = 8.0f;
        } else if (relay_input_error < -5.0f) {
            relay_output = 0.0f;
        }

        float32_t c = relay_output;
        float32_t d = 0.0f;
        arm_biquad_cascade_df1_f32(&plant_relay, &c, &d, 1);
        plant_relay_output = d;
    }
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

  /* MPU Configuration--------------------------------------------------------*/
  MPU_Config();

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
  MX_ETH_Init();
  MX_TIM3_Init();
  MX_USART3_UART_Init();
  MX_USB_OTG_FS_PCD_Init();
  /* USER CODE BEGIN 2 */
  HAL_TIM_Base_Start_IT(&htim3);
  arm_biquad_cascade_df1_init_f32(&iir_inst, IIR_NUM_STAGES, iir_coeffs, iir_state);
  arm_biquad_cascade_df1_init_f32(&plant, IIR_NUM_STAGES, plant_coeffs, plant_state);
  arm_biquad_cascade_df1_init_f32(&plant_relay, IIR_NUM_STAGES, plant_relay_coeffs, plant_relay_state);

  float K_P_CMSIS = K_P_MATLAB;
  float K_I_CMSIS = K_I_MATLAB * Tp;
  float K_D_CMSIS = K_D_MATLAB / Tp;

  PI_controller.Kp = K_P_CMSIS;
  PI_controller.Ki = K_I_CMSIS;
  PI_controller.Kd = K_D_CMSIS;
  arm_pid_init_f32(&PI_controller, 1);

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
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
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Configure LSE Drive Capability
  */
  HAL_PWR_EnableBkUpAccess();

  /** Configure the main internal regulator output voltage
  */
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE3);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_BYPASS;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLM = 4;
  RCC_OscInitStruct.PLL.PLLN = 96;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = 4;
  RCC_OscInitStruct.PLL.PLLR = 2;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Activate the Over-Drive mode
  */
  if (HAL_PWREx_EnableOverDrive() != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_3) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

 /* MPU Configuration */

void MPU_Config(void)
{
  MPU_Region_InitTypeDef MPU_InitStruct = {0};

  /* Disables the MPU */
  HAL_MPU_Disable();

  /** Initializes and configures the Region and the memory to be protected
  */
  MPU_InitStruct.Enable = MPU_REGION_ENABLE;
  MPU_InitStruct.Number = MPU_REGION_NUMBER0;
  MPU_InitStruct.BaseAddress = 0x0;
  MPU_InitStruct.Size = MPU_REGION_SIZE_4GB;
  MPU_InitStruct.SubRegionDisable = 0x87;
  MPU_InitStruct.TypeExtField = MPU_TEX_LEVEL0;
  MPU_InitStruct.AccessPermission = MPU_REGION_NO_ACCESS;
  MPU_InitStruct.DisableExec = MPU_INSTRUCTION_ACCESS_DISABLE;
  MPU_InitStruct.IsShareable = MPU_ACCESS_SHAREABLE;
  MPU_InitStruct.IsCacheable = MPU_ACCESS_NOT_CACHEABLE;
  MPU_InitStruct.IsBufferable = MPU_ACCESS_NOT_BUFFERABLE;

  HAL_MPU_ConfigRegion(&MPU_InitStruct);
  /* Enables the MPU */
  HAL_MPU_Enable(MPU_PRIVILEGED_DEFAULT);

}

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
