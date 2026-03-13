/*
 * Senser_interface.c
 *
 *  Created on: Jan 5, 2024
 *      Author: fervi
 */
#include "Senser_interface.h"

#define SAMPLE_COUNT 8
#define SET_COUNT 5
#define NUM_READINGS 5

extern TIM_HandleTypeDef htim2;

//<--------------Hydrostatic Transimit level ------------>
#define fact_val 3.3
#define fact_val_addr *((uint16_t *)0x1FFF75AA)

//extern TIM_HandleTypeDef htim2;

float Distance;
float Duty;
uint32_t ICValue;
uint32_t TIM2ClockFrequency;
float TOTAL = 0;
float LS = 0;
//<------------Hydrostatic Transimit level--------------->

uint32_t ic_val1 = 0;
uint32_t ic_val2 = 0;
uint32_t diff = 0;
uint8_t is_first_capture = 0;
float distance = 0.0;
uint32_t time_diff = 0;
volatile uint8_t capture_done = 0;

float distance_samples[SAMPLE_COUNT] = { 0 };

float readings[NUM_READINGS] = { 0 };
float filtered_readings[NUM_READINGS];

float calculate_mean(float readings[], uint8_t size);
float calculate_std_dev(float readings[], uint8_t size, float mean);
uint8_t filter_outliers(float readings[], uint8_t size, float mean,
		float std_dev, float filtered_readings[]);
float calculate_median(float filtered_readings[], uint8_t size);
//void calculate_variation(float samples[], size_t size);
int compare_floats(const void *a, const void *b);
static float Get_Distance(void);
void Sort_Samples(float *samples, uint8_t count);

//Sensor ADC Function
static void ADC_setting_Init(void);
static void ADC_Vref_init();
static float Get_VerfValue();
void FLoRa_ADC_sensor_init();
static void ADC_Hydro_init();
static float GetHydroVolt(float Vdd);

int calculate_variation(float samples[], size_t size);

