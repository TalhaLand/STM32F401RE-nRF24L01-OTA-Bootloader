#include "bootloader_for_nrf24l01.h"

int __io_putchar(int ch)
{
  HAL_UART_Transmit(&huart2, (uint8_t *)&ch, 1, HAL_MAX_DELAY);
  return ch;
}

HAL_StatusTypeDef Depo_Alanini_Sil(void)
{
    FLASH_EraseInitTypeDef EraseInitStruct;
    uint32_t SectorError = 0;
    HAL_StatusTypeDef durum;

    EraseInitStruct.TypeErase     = FLASH_TYPEERASE_SECTORS;
    EraseInitStruct.VoltageRange  = FLASH_VOLTAGE_RANGE_3;
    EraseInitStruct.Sector        = FLASH_SECTOR_2;
    EraseInitStruct.NbSectors     = 2;

    __HAL_FLASH_CLEAR_FLAG(FLASH_FLAG_EOP | FLASH_FLAG_OPERR | FLASH_FLAG_WRPERR |
                           FLASH_FLAG_PGAERR | FLASH_FLAG_PGPERR | FLASH_FLAG_PGSERR);


    HAL_FLASH_Unlock();

    durum = HAL_FLASHEx_Erase(&EraseInitStruct, &SectorError);

    HAL_FLASH_Lock();

    return durum;
}

HAL_StatusTypeDef sektor_1_sil(void)
{
    FLASH_EraseInitTypeDef EraseInitStruct;
    uint32_t SectorError = 0;
    HAL_StatusTypeDef durum;

    EraseInitStruct.TypeErase     = FLASH_TYPEERASE_SECTORS;
    EraseInitStruct.VoltageRange  = FLASH_VOLTAGE_RANGE_3;
    EraseInitStruct.Sector        = FLASH_SECTOR_1;
    EraseInitStruct.NbSectors     = 1;

    __HAL_FLASH_CLEAR_FLAG(FLASH_FLAG_EOP | FLASH_FLAG_OPERR | FLASH_FLAG_WRPERR |
                           FLASH_FLAG_PGAERR | FLASH_FLAG_PGPERR | FLASH_FLAG_PGSERR);


    HAL_FLASH_Unlock();

    durum = HAL_FLASHEx_Erase(&EraseInitStruct, &SectorError);

    HAL_FLASH_Lock();

    return durum;
}

HAL_StatusTypeDef uygulama_sil(void)
{
    FLASH_EraseInitTypeDef EraseInitStruct;
    uint32_t SectorError = 0;
    HAL_StatusTypeDef durum;

    EraseInitStruct.TypeErase     = FLASH_TYPEERASE_SECTORS;
    EraseInitStruct.VoltageRange  = FLASH_VOLTAGE_RANGE_3;
    EraseInitStruct.Sector        = FLASH_SECTOR_4;
    EraseInitStruct.NbSectors     = 1;

    __HAL_FLASH_CLEAR_FLAG(FLASH_FLAG_EOP | FLASH_FLAG_OPERR | FLASH_FLAG_WRPERR |
                           FLASH_FLAG_PGAERR | FLASH_FLAG_PGPERR | FLASH_FLAG_PGSERR);


    HAL_FLASH_Unlock();

    durum = HAL_FLASHEx_Erase(&EraseInitStruct, &SectorError);

    HAL_FLASH_Lock();

    return durum;
}





uint32_t alici_CRC_hesapla(ota_t *ota, uint8_t *veri)
{
    uint32_t *ram_adresi = (uint32_t *)veri;
    uint32_t word_sayisi = (SEKTOR_2_BOYUT_BYTE + SEKTOR_3_BOYUT_BYTE) / 4U;

    ota->rx_crc = HAL_CRC_Calculate(&hcrc, ram_adresi, word_sayisi);
    return ota->rx_crc;
}

uint32_t verici_CRC_hesapla(ota_t *ota)
{
    uint32_t *flash_adresi = (uint32_t *)SEKTOR_2_BASLANGIC;
    uint32_t word_sayisi = (SEKTOR_2_BOYUT_BYTE + SEKTOR_3_BOYUT_BYTE) / 4U;


    ota->tx_crc = HAL_CRC_Calculate(&hcrc, flash_adresi, word_sayisi);
    return ota->tx_crc ;

}



void resetleme(ota_t *ota)
{
	ota->sira = 0;
	ota->B_den_cevap_yok = 0;
	ota->geldi_sayisi = 0;
	ota->zaman_asimi_sayisi = 0;
	ota->gecersiz_cevap = 0;
	ota->iptal = 0;
	ota->sonuc = 0;

}

