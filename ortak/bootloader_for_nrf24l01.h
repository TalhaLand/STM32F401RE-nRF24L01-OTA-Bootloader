
#ifndef INC_BOOTLOADER_FOR_NRF24L01_H_
#define INC_BOOTLOADER_FOR_NRF24L01_H_

#include "main.h"
#include "nrf24l01.h"
#include <stdio.h>
extern UART_HandleTypeDef huart2;
extern nrf_t nrf;
extern CRC_HandleTypeDef hcrc;

#define bootloader_memory	 				0x08000000
#define depo_flash_memory 					0x08008000
#define user_address						0x08010000

#define uart								&huart2

#define SEKTOR_2_BASLANGIC  0x08008000U
#define SEKTOR_2_BOYUT_BYTE 16384U
#define SEKTOR_3_BOYUT_BYTE 16384U


#define ETIKET_ADRES 0x08004000
#define ETIKET_SIHIRLI 0xA5A5A5A5

typedef struct
{
	uint32_t tx_crc, rx_crc, control_rx_crc;

	uint8_t gidecek_sira[2] , B_den_cevap_yok, iptal, gidecek_veri[19];
	uint32_t  geldi_sayisi, zaman_asimi_sayisi, veri_gelme_zaman;
	uint16_t sira , beklenen_no, son_yazilan_no, tekrar_gelen_sayisi, beklenmeyen_no;
	uint16_t son_beklenmeyen;
	uint16_t gecersiz_cevap;
	uint8_t  son_gecersiz[2];
	uint8_t  son_gecersiz_uzunluk;
	uint8_t veri_tipi;

	uint32_t byte_sayisi, toplam_gelecek_byte;
	uint16_t toplam_gelecek_paket;
	uint8_t crc_true, sonuc;
	uint8_t silme_durum;
	uint16_t yazma_hata;

}ota_t;


int __io_putchar(int ch);

HAL_StatusTypeDef Depo_Alanini_Sil(void);
HAL_StatusTypeDef sektor_1_sil(void);
HAL_StatusTypeDef uygulama_sil(void);



uint32_t alici_CRC_hesapla(ota_t *ota, uint8_t *veri);

uint32_t verici_CRC_hesapla(ota_t *ota);

void resetleme(ota_t *ota);

void veri_gonder(nrf_t *nrf , ota_t *ota );

uint8_t basla_gonder(nrf_t *nrf , ota_t *ota);
uint8_t bitti_gonder(nrf_t *nrf , ota_t *ota);


uint8_t basla_isle(nrf_t *nrf, ota_t *ota);;

void veri_isle(nrf_t *nrf, ota_t *ota);

void bitti_isle(nrf_t *nrf, ota_t *ota);

void veri_al(nrf_t *nrf, ota_t *ota);

#endif /* INC_BOOTLOADER_FOR_NRF24L01_H_ */
