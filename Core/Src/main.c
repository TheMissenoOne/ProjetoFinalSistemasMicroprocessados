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
#include "stdbool.h"
#include <stm32f103xb.h>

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
ADC_HandleTypeDef hadc1;

UART_HandleTypeDef huart1;

/* USER CODE BEGIN PV */
int8_t tx_limpa_crono; // flag p/ transmitir limpar cronômetro

// variáveis que todos vamos usar: buffers de entrada/saída na comunicação
// buffers para entrada e saida de dados via USART
uint8_t BufOUT[] = {'-', '0', '0', '-'}; // inicia buffer OUT com cars "-00-"
uint8_t BufIN[] = {'0', '0', '0', '0'};  // inicia buffer IN com cars "0000"
size_t sizeBuffs = sizeof(BufOUT);       // tamanho dos buffers - usa geral

// os vetores abaixo tem idx[0] = digito menos significativo no display
int8_t Crono[] = {0, 0, 0, 0};      // vetor com vals decimais do cronometro
int8_t ValAdc[] = {0, 0, 0, 0};     // vetor com vals decimais do ADC
int8_t DspHex[] = {16, 16, 16, 16}; // vetor val display (se=16 display off)
uint8_t ptoDec = 0;                 // qual dig liga pto? (ex: 0xA=>1010=> 1000=MSD + 0010=DG2)

