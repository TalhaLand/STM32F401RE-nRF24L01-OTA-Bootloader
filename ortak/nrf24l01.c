#include "nrf24l01.h"



void nrf_init(nrf_t *nrf, tx_rx_mode_select mode,  uint8_t rf_ch_Mhz_value)
{

	nrf->rf_channel_setting_value = rf_ch_Mhz_value;

	CE_low();

	HAL_Delay(375);

	nrf_config_settings(nrf, mode);

	enable_rx_adresses(nrf);

	setup_of_automatic_Retransmission(nrf);

	rf_ch_config(nrf, rf_ch_Mhz_value);

	rf_setup(nrf);

	status_clear(nrf, clear_all);

	feature_and_avtivite(nrf);

	enable_Dynamic_PayLoad(nrf);
	char buf[64];
	sprintf(buf, "CONFIG:%02X FEATURE:%02X DYNPD:%02X\r\n",
	        nrf->config_sec_tx, nrf->feature_value, nrf->en_dynamic_sec);
	HAL_UART_Transmit(uart, (uint8_t*)buf, strlen(buf), 100);
	HAL_Delay(10);

}


void nrf_config_settings(nrf_t *nrf , tx_rx_mode_select mode)
{

	uint8_t config_address = (W_REGISTER | config);
	uint8_t mode_address[2];

	switch (mode)
	{
		case tx_mode:
			CSN_low();
			mode_address[0] = config_address;
			mode_address[1] = 0x7E;

			HAL_SPI_Transmit(nrf->hspi, mode_address, 2, 100);

			CSN_High();



			CSN_low();
			mode_address[0] = config;

			HAL_SPI_Transmit(nrf->hspi, &mode_address[0], 1, 100);
			HAL_SPI_Receive(nrf->hspi, &nrf->config_sec_tx, 1, 100);

			HAL_Delay(200);
			CSN_High();

			break;


		case rx_mode:

			CSN_low();
			mode_address[0] = config_address;
			mode_address[1] = 0x7F;
			HAL_SPI_Transmit(nrf->hspi, mode_address, 2, 100);

			CSN_High();



			CSN_low();
			mode_address[0] = config;
			HAL_SPI_Transmit(nrf->hspi, &mode_address[0], 1, 100);
			HAL_SPI_Receive(nrf->hspi, &nrf->config_sec_rx, 1, 100);

			CSN_High();



		break;

		default:
			break;
	}

}

void mod_sec(nrf_t *nrf ,  tx_rx_mode_select mode)
{
	uint8_t gidecek_adres[2];

	switch (mode) {
		case tx_mode:
			gidecek_adres[0] = (config | W_REGISTER);
			gidecek_adres[1] = 0x7E;
			CE_low();
			CSN_low();
			HAL_SPI_Transmit(nrf->hspi, gidecek_adres, 2, 100);
			CSN_High();

			CE_High();
			HAL_Delay(3);
			break;

		case rx_mode:
			gidecek_adres[0] = (config | W_REGISTER);
			gidecek_adres[1] = 0x7F;
			CE_low();
			CSN_low();
			HAL_SPI_Transmit(nrf->hspi, gidecek_adres, 2, 100);
			CSN_High();
			CE_High();
			HAL_Delay(3);
			break;
		default:
			break;
	}
}

void enable_rx_adresses(nrf_t *nrf)
{
		uint8_t gidecek_adres[2] = {W_REGISTER | Enabled_RX_Addresses , 0x3F};

		CSN_low();
		HAL_SPI_Transmit(nrf->hspi, gidecek_adres, 2, 100);
		CSN_High();

		gidecek_adres[0] = Enabled_RX_Addresses;

		CSN_low();
		HAL_SPI_Transmit(nrf->hspi, &gidecek_adres[0], 1, 100);
		HAL_SPI_Receive(nrf->hspi, &nrf->En_rx_add_sec, 1, 100);
		CSN_High();

}

void setup_of_automatic_Retransmission(nrf_t *nrf)
{
	uint8_t gidecek_adres[2] = { W_REGISTER | Setup_of_Automatic_Retransmission , 0xFF};

	CSN_low();
	HAL_SPI_Transmit(nrf->hspi, gidecek_adres, 2, 100);
	CSN_High();


	gidecek_adres[0] = Setup_of_Automatic_Retransmission;

	CSN_low();
	HAL_SPI_Transmit(nrf->hspi, &gidecek_adres[0], 1, 100);
	HAL_SPI_Receive(nrf->hspi, &nrf->setup_of_auto_Retx, 1, 100);
	CSN_High();



}


void rf_ch_config(nrf_t *nrf, uint8_t rf_ch)
{
	uint8_t gidecek_adres[2] = { W_REGISTER | RF_CH , rf_ch};


	CSN_low();
	HAL_SPI_Transmit(nrf->hspi, gidecek_adres, 2, 100);
	CSN_High();

	gidecek_adres[0] = RF_CH;

	CSN_low();
	HAL_SPI_Transmit(nrf->hspi, &gidecek_adres[0], 1, 100);
	HAL_SPI_Receive(nrf->hspi, &nrf->rf_ch_sec, 1, 100);
	CSN_High();


}