void Sensor_Read(uint8_t *Data,DeviceParameters *DeviceVariablePtr) {
//	DeviceParameters *DataPar_flashptr = (DeviceParameters*) (DataParFLASH_BASE);
	printf("\t\t---Reading Sensor---\n");


	GFS_0_0_TU_Struct *APP_Pay = (GFS_0_0_TU_Struct*) Data;
	APP_Pay->Flag1 = 0;// Sensor is Off
	if (0)
	{
		APP_Pay->Flag1 = 1;//Sensor is ON
		printf("Enable the Ultra sensor\n");
		HAL_GPIO_WritePin(UltrasonicSW_GPIO_Port, UltrasonicSW_Pin, GPIO_PIN_SET);//Ultrasonic ON
		HAL_Delay(1000);
		for (uint8_t count = 0; count < SET_COUNT; count++) {

			memset(distance_samples, 0, sizeof(distance_samples));
			for (uint8_t id = 0; id < SAMPLE_COUNT; id++) {
				distance_samples[id] = Get_Distance();
			}
			// Sort the distance samples
			Sort_Samples(distance_samples, SAMPLE_COUNT);

			uint8_t check = calculate_variation(distance_samples, SAMPLE_COUNT);
			if(!check)
			{
				APP_Pay->Flag1 = 2;//Sensor data is not valid
			}

			// Step 2: Calculate middle indices
			size_t mid_start = SAMPLE_COUNT / 2 - 5; // Start of the subset
			size_t mid_end = SAMPLE_COUNT / 2 + 4;  // End of the subset

			// Adjust for edge cases
			if (mid_start >= SAMPLE_COUNT)
				mid_start = 0;
			if (mid_end >= SAMPLE_COUNT)
				mid_end = SAMPLE_COUNT - 1;

			float sum = 0.0;
			for (size_t i = mid_start; i <= mid_end; i++) {
				sum += distance_samples[i];
			}
			float average = sum / (mid_end - mid_start + 1);
			APP_Pay->Sensor2 = (uint16_t) round(average);

			printf("water level height %u, Tank height %u\n", APP_Pay->Sensor2,DeviceVariablePtr->data1);

			if((DeviceVariablePtr->data1 > average)||(DeviceVariablePtr->data1==0))
			{

				APP_Pay->Sensor2 = (DeviceVariablePtr->data1!=0)?(DeviceVariablePtr->data1 - APP_Pay->Sensor2):APP_Pay->Sensor2;
				printf("water level depth %u\n", APP_Pay->Sensor2);
				break;
			}
			else
			{
				APP_Pay->Flag1 = check?3:2;//3 Sensor data is not in range
			}


		}
		HAL_GPIO_WritePin(UltrasonicSW_GPIO_Port, UltrasonicSW_Pin, GPIO_PIN_RESET);//OFF Ultrasonic
		printf("Disable the Ultasonic sensor\n");
	}


	printf("Enable the Hydro sensor\n");
	HAL_GPIO_WritePin(BoostSW_GPIO_Port, BoostSW_Pin, GPIO_PIN_SET);//Hydro ON
	HAL_Delay(250);

	ADC_setting_Init();
	ADC_Vref_init();

	float Vref = Get_VerfValue();

	float Sensor_Output_Voltage = GetHydroVolt(Vref);
	float current = (Sensor_Output_Voltage / 160) * 1000.0;
	HAL_GPIO_WritePin(BoostSW_GPIO_Port, BoostSW_Pin, GPIO_PIN_RESET);//OFF Hydro
	printf("disable the Hydro sensor\n");
	printf("Lg:- Actual current:%0.2f \n", current);
	// Convert current to flow rate (0.00-5.00 m3/hr)
	if((current < 4)&& (current > 2.9))
	{
		printf("\n\t\tWater is Low\n");
		current= 4.01;
	}
	float Level = ((current - 4) / 16.0) * 10.0; // 4-20 mA maps to 0-5 m3/hr

	Vref = Vref * 100;
	APP_Pay->Fport = 0;
	APP_Pay->Sensor1 = Level*1000.0;
	if(current < 2.9)
	{
		APP_Pay->Sensor1 = 0;
		printf("\n\t\tHydro Static sensor disconnected\n");
	}
	printf("Lg:-current:%0.2f Water Level:%f\n", current, APP_Pay->Sensor1);

	APP_Pay->BatVal1 = (uint16_t) round(Vref);

	//<------------------------Hydrostatic Level Transmitter End------------------------------------------->



}

float Get_Distance(void) {
	is_first_capture = 0;
	capture_done = 0;
	distance = 0;  // Clear the distance for each reading
	HAL_TIM_IC_Start_IT(&htim2, TIM_CHANNEL_1);
	uint32_t TimeIn = HAL_GetTick();
	while (!capture_done)  // Wait until capture is done
	{
		if ((HAL_GetTick() - TimeIn) > 1000) {
			break;
		}
	}
	HAL_TIM_IC_Stop_IT(&htim2, TIM_CHANNEL_1);
	return distance;  // Return the measured distance in millimeters
}

void HAL_TIM_IC_CaptureCallback(TIM_HandleTypeDef *htim) {
	if (htim->Instance == TIM2 && htim->Channel == HAL_TIM_ACTIVE_CHANNEL_1) {
		if (is_first_capture == 0) {
			ic_val1 = HAL_TIM_ReadCapturedValue(htim, TIM_CHANNEL_1); // Read the first value
			is_first_capture = 1;  // Set the first capture flag
			__HAL_TIM_SET_CAPTUREPOLARITY(htim, TIM_CHANNEL_1,
					TIM_INPUTCHANNELPOLARITY_FALLING); // Switch to falling edge
		} else {
			ic_val2 = HAL_TIM_ReadCapturedValue(htim, TIM_CHANNEL_1); // Read the second value
			if (ic_val2 > ic_val1) {
				diff = ic_val2 - ic_val1;  // Calculate the difference
			} else if (ic_val1 > ic_val2) {
				diff = (0xFFFF - ic_val1) + ic_val2; // Calculate the difference with overflow
			}
			time_diff = diff;  // Time difference in microseconds
			distance = (float) diff;  // Distance in millimeters
			is_first_capture = 0;  // Reset the first capture flag
			capture_done = 1;  // Set capture done flag
			__HAL_TIM_SET_CAPTUREPOLARITY(htim, TIM_CHANNEL_1,
					TIM_INPUTCHANNELPOLARITY_RISING); // Switch back to rising edge
		}
	}
}

