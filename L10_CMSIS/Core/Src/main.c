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
#include "adc.h"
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
#define IIR_NUM_STAGES 5
#define NUM_TAPS 21
#define FIR_BLOCK_SIZE 1
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
float32_t Ad_data[4] = {
  0.957015661025457f,	-0.151191836688731f,
  0.156865903107699f,	0.987816209075574f
};
float32_t Bd_data[2] = {
  0.019608237888462f,
  0.001580129430673f
};
float32_t Cd_data[2] = {
  0.0f, 7.710628438351061f
};
float32_t x_data[2] = { 0.0f, 0.0f };
float32_t Ax_data[2] = { 0.0f, 0.0f };
float32_t Bu_data[2] = { 0.0f, 0.0f };
float32_t x_next_data[2] = { 0.0f, 0.0f };
float32_t y_data[1] = { 0.0f };

arm_matrix_instance_f32 Ad, Bd, Cd;
arm_matrix_instance_f32 x, Ax, Bu, x_next, y;

volatile float H_input = 1.0f;
volatile float H_output = 0.0f;

arm_biquad_casd_df1_inst_f32 iir_inst;
float32_t iir_state[4 * IIR_NUM_STAGES] = { 0.0f };

float32_t iir_coeffs[5 * IIR_NUM_STAGES] = {
    0.001506f, 0.003012f, 0.001506f, 1.561018f, -0.641352f,
    0.017819f, 0.035637f, 0.017819f, 1.457321f, -0.532318f,
    0.025138f, 0.050276f, 0.025138f, 1.814403f, -0.907776f,
    0.021196f, 0.042391f, 0.021196f, 1.491460f, -0.568214f,
    0.253130f, 0.506260f, 0.253130f, 1.668095f, -0.753939f,
};

arm_fir_instance_f32 fir_inst;
float32_t fir_coeffs[NUM_TAPS] = {
0.000000f, 0.001327f, 0.004650f, 0.011750f, 0.023779f, 0.040723f, 0.061157f, 0.082404f, 0.101082f, 0.113897f, 0.118460f, 0.113897f, 0.101082f, 0.082404f, 0.061157f, 0.040723f, 0.023779f, 0.011750f, 0.004650f, 0.001327f, 0.000000f,
};
float32_t fir_state[NUM_TAPS + FIR_BLOCK_SIZE - 1] = {0.0f};

volatile float ADC_light = 0.0f;
volatile float IIR_output = 0.0f;

volatile float FIR_output = 0.0f;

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

        if (step_counter >= 400)
        {
            step_counter = 0;
            // Przełączenie 1.0f <-> 0.0f
            H_input = (H_input > 0.5f) ? 0.0f : 1.0f;
        }

        // 2. Krok obliczeń modelu dyskretnego (CMSIS-DSP)
        arm_mat_mult_f32(&Cd, &x, &y);
        H_output = y_data[0];

        arm_mat_mult_f32(&Ad, &x, &Ax);
        arm_mat_scale_f32(&Bd, H_input, &Bu);
        arm_mat_add_f32(&Ax, &Bu, &x_next);
        memcpy(x_data, x_next_data, sizeof(x_data));

        HAL_ADC_Start(&hadc1);
        if (HAL_ADC_PollForConversion(&hadc1, 1) == HAL_OK)
        {
            uint32_t adc_raw = HAL_ADC_GetValue(&hadc1);
            ADC_light = (float32_t)adc_raw * (3.3f / 4095.0f);
        }

        // 2. Krok filtracji IIR (przetwarzamy 1 próbkę na wywołanie przerwania)
        float32_t x = ADC_light;
        float32_t y = 0.0f;
        arm_biquad_cascade_df1_f32(&iir_inst, &x, &y, 1);
        IIR_output = y;
        float32_t y_fir = 0.0f;
        arm_fir_f32(&fir_inst,&x,&y_fir,FIR_BLOCK_SIZE);
        FIR_output = y_fir;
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
  MX_USART3_UART_Init();
  MX_USB_OTG_FS_PCD_Init();
  MX_TIM3_Init();
  MX_ADC1_Init();
  /* USER CODE BEGIN 2 */
  arm_mat_init_f32(&Ad, 2, 2, Ad_data);
  arm_mat_init_f32(&Bd, 2, 1, Bd_data);
  arm_mat_init_f32(&Cd, 1, 2, Cd_data);

  arm_mat_init_f32(&x, 2, 1, x_data);
  arm_mat_init_f32(&Ax, 2, 1, Ax_data);
  arm_mat_init_f32(&Bu, 2, 1, Bu_data);
  arm_mat_init_f32(&x_next, 2, 1, x_next_data);
  arm_mat_init_f32(&y, 1, 1, y_data);
  HAL_TIM_Base_Start_IT(&htim3);

  arm_biquad_cascade_df1_init_f32(&iir_inst, IIR_NUM_STAGES, iir_coeffs, iir_state);
  arm_fir_init_f32(&fir_inst, NUM_TAPS, fir_coeffs, fir_state, FIR_BLOCK_SIZE);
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