volatile uint16_t tensaoMv = 0;
volatile bool alarmeAtivo = false;

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_ADC1_Init(void);
static void MX_USART1_UART_Init(void);
static void MX_NVIC_Init(void);
/* USER CODE BEGIN PFP */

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
  MX_ADC1_Init();
  MX_USART1_UART_Init();

  /* Initialize interrupts */
  MX_NVIC_Init();
  /* USER CODE BEGIN 2 */
  uint32_t tNow = 0;      // var que guarda o tempo atual da iteração
  uint32_t tIN_varre = 0; // var que guarda o tempo da última varredura
  uint32_t tinDISPLAY = 0;
  bool DispOn = 1;
  // tem que disparar a UART p/ receber via interrupção
  uint32_t tinLED = 0;
  uint32_t tinBuzzer = 0;
  uint8_t ledAtual = 0;
  uint32_t tinA1 = 0, tinA2 = 0;

  bool ledOn = false;

  const uint16_t leds[] = {
      GPIO_PIN_15,
      GPIO_PIN_14,
      GPIO_PIN_13,
      GPIO_PIN_12};
  HAL_UART_Receive_IT(&huart1, BufIN, sizeBuffs); // ativa rec p/ UART
                                                  /* USER CODE END 2 */
  typedef enum
  {
    INIT,
    CRON,
    VOLT,
    ALARM,
  } MainFSM_t;

  MainFSM_t sttMAINFSM = INIT;
  /* Infinite loop */
  /* USER CODE BEGIN WHILE */

  bool tensaoElevada = false;
  int8_t ultimoEnviado = 0;
  MainFSM_t estadoAnterior = INIT;

  while (1)
  {
    // ** atenção: começar as vars aqui e criar uma Maq de Estados Finitos p/ codificar mais facilmente

    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
    
    tNow = HAL_GetTick(); // salva tempo dessa iteração

    /* lista de tarefas que seu superloop tem que fazer:
     *  - a tecla A1 está em nível baixo? (responder ao A1)
     *  - a tecla A2 estã em nível baixo? (responder ao A2)
     *  - flag de interrupção (tx_limpa_crono - A3) mudou? (responder ao A3)
     *  - está em condição de ERRO? (se sim, TRANSMITIR a mensagem):
     *      quando for para TRANSMITIR ERRO, use essas 2 linhas de código:
     *      STR_BUFF(SNDERR);
     *      HAL_UART_Transmit_IT(&huart1, BufOUT, sizeBuffs);
     *  % atenção: 'transmitir' é diferente de "TER RECEBIDO" a mensagem de erro %
     *  - recebeu mensagem de ERRO? (então responda, indique ERRO no display + buzzer)
     *
     *  Em cada caso acima vocês têm que modificar o que aparece no DISPLAY
     *    diferente da prática, nesse projeto você só precisa modificar DspHex[] e ptoDec
     *    e em seguida chamar a função: mostrar_no_display(DspHex[], ptoDec);
     *    Exemplo:
     *    ptoDec = 0xA;                        // ptos decimais p/ crono
     *    for (uint8_t i = 0; i<NDGDSP; i++){  // transf conteúdo p/ DspHex
            DspHex[i] = Crono[i];              // DspHex[] = Crono[]
          }
          a função mostrar_no_display() só é chamada quando der tempo de varredura (abaixo)
     *    dica: recebeu ERRO e tem que mostrar?
     *    significa preencher ptoDec (0x00) e DspHex[] c/ caracteres(mensagem) de Erro
     *
     *    - não tem A1, A2, tx_limpa_crono, nem ERROs? então, piscar display '8888' 0.5 s ON/OFF,
     *      e piscar a sequência de LEDs D1 -> D2 -> D3 -> D4 -> D1 (150 ms ON/OFF)
     */

    if (tensaoMv > 2500)
    {
      tensaoElevada = true;
    }
    else
    {
      tensaoElevada = false;
    }
    if (tensaoElevada != ultimoEnviado && huart1.gState == HAL_UART_STATE_READY)
    {
      if (tensaoElevada)
      {
        STR_BUFF(SNDERR);
      }
      else
      {
        STR_BUFF(SNDOK);
      }
      if (HAL_UART_Transmit_IT(
              &huart1, BufOUT, sizeBuffs) == HAL_OK)
      {
        ultimoEnviado = tensaoElevada;
      }
    }
    // Estados
    if (alarmeAtivo)
    {
      sttMAINFSM = ALARM;
    }
    else if (HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_1) == GPIO_PIN_RESET)
    {
      if ((tNow - tinA1) >= 30)
      {
        tinA1 = tNow;
        sttMAINFSM = CRON;
      }
    }
    else if (HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_2) == GPIO_PIN_RESET)
    {
      if ((tNow - tinA2) >= 30)
      {
        tinA2 = tNow;
        sttMAINFSM = VOLT;
      }
    }
    else
    {
      sttMAINFSM = INIT;
    }

    // Zera cronômetro
    if (tx_limpa_crono)
    {
      __disable_irq();

      for (int i = 0; i < 4; i++)
      {
        Crono[i] = 0;
      }

      tx_limpa_crono = 0;

      __enable_irq();
    }
    if (estadoAnterior != sttMAINFSM)
    {
      HAL_GPIO_WritePin(GPIOB,
                        GPIO_PIN_12 | GPIO_PIN_13 |
                            GPIO_PIN_14 | GPIO_PIN_15 |
                            GPIO_PIN_5,
                        GPIO_PIN_SET);

      ledOn = false;
      ledAtual = 0;
      DispOn = true;

      tinLED = tNow;
      tinDISPLAY = tNow;
      tinBuzzer = tNow;

      if (sttMAINFSM == ALARM)
      {
        // Aciona imediatamente o alarme
        HAL_GPIO_WritePin(GPIOB,
                          GPIO_PIN_12 | GPIO_PIN_13 |
                              GPIO_PIN_14 | GPIO_PIN_15 |
                              GPIO_PIN_5,
                          GPIO_PIN_RESET);
      }

      estadoAnterior = sttMAINFSM;
    }
    switch (sttMAINFSM)
    {
    // repetir o piscar do LED D1
    case INIT:

      // DISPLAY: alterna o estado a cada 500 ms
      if ((tNow - tinDISPLAY) >= 500)
      {
        tinDISPLAY = tNow;
        DispOn = !DispOn;
      }

      // Atualiza o conteúdo do display
      if (DispOn)
      {
        DspHex[3] = 8;
        DspHex[2] = 8;
        DspHex[1] = 8;
        DspHex[0] = 8;
        ptoDec = 0x0f;
      }
      else
      {
        DspHex[3] = DIG_APAGADO;
        DspHex[2] = DIG_APAGADO;
        DspHex[1] = DIG_APAGADO;
        DspHex[0] = DIG_APAGADO;
        ptoDec = 0x00;
      }

      // LEDS: alterna o estado a cada 150 ms
      if ((tNow - tinLED) >= 150)
      {
        tinLED = tNow;

        if (ledOn)
        {
          // Apaga o LED atual
          HAL_GPIO_WritePin(
              GPIOB,
              leds[ledAtual],
              GPIO_PIN_SET);

          // Seleciona o próximo LED
          ledAtual = (ledAtual + 1) % 4;
          ledOn = false;
        }
        else
        {
          // Acende o LED atual
          HAL_GPIO_WritePin(
              GPIOB,
              leds[ledAtual],
              GPIO_PIN_RESET);
          ledOn = true;
        }
      }

      break;
    case CRON:
      // Copia os valores do cronômetro para o display
      for (int i = 0; i < 4; i++)
      {
        DspHex[i] = Crono[i];
      }

      // Liga os pontos decimais
      ptoDec = 0x0A;

      // Apaga os demais LEDs
      HAL_GPIO_WritePin(GPIOB,
                        GPIO_PIN_12 | GPIO_PIN_13 | GPIO_PIN_14,
                        GPIO_PIN_SET);

      // Pisca o LED D1 a cada 150 ms
      if ((tNow - tinLED) >= 150)
      {
        tinLED = tNow;

        HAL_GPIO_TogglePin(GPIOB, GPIO_PIN_15);
      }
      break;
    case VOLT:
      // Copia os valores do ADC para o display
      for (int i = 0; i < 4; i++)
      {
        DspHex[i] = ValAdc[i];
      }

      ptoDec = 0x08;

      HAL_GPIO_WritePin(GPIOB,
                        GPIO_PIN_12 | GPIO_PIN_13 | GPIO_PIN_15,
                        GPIO_PIN_SET);

      if ((tNow - tinLED) >= 150)
      {
        tinLED = tNow;

        HAL_GPIO_TogglePin(GPIOB, GPIO_PIN_14);
      }
      break;
    case ALARM:
      DspHex[3] = 0x0E;
      DspHex[2] = 'r';
      DspHex[1] = 'r';
      DspHex[0] = 'o';
      ptoDec = 0x00;

      if ((tNow - tinLED) >= 150)
      {

        tinLED = tNow;
        HAL_GPIO_TogglePin(GPIOB, GPIO_PIN_14 | GPIO_PIN_12 | GPIO_PIN_13 | GPIO_PIN_15);
      }
      if ((tNow - tinBuzzer) >= 300)
      {
        HAL_GPIO_TogglePin(GPIOB, GPIO_PIN_5);
        tinBuzzer = tNow;
      }
      break;
    }
    // tarefa #2: SEMPRE ACONTECE: decidir se é hora da varredura do display
    if ((tNow - tIN_varre) > DT_VARRE)
    {                                     // NÃO deu tempo para nova varredura do display?
      mostrar_no_display(DspHex, ptoDec); // chama fn para atualizar display
      tIN_varre = tNow;
    }
    /* caso contrário: deu tempo de nova atualização no display */
    // apenas chama fn varredura passando DspHex e a var ptoDec (ajustada acima)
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
  RCC_PeriphCLKInitTypeDef PeriphClkInit = {0};

  /** Initializes the RCC Oscillators according to the specified parameters
   * in the RCC_OscInitTypeDef structure.
   */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.HSEPredivValue = RCC_HSE_PREDIV_DIV1;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL9;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
   */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK | RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
  PeriphClkInit.PeriphClockSelection = RCC_PERIPHCLK_ADC;
  PeriphClkInit.AdcClockSelection = RCC_ADCPCLK2_DIV6;
  if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
 * @brief NVIC Configuration.
 * @retval None
 */