void Sort_Samples(float *samples, uint8_t count) {
	for (uint8_t i = 0; i < count - 1; i++) {
		for (uint8_t j = 0; j < count - i - 1; j++) {
			if (samples[j] > samples[j + 1]) {
				float temp = samples[j];
				samples[j] = samples[j + 1];
				samples[j + 1] = temp;
			}
		}
	}
}

// Function to calculate the mean
float calculate_mean(float readings[], uint8_t size) {
	float sum = 0;
	for (uint8_t i = 0; i < size; i++) {
		sum += readings[i];
	}
	return sum / size;
}

// Function to calculate the standard deviation
float calculate_std_dev(float readings[], uint8_t size, float mean) {
	float sum = 0;
	for (uint8_t i = 0; i < size; i++) {
		sum += powf(readings[i] - mean, 2);
	}
	return sqrtf(sum / size);
}

// Function to filter out outliers using 2 * standard deviation method
uint8_t filter_outliers(float readings[], uint8_t size, float mean,
		float std_dev, float filtered_readings[]) {
	float lower_bound = mean - 2 * std_dev;
	float upper_bound = mean + 2 * std_dev;
	uint8_t filtered_size = 0;

	for (uint8_t i = 0; i < size; i++) {
		if (readings[i] >= lower_bound && readings[i] <= upper_bound) {
			filtered_readings[filtered_size++] = readings[i];
		}
	}
	return filtered_size;
}

// Function to calculate the median
float calculate_median(float filtered_readings[], uint8_t size) {
	// Sort the filtered readings
	for (uint8_t i = 0; i < size - 1; i++) {
		for (uint8_t j = i + 1; j < size; j++) {
			if (filtered_readings[i] > filtered_readings[j]) {
				float temp = filtered_readings[i];
				filtered_readings[i] = filtered_readings[j];
				filtered_readings[j] = temp;
			}
		}
	}
	// If size is odd, return the middle element
	if (size % 2 == 1) {
		return filtered_readings[size / 2];
	} else {
		// If even, return the average of the two middle elements
		return (filtered_readings[size / 2 - 1] + filtered_readings[size / 2])
				/ 2.0;
	}
}

//<!------------------------06/01/25---------------------------------------->
// Function to compare two floats for qsort
int compare_floats(const void *a, const void *b) {
	float fa = *(const float*) a;
	float fb = *(const float*) b;
	return (fa > fb) - (fa < fb); // Ascending order
}

//// Function to calculate and validate variation
int calculate_variation(float samples[], size_t size) {
	if (size < 2) {
		printf("Array size is too small.\n");
		return 0;
	}

	// Step 2: Calculate middle indices
	size_t mid_start = size / 2 - 5; // Start of the subset
	size_t mid_end = size / 2 + 4;  // End of the subset

	// Adjust for edge cases
	if (mid_start >= size)
		mid_start = 0;
	if (mid_end >= size)
		mid_end = size - 1;

	float value_start = samples[mid_start];
	float value_end = samples[mid_end];

	// Step 3: Calculate the variation
	float variation = value_end - value_start;

	// Step 4: Check if the variation is within ±200
	if (fabs(variation) <= 200.0) {
		printf(
				"Variation is within acceptable range: %.2f (between %.2f and %.2f)\n",
				variation, value_start, value_end);
		return 1;
	} else {
		printf("Variation out of range: %.2f (between %.2f and %.2f)\n",
				variation, value_start, value_end);
		return 0;
	}
}