void rf_setup(nrf_t *nrf)
{

	uint8_t gidecek_adres[2] = { W_REGISTER | RF_SETUP , 0x07};


	CSN_low();
	HAL_SPI_Transmit(nrf->hspi, gidecek_adres, 2, 100);
	CSN_High();

	gidecek_adres[0] = RF_SETUP;

	CSN_low();
	HAL_SPI_Transmit(nrf->hspi, &gidecek_adres[0], 1, 100);
	HAL_SPI_Receive(nrf->hspi, &nrf->rf_setup_sec, 1, 100);
	CSN_High();


}

void status(nrf_t *nrf)
{
	uint8_t gidecek_adres = STATUS;

	CSN_low();
	HAL_SPI_TransmitReceive(nrf->hspi, &gidecek_adres, &nrf->status, 1, 100);
	CSN_High();
}

void status_clear(nrf_t *nrf, status_clear_t status_clear)
{

	uint8_t clear_mode[2];

	clear_mode[0] =  (W_REGISTER | 0x07);

	switch (status_clear)
	{
		case RX_DR_clear:
			clear_mode[1] = 0x40;
			CSN_low();
			HAL_SPI_Transmit(nrf->hspi, clear_mode, 2, 100);
			CSN_High();

			status(nrf);


			break;

		case TX_DS_clear:
			clear_mode[1] = 0x20;
			CSN_low();
			HAL_SPI_Transmit(nrf->hspi, clear_mode, 2, 100);
			CSN_High();

			status(nrf);


			break;

		case MAX_RT_clear:
			clear_mode[1] = 0x10;
			CSN_low();
			HAL_SPI_Transmit(nrf->hspi, clear_mode, 2, 100);
			CSN_High();

			status(nrf);


			break;

		case clear_all:
			clear_mode[1] = 0x70;
			CSN_low();
			HAL_SPI_Transmit(nrf->hspi, clear_mode, 2, 100);
			CSN_High();

			status(nrf);

			break;

		default:
			break;
	}


}


void fifo_status_t(nrf_t *nrf)
{

	uint8_t giden_veri[2];

	giden_veri[0] = FIFO_STATUS;

	CSN_low();
	HAL_SPI_Transmit(nrf->hspi, &giden_veri[0] , 1, 100);
	HAL_SPI_Receive(nrf->hspi, &nrf->fifo_status_value, 1, 100);
	CSN_High();

}



void feature_and_avtivite(nrf_t *nrf)
{
	uint8_t giden_veri[2];


	giden_veri[0] = (W_REGISTER | FEATURE);
	giden_veri[1] = 0x07;
	CSN_low();
	HAL_SPI_Transmit(nrf->hspi, giden_veri, 2, 100);
	CSN_High();

	giden_veri[0] = FEATURE;
	CSN_low();
	HAL_SPI_Transmit(nrf->hspi, &giden_veri[0], 1, 100);
	HAL_SPI_Receive(nrf->hspi, &nrf->feature_value, 1, 100);
	CSN_High();

	if (nrf->feature_value != 0x07)
	{
		giden_veri[0] = ACTIVATE;
		giden_veri[1] = 0x73;
		CSN_low();
		HAL_SPI_Transmit(nrf->hspi, giden_veri, 2, 100);
		CSN_High();

		giden_veri[0] = (W_REGISTER | FEATURE);
		giden_veri[1] = 0x07;
		CSN_low();
		HAL_SPI_Transmit(nrf->hspi, giden_veri, 2, 100);
		CSN_High();

		giden_veri[0] = FEATURE;
		CSN_low();
		HAL_SPI_Transmit(nrf->hspi, &giden_veri[0], 1, 100);
		HAL_SPI_Receive(nrf->hspi, &nrf->feature_value, 1, 100);
		CSN_High();
	}
}

void enable_Dynamic_PayLoad(nrf_t *nrf)
{
	uint8_t gidecek_Veri[2] = {W_REGISTER | Enable_dynamic_payload_length , 0x3f};

	CSN_low();
	HAL_SPI_Transmit(nrf->hspi, gidecek_Veri, 2, 100);
	CSN_High();

	gidecek_Veri[0] = Enable_dynamic_payload_length;

	CSN_low();
	HAL_SPI_Transmit(nrf->hspi, &gidecek_Veri[0], 1, 100);
	HAL_SPI_Receive(nrf->hspi, &nrf->en_dynamic_sec, 1, 100);
	CSN_High();


}



