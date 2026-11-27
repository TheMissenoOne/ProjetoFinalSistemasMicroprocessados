/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.h
  * @brief          : Header for main.c file.
  *                   This file contains the common defines of the application.
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2023 STMicroelectronics.
  * rev João Ranhel - 07/2026.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __MAIN_H
#define __MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "stm32f1xx_hal.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "stdint.h"                    // porque uso: uint8_t, int16_t, uint32_t
#include <string.h>                    // para criar uma string de msgs
#include <stdlib.h>                    // porque vou usar rand()
#include "funcoes_SPI_display.h"       // funções de display 7-segm e conversores
/* USER CODE END Includes */

/* Exported types ------------------------------------------------------------*/
/* USER CODE BEGIN ET */

/* USER CODE END ET */

/* Exported constants --------------------------------------------------------*/
/* USER CODE BEGIN EC */
/*  -=-=-=- Algumas definicoes desse projeto (Prof. J Ranhel):  -=-=-=-
"Erro"  requisita mudança para modo ERRO
"-00-"  comunica que não tem ERRO
~ Para nao ter que  byte por byte no buffer defini as macros seguintes:
BufOUT[0]='E'; BufOUT[1]='r'; BufOUT[2]='r'; BufOUT[3]='o'*/
#define SNDERR "Erro"                  // define a string para enviar ERRO
#define SNDOK "-00-"                   // define a string para enviar OK

/* USER CODE END EC */

/* Exported macro ------------------------------------------------------------*/
/* USER CODE BEGIN EM */

// macro = função que copia uma string (n chars) para o BufOUT[] (n items)
// char *strncpy(char *dest, const char *src, size_t n)
// copia até n chars de uma string apontada por *src para o 'dest'.
// strlen() função que calcula o tamanho da string que retorna: size_t (uint)
#define STR_BUFF(str) do { \
    const char *src = str; \
    strncpy((char *)(BufOUT), src, sizeBuffs); \
} while (0)

/* USER CODE END EM */

/* Exported functions prototypes ---------------------------------------------*/
void Error_Handler(void);

/* USER CODE BEGIN EFP */

/* USER CODE END EFP */

/* Private defines -----------------------------------------------------------*/

/* USER CODE BEGIN Private defines */

// essas macros definem kts e delays comuns solicitadas no projeto
#define DT_LEDS 150-1                  // intervalo tempo para piscar leds e buzzer
#define DT_VARRE 6                     // dt = ~7ms para multiplex display (142 vz/s)
#define DT_VER_KEYS 10-1               // dt p/ verificar teclas/botões (10ms)
// define tempos e modo do cronômetro e callback do Systick
#define MD_CRONO 0                     // modo do cronômetro = crescente
#define DT_CRONO 100-1                 // dt = 99 ms (== 100 e ajusta crono, reset p/ 00)
#define DT_ADC 250-1                   // def samples/seg (4s/s = 250ms delay)
// para funcoes_display
#define NDIGSDISP 4                    // quatro digitos nos displays
#define NUMSEGS 7                      // ligar 7 segs (leds) em cada display
#define DIG_APAGADO 0x10               // kte valor p/ apagar um dígito no display
// para debouncing
#define DT_DEBOUNCING 250-1            // delay P/ debouncing - ~250 ms (no xx_it.c)

/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