void veri_gonder(nrf_t *nrf , ota_t *ota)
{

	uint32_t ilk_zamam = HAL_GetTick();

	mod_sec(nrf, tx_mode);

	static uint8_t gelmek = 0;

	ota->gidecek_veri[0] = 2;

	while(1)
	{
		ota->gidecek_veri[1] = ota->sira & 0xff;
		ota->gidecek_veri[2] = (ota->sira >> 8) & 0xff;
		uint8_t k = 3;
		for(int j = ota->sira * 16 ; j < ota->sira * 16 + 16 ; j++)
		{
			ota->gidecek_veri[k] = *(uint8_t*)(depo_flash_memory + j);
			k++;
		}

		if(HAL_GetTick() - ilk_zamam >= 10000)
		{
			return;
		}

		if(send_data(nrf, ota->gidecek_veri, 19) == 1)
		{
			clear_rx_fifo(nrf);
			status_clear(nrf, TX_DS_clear);
			status_clear(nrf, MAX_RT_clear);
			mod_sec(nrf, rx_mode);
			HAL_Delay(2);
			uint32_t ikinci_zamam = HAL_GetTick();
			while(HAL_GetTick() - ikinci_zamam < 200)
			{
				if(receive_Data(nrf) == 1)
				{
					uint16_t cevap = ((uint16_t)nrf->receive_data[1] << 8) | nrf->receive_data[0];

					if(nrf->receve_Data_lenght == 2 &&
					   (cevap == ota->sira || cevap == ota->sira + 1))
					{
						ota->sira = cevap;
						ota->geldi_sayisi++;
						ota->B_den_cevap_yok = 0;
						gelmek = 1;
						break;
					}
					else
					{
						ota->gecersiz_cevap++;
						ota->son_gecersiz[0] = nrf->receive_data[0];
						ota->son_gecersiz[1] = nrf->receive_data[1];
						ota->son_gecersiz_uzunluk = nrf->receve_Data_lenght;
					}
				}
			}

			if(gelmek != 1)
			{
				ota->B_den_cevap_yok++;
				if(ota->B_den_cevap_yok >= 10)
				{
					ota->iptal = 1;
				}
				ota->zaman_asimi_sayisi++;
			}
			else
			{
				gelmek = 0;
			}
			mod_sec(nrf, tx_mode);
			return;
		}
		else
		{
			ota->B_den_cevap_yok++;
			if(ota->B_den_cevap_yok >= 10)
			{
				ota->iptal = 1;
			}

			status_clear(nrf, MAX_RT_clear);
			clear_Tx_fifo(nrf);
			ota->zaman_asimi_sayisi++;
			mod_sec(nrf, tx_mode);
			return;
		}
	}
}


uint8_t basla_gonder(nrf_t *nrf , ota_t *ota)
{
	uint8_t crc_dizi[4];

	crc_dizi[0] = (uint8_t)((ota->tx_crc >> 24) & 0xFF);
	crc_dizi[1] = (uint8_t)((ota->tx_crc >> 16) & 0xFF);
	crc_dizi[2] = (uint8_t)((ota->tx_crc >> 8)  & 0xFF);
	crc_dizi[3] = (uint8_t)(ota->tx_crc & 0xFF);


	uint32_t toplam_byte = 32768;
	uint8_t byte_paket[32];

	byte_paket[0] = (uint8_t)((toplam_byte >> 24) & 0xFF);
	byte_paket[1] = (uint8_t)((toplam_byte >> 16) & 0xFF);
	byte_paket[2] = (uint8_t)((toplam_byte >> 8)  & 0xFF);
	byte_paket[3] = (uint8_t)(toplam_byte & 0xFF);

	uint16_t toplam_paket = 2048;
	uint8_t adet_paket[2] = {0};

	adet_paket[0] = (toplam_paket >> 8) & 0xff;
	adet_paket[1] = (toplam_paket) & 0xff;

	uint32_t ilk_zamam = HAL_GetTick();

	mod_sec(nrf, tx_mode);

	static uint8_t gelmek = 0;

	ota->gidecek_veri[0] = 1;

	while(1)
	{
		ota->gidecek_veri[1] = 	byte_paket[3];
		ota->gidecek_veri[2] = 	byte_paket[2];
		ota->gidecek_veri[3] = 	byte_paket[1];
		ota->gidecek_veri[4] =	byte_paket[0];

		ota->gidecek_veri[5] =	adet_paket[1];
		ota->gidecek_veri[6] =	adet_paket[0];

		ota->gidecek_veri[7] =	crc_dizi[3];
		ota->gidecek_veri[8] =	crc_dizi[2];
		ota->gidecek_veri[9] =	crc_dizi[1];
		ota->gidecek_veri[10] =	crc_dizi[0];

		if(HAL_GetTick() - ilk_zamam >= 10000)
		{
			return 0;
		}

		if(send_data(nrf, ota->gidecek_veri, 11) == 1)
		{
			clear_rx_fifo(nrf);
			status_clear(nrf, TX_DS_clear);
			status_clear(nrf, MAX_RT_clear);
			mod_sec(nrf, rx_mode);
			HAL_Delay(2);
			uint32_t ikinci_zamam = HAL_GetTick();
			while(HAL_GetTick() - ikinci_zamam < 3000)
			{
				if(receive_Data(nrf) == 1)
				{
					uint16_t cevap = ((uint16_t)nrf->receive_data[1] << 8) | nrf->receive_data[0];

					if(nrf->receve_Data_lenght == 2 && (cevap == ota->sira))
					{
						ota->sira = cevap;
						ota->geldi_sayisi++;
						ota->B_den_cevap_yok = 0;
						gelmek = 1;
						break;
					}
					else
					{
						ota->gecersiz_cevap++;
						ota->son_gecersiz[0] = nrf->receive_data[1];
						ota->son_gecersiz[1] = nrf->receive_data[2];
						ota->son_gecersiz_uzunluk = nrf->receve_Data_lenght;
					}
				}
			}

			if(gelmek != 1)
			{
				ota->B_den_cevap_yok++;
				if(ota->B_den_cevap_yok >= 10)
				{
					ota->iptal = 1;
				}
				ota->zaman_asimi_sayisi++;
				mod_sec(nrf, tx_mode);
				return 0;
			}
			else
			{
				mod_sec(nrf, tx_mode);
				gelmek = 0;
				return 1;
			}
		}
		else
		{
			ota->B_den_cevap_yok++;
			if(ota->B_den_cevap_yok >= 10)
			{
				ota->iptal = 1;
			}

			status_clear(nrf, MAX_RT_clear);
			clear_Tx_fifo(nrf);
			ota->zaman_asimi_sayisi++;
			mod_sec(nrf, tx_mode);
			return 0;
		}
	}


}


