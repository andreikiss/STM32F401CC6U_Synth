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
DMA_HandleTypeDef hdma_adc1;

I2S_HandleTypeDef hi2s2;
DMA_HandleTypeDef hdma_spi2_tx;

UART_HandleTypeDef huart1;

/* USER CODE BEGIN PV */
uint16_t audiobuff[BUFF_LEN]; // THE audio buffer
//---MIDI Interface variables
uint8_t rx_buff[3];
uint8_t MIDI_rx[3];
uint8_t cmdType=0;
uint8_t msgChannel=MIDI_CHANNEL;
uint8_t targetChannel=MIDI_CHANNEL;
uint8_t MIDInote;
uint8_t MIDIvel;

uint8_t voice[16];
uint8_t noteCount=0;
uint8_t currNote=54;//initial note value
uint8_t noteByteFlag=0;

//---pitchbend variables
uint8_t bendRange=6;
float bendFactor=1.0f;

static bool legatoOn=true;
Oscillator_t vibr_lfo;
Oscillator_t pwm_lfo;
Oscillator_t filt_lfo;
extern Oscillator_t 		op1 ;  //obsolete
extern ADSR_t amp_EG;
extern ADSR_t 			filterEG;


SynthVoice_t voices[MAX_VOICES];

// Global control parameters altered by your MIDI CCs
float global_timbre = 0.5f;
float global_color = 0.0f;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_DMA_Init(void);
static void MX_I2S2_Init(void);
static void MX_USART1_UART_Init(void);
static void MX_ADC1_Init(void);
/* USER CODE BEGIN PFP */
void procMIDI(void);
void MIDInoteOn(uint8_t note, uint8_t velocity);
void MIDInoteOff(uint8_t note);
void doPitchBnd(void);
void legatoOn_set(uint8_t val);
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
void HAL_I2S_TxHalfCpltCallback(I2S_HandleTypeDef *hi2s2) {

	make_sound((uint16_t *) audiobuff, BUFF_LEN_DIV4);

}

//The DMA output has reached the end of the buffer.  The 1st half is done loading and the DMA
//is going to start sending the 1st half of elements/values to the DAC Chip again.  While it is
//doing that we want to fill in the 2nd half again starting at 1000 elements past &audiobuff
void HAL_I2S_TxCpltCallback(I2S_HandleTypeDef *hi2s2) {
	make_sound((uint16_t *) (audiobuff + BUFF_LEN_DIV2), BUFF_LEN_DIV4);
}

//callback when a value is received at the midi port
// (the HAL_NVIC_SetPriority in HAL_UART_MspInit must be set to 0!)
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart) {

    // 1. Ignore 0xFx (System Common/Realtime) commands
    if (rx_buff[0] >= 0xF0) {
        HAL_UART_Receive_IT(&huart1, rx_buff, 1);
        return;
    }

    // 2. Save a command byte to MIDI_rx[0]
    if (rx_buff[0] & 0x80) {
        MIDI_rx[0] = rx_buff[0];
        noteByteFlag = 0; // Clear the flag
        HAL_UART_Receive_IT(&huart1, rx_buff, 1);
        return;
    }

    // 3. When we get here we are saving a note Velocity or CC value
    if (noteByteFlag) {
        noteByteFlag = 0;
        MIDI_rx[2] = rx_buff[0];

        // Re-arm interrupt BEFORE processing to prevent missing bytes
        HAL_UART_Receive_IT(&huart1, rx_buff, 1);

        // Process the complete 3-byte message
        procMIDI();
        return;
    }

    // 4. If we get here, then we must be rx'ing a MIDI note or Control Change number
    MIDI_rx[1] = rx_buff[0];
    noteByteFlag = 1; // Set flag so we stop at above evaluation
    HAL_UART_Receive_IT(&huart1, rx_buff, 1);
}