uint8_t send_data(nrf_t *nrf, uint8_t *message, uint8_t lenght)
{

	if(lenght == 0)
	{
		CE_low();
		return 0;
	}
	if(lenght > yazma_boyut)
	{

		CE_low();
		return 0;
	}

	status_clear(nrf, clear_all);

	clear_Tx_fifo(nrf);

	rf_channel_control(nrf);

	uint8_t gidecek_veri = W_TX_PAYLOAD;

		CE_High();

		CSN_low();
		HAL_SPI_Transmit(nrf->hspi, &gidecek_veri, 1 , 100);
		HAL_SPI_Transmit(nrf->hspi, message, lenght, 100);
		CSN_High();

		uint32_t gecici_zaman = HAL_GetTick();

		while((HAL_GetTick() - gecici_zaman < 100) && ((nrf->status & (1<<5)) == 0) && ((nrf->status & (1<<4)) == 0))
		{

			status(nrf);
			HAL_Delay(1);

		}

		CE_low();

		fifo_status_t(nrf);



		if((nrf->status & (1 << 4)))
		{

			status_clear(nrf, MAX_RT_clear);
			return 0;
		}
		if((nrf->status & (1 << 5)))
		{

			status_clear(nrf, TX_DS_clear);
			return 1;
		}

		return 0;

}

void clear_Tx_fifo(nrf_t *nrf)
{
	uint8_t gidecek_Veri = FLUSH_TX;

	CSN_low();

	HAL_SPI_TransmitReceive(nrf->hspi, &gidecek_Veri, &nrf->tx_fifo_celar_status, 1, 100);

	CSN_High();

}


uint8_t receive_Data(nrf_t *nrf)
{

	rf_channel_control(nrf);

	status(nrf);
	fifo_status_t(nrf);

	CE_High();


	if(((nrf->fifo_status_value & 1) != 1) || ((nrf->status & (1<<6)) != 0))
	{

		status_clear(nrf, RX_DR_clear);


		uint8_t gidecek_veri[2] = {read_rx_payload_widht , 0xff};
		uint8_t gelen_Veri[2];


		CSN_low();

		HAL_SPI_TransmitReceive(nrf->hspi, gidecek_veri, gelen_Veri, 2, 100);

		nrf->status 			= gelen_Veri[0];
		nrf->receve_Data_lenght = gelen_Veri[1];

		CSN_High();

		gidecek_veri[0] = R_RX_PAYLOAD;

		if(nrf->receve_Data_lenght <= 32 && nrf->receve_Data_lenght > 0)
		{
			CSN_low();
			HAL_SPI_Transmit(nrf->hspi, &gidecek_veri[0], 1, 100);
			HAL_SPI_Receive(nrf->hspi, nrf->receive_data, nrf->receve_Data_lenght, 100);
			CSN_High();
			fifo_status_t(nrf);

			return 1;

		}
		else if(nrf->receve_Data_lenght == 0)
		{


			return 2;
		}
		else
		{

			clear_rx_fifo(nrf);
			return 3;

		}

	}
	else
	{

		return 0;
	}
}


void clear_rx_fifo(nrf_t *nrf)
{

	uint8_t rx_fifo_delete = FLUSH_RX;

	CSN_low();
	HAL_SPI_Transmit(nrf->hspi, &rx_fifo_delete, 1, 100);
	CSN_High();
}

void rf_channel_control(nrf_t *nrf)
{
	uint8_t gidecek_adres = RF_CH;
	uint8_t gidecek_adres2 = RF_SETUP ;
	uint8_t gecici;

	CSN_low();
	HAL_SPI_Transmit(nrf->hspi, &gidecek_adres, 1, 100);
	HAL_SPI_Receive(nrf->hspi, &nrf->rf_ch_sec, 1, 100);
	CSN_High();

	CSN_low();
	HAL_SPI_Transmit(nrf->hspi, &gidecek_adres2, 1, 100);
	HAL_SPI_Receive(nrf->hspi, &gecici, 1, 100);
	CSN_High();

	if(nrf->rf_ch_sec != nrf->rf_channel_setting_value)
	{
		CE_low();
		HAL_UART_Transmit(uart, (uint8_t*)"rf_ch Mhz ayarlarinda hata, duzeltiliyor\r\n", strlen("rf_ch Mhz ayarlarinda hata, duzeltiliyor\r\n"), 100);
		rf_ch_config(nrf, nrf->rf_channel_setting_value);
		CE_High();
	}

	if(gecici != nrf->rf_setup_sec)
	{
		CE_low();
		HAL_UART_Transmit(uart, (uint8_t*)"rf_setup Mhz ayarlarinda hata, duzeltiliyor\r\n", strlen("rf_setup Mhz ayarlarinda hata, duzeltiliyor\r\n"), 100);
		rf_setup(nrf);
		CE_High();
	}


}
















void CSN_low(void)
{
	HAL_GPIO_WritePin(CSN_GPIO_Port, CSN_Pin, GPIO_PIN_RESET);
}

void CSN_High(void)
{
	HAL_GPIO_WritePin(CSN_GPIO_Port, CSN_Pin, GPIO_PIN_SET);
}
void CE_low(void)
{
	HAL_GPIO_WritePin(CE_GPIO_Port, CE_Pin, GPIO_PIN_RESET);
}
void CE_High(void)
{
	HAL_GPIO_WritePin(CE_GPIO_Port, CE_Pin, GPIO_PIN_SET);
}