uint8_t bitti_gonder(nrf_t *nrf , ota_t *ota)
{

	uint32_t ilk_zamam = HAL_GetTick();

	mod_sec(nrf, tx_mode);

	static uint8_t gelmek = 0;

	ota->gidecek_veri[0] = 3;
	while(1)
	{

		if(HAL_GetTick() - ilk_zamam >= 10000)
		{
			return 0;
		}

		if(send_data(nrf, ota->gidecek_veri, 1) == 1)
		{
			clear_rx_fifo(nrf);
			status_clear(nrf, TX_DS_clear);
			status_clear(nrf, MAX_RT_clear);
			mod_sec(nrf, rx_mode);
			HAL_Delay(2);
			uint32_t ikinci_zamam = HAL_GetTick();
			while(HAL_GetTick() - ikinci_zamam < 200)
			{
				if(receive_Data(nrf) == 1)
				{

					if(nrf->receve_Data_lenght == 1)
					{

						ota->sonuc = nrf->receive_data[0];
						ota->B_den_cevap_yok = 0;
						gelmek = 1;
						break;
					}
					else
					{
						ota->gecersiz_cevap++;
						ota->son_gecersiz[0] = nrf->receive_data[1];
						ota->son_gecersiz_uzunluk = nrf->receve_Data_lenght;
					}
				}
			}

			if(gelmek != 1)
			{
				ota->B_den_cevap_yok++;
				if(ota->B_den_cevap_yok >= 10)
				{
					ota->iptal = 1;
				}
				ota->zaman_asimi_sayisi++;
				mod_sec(nrf, tx_mode);
				return 0;
			}
			else
			{
				mod_sec(nrf, tx_mode);
				gelmek = 0;
				return 1;
			}
		}
		else
		{
			ota->B_den_cevap_yok++;
			if(ota->B_den_cevap_yok >= 10)
			{
				ota->iptal = 1;
			}

			status_clear(nrf, MAX_RT_clear);
			clear_Tx_fifo(nrf);
			ota->zaman_asimi_sayisi++;
			mod_sec(nrf, tx_mode);
			return 0;
		}
	}

	return 0;

}