//<!------------------------06/01/25---------------------------------------->

//Sensor Data function
/**
 * @brief ADC Initialization Function
 * @param None
 * @retval None
 */
static void ADC_setting_Init(void) {

	/* USER CODE BEGIN ADC_Init 0 */

	/* USER CODE END ADC_Init 0 */

	/* USER CODE BEGIN ADC_Init 1 */

	/* USER CODE END ADC_Init 1 */

	/** Configure the global features of the ADC (Clock, Resolution, Data Alignment and number of conversion)
	 */
	hadc.Instance = ADC;
	hadc.Init.ClockPrescaler = ADC_CLOCK_SYNC_PCLK_DIV1;
	hadc.Init.Resolution = ADC_RESOLUTION_12B;
	hadc.Init.DataAlign = ADC_DATAALIGN_RIGHT;
	hadc.Init.ScanConvMode = ADC_SCAN_DISABLE;
	hadc.Init.EOCSelection = ADC_EOC_SINGLE_CONV;
	hadc.Init.LowPowerAutoWait = DISABLE;
	hadc.Init.LowPowerAutoPowerOff = DISABLE;
	hadc.Init.ContinuousConvMode = DISABLE;
	hadc.Init.NbrOfConversion = 1;
	hadc.Init.DiscontinuousConvMode = DISABLE;
	hadc.Init.ExternalTrigConv = ADC_SOFTWARE_START;
	hadc.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_NONE;
	hadc.Init.DMAContinuousRequests = DISABLE;
	hadc.Init.Overrun = ADC_OVR_DATA_PRESERVED;
	hadc.Init.SamplingTimeCommon1 = ADC_SAMPLETIME_160CYCLES_5;
	hadc.Init.SamplingTimeCommon2 = ADC_SAMPLETIME_1CYCLE_5;
	hadc.Init.OversamplingMode = DISABLE;
	hadc.Init.TriggerFrequencyMode = ADC_TRIGGER_FREQ_HIGH;
	if (HAL_ADC_Init(&hadc) != HAL_OK) {
		Error_Handler();
	}

	/** Configure Regular Channel
	 */
//     sConfig.Channel = ADC_CHANNEL_VREFINT;
//     sConfig.Rank = ADC_REGULAR_RANK_1;
//     sConfig.SamplingTime = ADC_SAMPLINGTIME_COMMON_1;
//     if (HAL_ADC_ConfigChannel(&hadc, &sConfig) != HAL_OK) {
//         Error_Handler();
//     }
	/* USER CODE BEGIN ADC_Init 2 */

	/* USER CODE END ADC_Init 2 */
}

/**
 * @brief Enable ADC Vref Channel
 *
 * @param None
 * @retval None
 */
static void ADC_Vref_init() {
	// Configure ADC channel for VREFINT measurement

	// Prepare ADC channel configuration structure
	ADC_ChannelConfTypeDef sConfig;
	sConfig.Channel = ADC_CHANNEL_VREFINT;  // Select VREFINT as the ADC channel
	sConfig.Rank = ADC_REGULAR_RANK_1;        // Specify the rank of the channel
	sConfig.SamplingTime = ADC_SAMPLINGTIME_COMMON_1; // Set the sampling time for the channel

	// Configure ADC channel with the specified settings
	if (HAL_ADC_ConfigChannel(&hadc, &sConfig) != HAL_OK) {
		// Handle configuration error (you may define an Error_Handler() function)
		Error_Handler();
	}
	// The ADC is now configured to measure the internal reference voltage (VREFINT)
}