static void MX_NVIC_Init(void)
{
  /* ADC1_2_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(ADC1_2_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(ADC1_2_IRQn);
  /* EXTI3_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(EXTI3_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(EXTI3_IRQn);

  HAL_NVIC_SetPriority(USART1_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(USART1_IRQn);
}

/**
 * @brief ADC1 Initialization Function
 * @param None
 * @retval None
 */
static void MX_ADC1_Init(void)
{

  /* USER CODE BEGIN ADC1_Init 0 */

  /* USER CODE END ADC1_Init 0 */

  ADC_ChannelConfTypeDef sConfig = {0};

  /* USER CODE BEGIN ADC1_Init 1 */

  /* USER CODE END ADC1_Init 1 */

  /** Common config
   */
  hadc1.Instance = ADC1;
  hadc1.Init.ScanConvMode = ADC_SCAN_DISABLE;
  hadc1.Init.ContinuousConvMode = DISABLE;
  hadc1.Init.DiscontinuousConvMode = DISABLE;
  hadc1.Init.ExternalTrigConv = ADC_SOFTWARE_START;
  hadc1.Init.DataAlign = ADC_DATAALIGN_RIGHT;
  hadc1.Init.NbrOfConversion = 1;
  if (HAL_ADC_Init(&hadc1) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Regular Channel
   */
  sConfig.Channel = ADC_CHANNEL_0;
  sConfig.Rank = ADC_REGULAR_RANK_1;
  sConfig.SamplingTime = ADC_SAMPLETIME_1CYCLE_5;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN ADC1_Init 2 */

  /* USER CODE END ADC1_Init 2 */
}

/**
 * @brief USART1 Initialization Function
 * @param None
 * @retval None
 */
static void MX_USART1_UART_Init(void)
{

  /* USER CODE BEGIN USART1_Init 0 */

  /* USER CODE END USART1_Init 0 */

  /* USER CODE BEGIN USART1_Init 1 */

  /* USER CODE END USART1_Init 1 */
  huart1.Instance = USART1;
  huart1.Init.BaudRate = 115200;
  huart1.Init.WordLength = UART_WORDLENGTH_8B;
  huart1.Init.StopBits = UART_STOPBITS_1;
  huart1.Init.Parity = UART_PARITY_NONE;
  huart1.Init.Mode = UART_MODE_TX_RX;
  huart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart1.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART1_Init 2 */

  /* USER CODE END USART1_Init 2 */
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
  __HAL_RCC_GPIOD_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_10 | GPIO_PIN_12 | GPIO_PIN_13 | GPIO_PIN_14 | GPIO_PIN_15 | GPIO_PIN_5 | GPIO_PIN_6 | GPIO_PIN_9, GPIO_PIN_SET);

  /*Configure GPIO pins : PA1 PA2 */
  GPIO_InitStruct.Pin = GPIO_PIN_1 | GPIO_PIN_2;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pin : PA3 */
  GPIO_InitStruct.Pin = GPIO_PIN_3;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_FALLING;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pins : PB10 PB12 PB13 PB14
                           PB15 PB5 PB6 PB9 */
  GPIO_InitStruct.Pin = GPIO_PIN_10 | GPIO_PIN_12 | GPIO_PIN_13 | GPIO_PIN_14 | GPIO_PIN_15 | GPIO_PIN_5 | GPIO_PIN_6 | GPIO_PIN_9;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */
// fn que atende ao callback da ISR do conversor ADC1
void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef *hadc)
{
  uint16_t val_adc = 0; // define var para ler ADC
  if (hadc->Instance == ADC1)
  {                                     // se veio ADC1
    val_adc = HAL_ADC_GetValue(&hadc1); // capta valor adc
    // converter o valor lido em valores hexa p/ display
    int mVolt = val_adc * 3300 / 4095; // converte p/ INT 32 bits
    tensaoMv = mVolt;
    ValAdc[3] = mVolt / 1000;         // MSD unidade (8 bits bcd)
    ValAdc[2] = (mVolt % 1000) / 100; // décimo
    ValAdc[1] = (mVolt % 100) / 10;   // centésimo
    ValAdc[0] = mVolt % 10;           // LSD milésimo
  }
}

// fn que atende ao callback da ISR quando RECEBE dado pela UART
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
  if (huart->Instance == USART1)
  {
    if (memcmp(BufIN, SNDERR, 4) == 0)
    {
      alarmeAtivo = true;
    }
    else if (memcmp(BufIN, SNDOK, 4) == 0)
    {
      alarmeAtivo = false;
    }

    HAL_UART_Receive_IT(huart, BufIN, sizeBuffs);
  }
}