uint8_t basla_isle(nrf_t *nrf, ota_t *ota)
{
	uint32_t gelen_byte  = (((uint32_t)nrf->receive_data[4] << 24) | ((uint32_t)nrf->receive_data[3] << 16) | ((uint32_t)nrf->receive_data[2] << 8) | nrf->receive_data[1]);
	uint16_t gelen_paket = (((uint16_t)nrf->receive_data[6] << 8) | nrf->receive_data[5]);

	if(nrf->receve_Data_lenght != 11 || gelen_byte != 32768 || gelen_paket != 2048)
	{
		return 0;
	}

	ota->toplam_gelecek_byte  = gelen_byte;
	ota->toplam_gelecek_paket = gelen_paket;
	ota->control_rx_crc = (((uint32_t)nrf->receive_data[10] << 24) | ((uint32_t)nrf->receive_data[9] << 16) | ((uint32_t)nrf->receive_data[8] << 8) | ((uint32_t)nrf->receive_data[7]));

	ota->beklenen_no = 0;
	ota->son_yazilan_no = 0;
	ota->tekrar_gelen_sayisi = 0;
	ota->iptal = 0;
	ota->rx_crc = 0;
	ota->beklenmeyen_no = 0;
	ota->crc_true = 0;
	ota->yazma_hata = 0;
	ota->silme_durum = Depo_Alanini_Sil();

	return 1;
}
void veri_isle(nrf_t *nrf, ota_t *ota)
{
	uint16_t gecici = ((uint16_t)nrf->receive_data[2] << 8) | nrf->receive_data[1];

	if(gecici == ota->beklenen_no && gecici < ota->toplam_gelecek_paket)
	{
		HAL_FLASH_Unlock();


		uint32_t flash_adres = depo_flash_memory + gecici * 16;

		for(int i = 0; i < 4; i++)
		{
			uint32_t word = ((uint32_t)nrf->receive_data[6 + i*4] << 24) |
			                ((uint32_t)nrf->receive_data[5 + i*4] << 16) |
			                ((uint32_t)nrf->receive_data[4 + i*4] << 8)  |
			                ((uint32_t)nrf->receive_data[3 + i*4]);

			if(HAL_FLASH_Program(FLASH_TYPEPROGRAM_WORD, flash_adres + i*4, word)  != HAL_OK)
				ota->yazma_hata++;

		}

		HAL_FLASH_Lock();

		ota->son_yazilan_no = gecici;
		ota->beklenen_no++;
	}
	else if(gecici + 1 == ota->beklenen_no)
	{
		ota->tekrar_gelen_sayisi++;
	}
	else
	{
		ota->son_beklenmeyen = gecici;
		ota->beklenmeyen_no++;
	}
}

void bitti_isle(nrf_t *nrf, ota_t *ota)
{

	alici_CRC_hesapla(ota, (uint8_t*)depo_flash_memory);

	if(ota->rx_crc == ota->control_rx_crc)
		ota->crc_true = 1;
	else
		ota->crc_true = 0;
}





void veri_al(nrf_t *nrf, ota_t *ota)
{


		if(receive_Data(nrf) == 1)
		{
			ota->veri_gelme_zaman = HAL_GetTick();

			uint8_t veri_tipi = nrf->receive_data[0];

			switch (veri_tipi)
			{
				case 1:
					if(basla_isle(nrf, ota) == 0)
					{
						return;
					}
				break;
				case 2:
					veri_isle(nrf, ota);
					break;
				case 3:
					bitti_isle(nrf, ota);
					break;

				default:
					break;
			}

			uint8_t cevap_uzunluk;

			if(veri_tipi == 3)
			{
				ota->gidecek_sira[0] = ota->crc_true;
				cevap_uzunluk = 1;
			}
			else
			{
				ota->gidecek_sira[1] = (ota->beklenen_no >> 8) & 0xff;
				ota->gidecek_sira[0] = ota->beklenen_no & 0xff;
				cevap_uzunluk = 2;
			}


			clear_rx_fifo(nrf);
			status_clear(nrf, RX_DR_clear);

			mod_sec(nrf, tx_mode);
			HAL_Delay(2);
			uint32_t ikinci_zamam = HAL_GetTick();

			while(HAL_GetTick() - ikinci_zamam < 150)
			{
				if(send_data(nrf, ota->gidecek_sira, cevap_uzunluk))
				{
					status_clear(nrf, TX_DS_clear);
					break;
				}
				else
				{
					clear_Tx_fifo(nrf);
					status_clear(nrf, MAX_RT_clear);
				}
			}
			mod_sec(nrf, rx_mode);

			if(ota->crc_true == 1 && veri_tipi == 3)
			{
				if(sektor_1_sil() == HAL_OK)
				{
					HAL_FLASH_Unlock();
					uint32_t flash_adres = 0x08004000;

					uint32_t mucize = 0xA5A5A5A5;

					if(HAL_FLASH_Program(FLASH_TYPEPROGRAM_WORD, flash_adres, mucize)  != HAL_OK || HAL_FLASH_Program(FLASH_TYPEPROGRAM_WORD, flash_adres + 4, ota->control_rx_crc) != HAL_OK)
					{
						ota->yazma_hata++;
						HAL_FLASH_Lock();
					}
					else
					{

						HAL_FLASH_Lock();
						NVIC_SystemReset();
					}

				}
			}
			return;
		}

		if(HAL_GetTick() - ota->veri_gelme_zaman >= 5000 && ota->beklenen_no > 0)
		{
			ota->beklenen_no = 0;
			ota->iptal = 1;
			return;
		}

}