void procMIDI(void) {
	// Isolieren des Befehlstyps (obere 4 Bits, z. B. 0x90)
	  cmdType = MIDI_rx[0] & 0xF0;

	// Isolieren des Kanals (untere 4 Bits, 0 bis 15)
	  msgChannel = MIDI_rx[0] & 0x0F;
    // Wenn die Nachricht nicht für unseren eingestellten Kanal ist, ignorieren
	if (msgChannel != targetChannel) {
	      HAL_UART_Receive_IT(&huart1, rx_buff, 1);
	      return;
	}
	MIDInote = MIDI_rx[1];
	MIDIvel = MIDI_rx[2];
	// 1. Note Off via Note On mit Velocity 0
	if ((cmdType == 0x90) && (!MIDIvel)) {
	     MIDInoteOff(MIDInote);
	     HAL_UART_Receive_IT(&huart1, rx_buff, 1);
	     return;
	}


	if (cmdType == 0x80) {
		MIDInoteOff(MIDInote);
		HAL_UART_Receive_IT(&huart1, rx_buff, 1);
		return;
	}


	if (cmdType == 0x90) {
		MIDInoteOn(MIDInote, MIDIvel);
		HAL_UART_Receive_IT(&huart1, rx_buff, 1);
		return;
	}


	if (cmdType == 0xB0) {
		ProcessRXdMidiCCs();
		HAL_UART_Receive_IT(&huart1, rx_buff, 1);
		return;
	}

	if (cmdType == 0xE0) {
		doPitchBnd();
		HAL_UART_Receive_IT(&huart1, rx_buff, 1);
		return;
	}
}


//MUST CHANGE "HAL_NVIC_SetPriorityGrouping(NVIC_PRIORITYGROUP_0);"
// from <hal_msp.c> to "NVIC_PRIORITYGROUP_3" or major glitching will happen!!
void MIDInoteOn(uint8_t note, uint8_t velocity) {
    // 1. If note is already playing on a voice, ignore duplicate press
    for (int i = 0; i < MAX_VOICES; i++) {
        if (voices[i].note == note) return;
    }

    // 2. Find an empty voice slot
    for (int i = 0; i < MAX_VOICES; i++) {
        if (voices[i].note == 0) {
            voices[i].note = note;

            // Calculate and assign target voice frequency based on note number
            //float freq = 440.0f * powf(2.0f, (note - 69) / 12.0f);
            voices[i].base_frequency = 440.0f * powf(2.0f, (float)(note - 69) * 0.08333333f);

            // Initialize voice oscillator params
            voices[i].osc.freq = voices[i].base_frequency;
            voices[i].osc.amp = 1.0f; // Scale via overall volume and velocity instead
            voices[i].osc.phase = 0.0f;
            voices[i].osc.modPhase = 0.0f;
            voices[i].osc.timbre = global_timbre;
            voices[i].osc.color = global_color;

            // Exponential Velocity Scaling Curve (Natural dynamic expression)
            float vel_norm = (float)velocity / 127.0f;
            voices[i].velocity = vel_norm * vel_norm; // Squared for an authentic feel

            // Trigger this specific voice's hardware envelopes
            voices[i].amp_EG.value_ = 0.01f;
            voices[i].filterEG.value_ = 0.01f;
            ADSR_keyOn(&voices[i].amp_EG);
            ADSR_keyOn(&voices[i].filterEG);
            return;
        }
        HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13, GPIO_PIN_SET);
    }

    // 3. Simple Voice Stealing: If 4 voices are full, steal the oldest slot (voice 0)
    MIDInoteOff(voices[0].note);
    MIDInoteOn(note, velocity);
}

void MIDInoteOff(uint8_t note) {
    for (int i = 0; i < MAX_VOICES; i++) {
        if (voices[i].note == note) {
            // Put envelopes into release stage. Do NOT set voice note to 0 yet!
            // Let the audio mixing code release the slot once the envelope hits IDLE.
            ADSR_keyOff(&voices[i].amp_EG);
            ADSR_keyOff(&voices[i].filterEG);
        }
    }
    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13, GPIO_PIN_RESET);
}


void doPitchBnd(void) {

	uint16_t pBendMSB = MIDIvel;
	uint16_t pBendLSB = MIDInote;
	pBendMSB = pBendMSB << 7;
	uint16_t pBendVal = pBendMSB | pBendLSB;
	float mapPitch = pBendVal - 8192;
	float semiPitch = mapPitch / 8192;
	float adjSemiPitch = semiPitch * bendRange;
	float preBendFctr = adjSemiPitch / 12;
	bendFactor = powf(2.0, preBendFctr);

}

