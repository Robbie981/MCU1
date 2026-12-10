/*
 * spi_testing.c
 *
 *  Created on: Sep 21, 2026
 *      Author: robbie
 */

#include<string.h>
#include "stm32f407xx.h"

/* SPI Slave Demo Arduino Pinout
 *
 * SPI pin numbers:
 * SCK   13  // Serial Clock.
 * MISO  12  // Master In Slave Out.
 * MOSI  11  // Master Out Slave In.
 * SS    10  // Slave Select . Arduino SPI pins respond only if SS pulled low by the master
 *
 */


void delay(void)
{
	for(uint32_t i = 0 ; i < 500000 ; i ++);
}


/*
 * Init the following GPIO pins to behave as SPI2 pins
 *
 * PB14 --> SPI2_MISO (not used)
 * PB15 --> SPI2_MOSI
 * PB13 -> SPI2_SCLK
 * PB12 --> SPI2_NSS
 * ALT function mode : 5
 */
void SPI2_GPIO_Init(void)
{
	GPIO_Handle_t spiPins;

	spiPins.pGPIOx = GPIOB;
	spiPins.GPIO_PinConfig.GPIO_PinAltFunMode = 5; // set alt function to 5 for SPI2 peripheral
	spiPins.GPIO_PinConfig.GPIO_PinMode = GPIO_MODE_ALTFN; // set as alt function mode
	spiPins.GPIO_PinConfig.GPIO_PinOPType = GPIO_OP_TYPE_PP; // push pull for spi
	spiPins.GPIO_PinConfig.GPIO_PinPuPdControl = GPIO_NO_PUPD; // no pull up pull down
	spiPins.GPIO_PinConfig.GPIO_PinSpeed = GPIO_SPEED_FAST; // doesn't really matter what speed

	// PB15 --> SPI2_MOSI
	spiPins.GPIO_PinConfig.GPIO_PinNumber = GPIO_PIN_NO_15;
	GPIO_Init(&spiPins);

	// PB13 -> SPI2_SCLK
	spiPins.GPIO_PinConfig.GPIO_PinNumber = GPIO_PIN_NO_13;
	GPIO_Init(&spiPins);

	// PB12 -> SPI2_NSS
	spiPins.GPIO_PinConfig.GPIO_PinNumber = GPIO_PIN_NO_12;
	GPIO_Init(&spiPins);
}


void SPI2_Peri_Init(void)
{
	SPI_Handle_t SPI2handle;

	SPI2handle.pSPIx = SPI2;
	SPI2handle.SPIConfig.SPI_BusConfig = SPI_BUS_CONFIG_FD;
	SPI2handle.SPIConfig.SPI_DeviceMode = SPI_DEVICE_MODE_MASTER;
	SPI2handle.SPIConfig.SPI_SclkSpeed = SPI_SCLK_SPEED_DIV8;
	SPI2handle.SPIConfig.SPI_DFF = SPI_DFF_8BITS;
	SPI2handle.SPIConfig.SPI_CPOL = SPI_CPOL_LOW;
	SPI2handle.SPIConfig.SPI_CPHA = SPI_CPHA_LOW;
	SPI2handle.SPIConfig.SPI_SSM = SPI_SSM_DI; //Hardware slave management enabled for NSS pin

	SPI_Init(&SPI2handle);
}


void GPIO_ButtonInit(void)
{
	GPIO_Handle_t GPIOBtn;

	GPIOBtn.pGPIOx = GPIOA;
	GPIOBtn.GPIO_PinConfig.GPIO_PinNumber = GPIO_PIN_NO_0;
	GPIOBtn.GPIO_PinConfig.GPIO_PinMode = GPIO_MODE_IN;
	GPIOBtn.GPIO_PinConfig.GPIO_PinSpeed = GPIO_SPEED_FAST;
	GPIOBtn.GPIO_PinConfig.GPIO_PinPuPdControl = GPIO_NO_PUPD;

	GPIO_Init(&GPIOBtn);

}

int main(void)
{
	char user_data[] = "Hello World";

	// Initialize user button to test SPI send/receive
	GPIO_ButtonInit();

	//This function is used to initialize the GPIO pins to behave as SPI2 pins
	SPI2_GPIO_Init();

	//This function is used to initialize the SPI2 peripheral parameters
	SPI2_Peri_Init();

	/*
	 * This function sets the Slave Select output as enabled, which allows hardware to automatically manage NSS pin
	 * When SPE (spi enable) is 1, NSS pin will be pulled to low
	 * When SPE is 0, NSS pin will be high
	*/
	SPI_SSOEConfig(SPI2, ENABLE);

	// Wait for user button input before send or receive data
	while (1)
	{
		while (!GPIO_ReadFromInputPin(GPIOA, GPIO_PIN_NO_0));

		delay();

		SPI_PeripheralControl(SPI2, ENABLE);

		// First send slave how many number of bytes we are sending, then send actual data (required by Arduino sketch)
		uint8_t data_len = strlen(user_data);
		SPI_SendData(SPI2, &data_len, 1);
		SPI_SendData(SPI2, (uint8_t*) user_data, strlen(user_data));

		while (SPI_GetFlagStatus(SPI2, SPI_BUSY_FLAG_MASK));

		SPI_PeripheralControl(SPI2, DISABLE);
	}

    return 0;
}
