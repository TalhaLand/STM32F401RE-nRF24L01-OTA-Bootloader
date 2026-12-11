
#ifndef INC_NRF24L01_H_
#define INC_NRF24L01_H_

#include "main.h"
#include "string.h"
#include "stdio.h"

extern UART_HandleTypeDef huart2;
extern CRC_HandleTypeDef hcrc;

#define W_REGISTER   							(0x01 << 5)	/// adres ile bunu or işlemine sokucaz sonra da yazma işlemi yapıcaz
#define yazma_boyut								32


#define R_RX_PAYLOAD							0x61		//rx fifo veriy okuyoruz
#define W_TX_PAYLOAD							0xA0		// tx fifo veri yazıyoruz
#define FLUSH_TX								0xE1		//tx fifo siler
#define FLUSH_RX								0xE2		// rx fifo siler
#define ACTIVATE								0x50
#define W_ACK_PAYLOAD							0xA8
#define NOP										0xff

#define config 									0x00
#define Enhanced_ShockBurs						0x01
#define Enabled_RX_Addresses					0x02
#define Setup_of_Address_Widths					0x03
#define Setup_of_Automatic_Retransmission		0x04
#define RF_CH									0x05
#define RF_SETUP								0x06
#define STATUS 									0x07
#define FIFO_STATUS 							0x17
#define Enable_dynamic_payload_length			0x1C
#define FEATURE									0x1D


#define read_rx_payload_widht					0x60


#define uart									&huart2


typedef struct
{

	uint8_t config_sec_tx, config_sec_rx , En_rx_add_sec , setup_of_auto_Retx , rf_ch_sec, rf_setup_sec;
	uint8_t feature_value, activate_value, en_dynamic_sec;
	uint8_t tx_fifo_celar_status, rx_fifo_celar_status;
	uint8_t status , fifo_status_value;

	uint8_t receive_data[32], receve_Data_lenght;

	SPI_HandleTypeDef *hspi;

	uint8_t rf_channel_setting_value;



}nrf_t;




typedef enum
{
	tx_mode = 1,
	rx_mode = 2

}tx_rx_mode_select;


typedef enum
{
	RX_DR_clear 	= 	1,
	TX_DS_clear 	=	2,
	MAX_RT_clear	= 	3,
	clear_all		=	4,
	nop 			= 	0


}status_clear_t;


void nrf_init(nrf_t *nrf, tx_rx_mode_select mode,  uint8_t rf_ch_Mhz_value);
void nrf_config_settings(nrf_t *nrf , tx_rx_mode_select mode);

void setup_of_automatic_Retransmission(nrf_t *nrf);
void rf_ch_config(nrf_t *nrf, uint8_t rf_ch);
void rf_setup(nrf_t *nrf);

void status(nrf_t *nrf);

void status_clear(nrf_t *nrf, status_clear_t status_clear);

void fifo_status_t(nrf_t *nrf);
void feature_and_avtivite(nrf_t *nrf);
void enable_Dynamic_PayLoad(nrf_t *nrf);

uint8_t send_data(nrf_t *nrf, uint8_t *message, uint8_t lenght);
void clear_Tx_fifo(nrf_t *nrf);


uint8_t receive_Data(nrf_t *nrf);
void clear_rx_fifo(nrf_t *nrf);

void rf_channel_control(nrf_t *nrf);

void mod_sec(nrf_t *nrf ,  tx_rx_mode_select mode);


void enable_rx_adresses(nrf_t *nrf);
void CSN_low(void);
void CSN_High(void);
void CE_low(void);
void CE_High(void);





#endif /* INC_NRF24L01_H_ */