void legatoOn_set(uint8_t val){
  if(val>63)
  //turns legato ON
  legatoOn=true;
  else
  //turns it OFF
  legatoOn=false;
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
  MX_DMA_Init();
  MX_I2S2_Init();
  MX_USART1_UART_Init();
  MX_ADC1_Init();
  /* USER CODE BEGIN 2 */
  Synth_Init();
  HAL_I2S_Init(&hi2s2);
  HAL_I2S_Transmit_DMA(&hi2s2, (uint16_t*) &audiobuff[0], BUFF_LEN);
    //clear array value to 0
  MIDI_rx[1] = 0;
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

  /** Configure the main internal regulator output voltage
  */
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE2);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLM = 25;
  RCC_OscInitStruct.PLL.PLLN = 168;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = 4;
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
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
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

  /** Configure the global features of the ADC (Clock, Resolution, Data Alignment and number of conversion)
  */
  hadc1.Instance = ADC1;
  hadc1.Init.ClockPrescaler = ADC_CLOCK_SYNC_PCLK_DIV4;
  hadc1.Init.Resolution = ADC_RESOLUTION_12B;
  hadc1.Init.ScanConvMode = ENABLE;
  hadc1.Init.ContinuousConvMode = ENABLE;
  hadc1.Init.DiscontinuousConvMode = DISABLE;
  hadc1.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_NONE;
  hadc1.Init.ExternalTrigConv = ADC_SOFTWARE_START;
  hadc1.Init.DataAlign = ADC_DATAALIGN_RIGHT;
  hadc1.Init.NbrOfConversion = 2;
  hadc1.Init.DMAContinuousRequests = DISABLE;
  hadc1.Init.EOCSelection = ADC_EOC_SINGLE_CONV;
  if (HAL_ADC_Init(&hadc1) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure for the selected ADC regular channel its corresponding rank in the sequencer and its sample time.
  */
  sConfig.Channel = ADC_CHANNEL_0;
  sConfig.Rank = 1;
  sConfig.SamplingTime = ADC_SAMPLETIME_3CYCLES;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure for the selected ADC regular channel its corresponding rank in the sequencer and its sample time.
  */
  sConfig.Rank = 2;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN ADC1_Init 2 */

  /* USER CODE END ADC1_Init 2 */

}

/**
  * @brief I2S2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_I2S2_Init(void)
{

  /* USER CODE BEGIN I2S2_Init 0 */

  /* USER CODE END I2S2_Init 0 */

  /* USER CODE BEGIN I2S2_Init 1 */

  /* USER CODE END I2S2_Init 1 */
  hi2s2.Instance = SPI2;
  hi2s2.Init.Mode = I2S_MODE_MASTER_TX;
  hi2s2.Init.Standard = I2S_STANDARD_PHILIPS;
  hi2s2.Init.DataFormat = I2S_DATAFORMAT_16B;
  hi2s2.Init.MCLKOutput = I2S_MCLKOUTPUT_DISABLE;
  hi2s2.Init.AudioFreq = I2S_AUDIOFREQ_32K;
  hi2s2.Init.CPOL = I2S_CPOL_LOW;
  hi2s2.Init.ClockSource = I2S_CLOCK_PLL;
  hi2s2.Init.FullDuplexMode = I2S_FULLDUPLEXMODE_DISABLE;
  if (HAL_I2S_Init(&hi2s2) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN I2S2_Init 2 */

  /* USER CODE END I2S2_Init 2 */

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
  huart1.Init.BaudRate = 31250;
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
  * Enable DMA controller clock
  */
static void MX_DMA_Init(void)
{

  /* DMA controller clock enable */
  __HAL_RCC_DMA1_CLK_ENABLE();
  __HAL_RCC_DMA2_CLK_ENABLE();

  /* DMA interrupt init */
  /* DMA1_Stream4_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(DMA1_Stream4_IRQn, 13, 0);
  HAL_NVIC_EnableIRQ(DMA1_Stream4_IRQn);
  /* DMA2_Stream0_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(DMA2_Stream0_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(DMA2_Stream0_IRQn);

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
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOH_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13, GPIO_PIN_RESET);

  /*Configure GPIO pin : PC13 */
  GPIO_InitStruct.Pin = GPIO_PIN_13;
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