// usa chamadas do SysTick para criar um CRONÔMETRO e disparar ADC continuamente
void HAL_SYSTICK_Callback(void)
{
  static uint16_t cntCRN = 0; // cntCRN para ajustar qdo alterar o crono
  static uint16_t cntADC = 0; // cntADC (ms) para disparar ADC
  // CRONOMETRO UP/DOWN:
  if (cntCRN >= DT_CRONO) // quando cntCRN == DT_CRONO (ms)
  {
    cntCRN = 0; // retorna cntCRN para zero
    if (MD_CRONO == 0)
    {             // MD_CRONO = 0 incrementa o cronômetro
      ++Crono[0]; // inc decimo de segundos
      if (Crono[0] > 9)
      {               // se > 9
        Crono[0] = 0; // volta p/ zero
        ++Crono[1];   // inc unidade de segundo
        if (Crono[1] > 9)
        {               // se > 9
          Crono[1] = 0; // volta p/ zero
          ++Crono[2];   // inc dezena de segundos
          if (Crono[2] > 5)
          {               // se > 5
            Crono[2] = 0; // volta p/ zero
            ++Crono[3];   // inc minutos
            if (Crono[3] > 9)
            {               // se > 9
              Crono[3] = 0; // volta p/ zero
            }
          }
        }
      }
    }
    else
    {             // MD_CRONO = 1 decrementa o cronômetro
      --Crono[0]; // dec decimo de segundos
      if (Crono[0] < 0)
      {               // se < 0
        Crono[0] = 9; // volta p/ 9
        --Crono[1];   // dec unidade de segundo
        if (Crono[1] < 0)
        {               // se < 0
          Crono[1] = 9; // volta p/ 9
          --Crono[2];   // dec dezena de segundos
          if (Crono[2] < 0)
          {               // se < 0
            Crono[2] = 5; // volta p/ 5
            --Crono[3];   // dec minutos
            if (Crono[3] < 0)
            {               // se < 0
              Crono[3] = 9; // volta p/ 9
            }
          }
        }
      }
    }
  }
  else
  {
    ++cntCRN;
  } // inc cntCRN de vezes

  if (cntADC == DT_ADC)
  {             // se já passaram cntADC ms
    cntADC = 0; // reseta contador ADC
    // dispara por software uma conversão ADC
    HAL_ADC_Start_IT(&hadc1); // dispara ADC p/ conversão por IRQ
  }
  else
  {
    ++cntADC;
  } // inc contador de tempo ADC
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