static void ADC_Hydro_init() {
	// Configure ADC channel for sensor measurement

	// Prepare ADC channel configuration structure
	ADC_ChannelConfTypeDef sConfig;
	sConfig.Channel = ADC_CHANNEL_2; // Select the appropriate ADC channel (e.g., ADC_CHANNEL_2)
	sConfig.Rank = ADC_REGULAR_RANK_1;        // Specify the rank of the channel
	sConfig.SamplingTime = ADC_SAMPLINGTIME_COMMON_1; // Set the sampling time for the channel

	// Configure ADC channel with the specified settings
	if (HAL_ADC_ConfigChannel(&hadc, &sConfig) != HAL_OK) {
		// Handle configuration error (you may define an Error_Handler() function)
		Error_Handler();
	}

	// The ADC channel is now configured for sensor measurement
}

/**
 * @brief Read the +Vref which is equal to VDD
 * @param None
 * @retval None
 */
static float Get_VerfValue() {
	ADC_Vref_init();
	HAL_Delay(100);
	HAL_ADCEx_Calibration_Start(&hadc);
	HAL_Delay(10);
	uint8_t var = 0;
	double ADCsum = 0, Adcval = 0;

	for (var = 0; var < 5; var++) {
		HAL_ADC_Start(&hadc);
		HAL_ADC_PollForConversion(&hadc, 100);
		Adcval = HAL_ADC_GetValue(&hadc);
		ADCsum += Adcval;
		HAL_ADC_Stop(&hadc);
		int id = 0;
		while (id < 30)
			id++;
	}

	ADCsum = 0;
	for (var = 0; var < 10; var++) {
		HAL_ADC_Start(&hadc);
		HAL_ADC_PollForConversion(&hadc, 100);
		Adcval = HAL_ADC_GetValue(&hadc);
		ADCsum += Adcval;
		HAL_ADC_Stop(&hadc);
		int id = 0;
		while (id < 30)
			id++;
	}

	Adcval = ADCsum / var;
	float Voltage = (fact_val * (fact_val_addr)) / (float) Adcval;
	printf("Lg:-Vref = %f\n", Voltage);
	return Voltage;
}

/**
 * @brief Read the ADC sensor value
 * @param None
 * @retval None
 */
static float GetHydroVolt(float Vdd) {
	ADC_Hydro_init();
	HAL_Delay(100);
	HAL_ADCEx_Calibration_Start(&hadc);
	HAL_Delay(100);

	uint16_t var = 0, NoOfSample = 500;
	uint16_t ADCHOLDSample[NoOfSample];
	double ADCsum = 0;
	memset(ADCHOLDSample, 0, sizeof(ADCHOLDSample));

	for (var = 0; var < NoOfSample; var++) {
		HAL_ADC_Start(&hadc);
		HAL_ADC_PollForConversion(&hadc, 100);
		ADCHOLDSample[var] = HAL_ADC_GetValue(&hadc);

		//      ADCsum += hal_Adc;
		HAL_ADC_Stop(&hadc);
		int id = 0;
		while (id < 30)
			id++;
	}

	for (uint16_t i = 0; i < NoOfSample; i++) {
		for (uint16_t j = i + 1; j < NoOfSample; j++) {
			if (ADCHOLDSample[i] > ADCHOLDSample[j]) {
				uint16_t a = ADCHOLDSample[i];
				ADCHOLDSample[i] = ADCHOLDSample[j];
				ADCHOLDSample[j] = a;
			}
		}
	}

	ADCsum = 0;
	uint16_t Count = 1;
	for (uint16_t i = 101; i < 400; i++) {
		ADCsum += ADCHOLDSample[i];
		Count++;
	}

	double Adcval = ADCsum / Count;
	//Adcval=HAL_ADC_GetValue(&hadc);

	Adcval = (Adcval * (Vdd)) / 4095.0;
	printf("Lg:-Vbat sample %f\r\n", Adcval);
//    Adcval = Adcval * VbatVoltage_K;
	printf("Lg:-Vbat At V-d %f\r\n", Adcval);
	return Adcval;
}

/**
 * @brief Get the 32 bytes  payload
 * @param pointer of uint8_t of length 32 bytes
 * @retval None
 */
