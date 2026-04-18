#include "flash_user.h"


void Save_Config_To_Flash(SysConfig_t *config) {
    FLASH_EraseInitTypeDef EraseInitStruct;
    uint32_t SectorError = 0;

    HAL_FLASH_Unlock();

    // 1. 擦除扇区 11 (改任何东西都要全扇区擦除)
    EraseInitStruct.TypeErase    = FLASH_TYPEERASE_SECTORS;
    EraseInitStruct.VoltageRange = FLASH_VOLTAGE_RANGE_3;
    EraseInitStruct.Sector       = FLASH_SECTOR_11;
    EraseInitStruct.NbSectors    = 1;

    if (HAL_FLASHEx_Erase(&EraseInitStruct, &SectorError) != HAL_OK) {
        HAL_FLASH_Lock();
        return;
    }

    // 2. 将整个结构体写入 Flash (按 Word 写入，每次 4 字节)
    uint32_t *pData = (uint32_t *)config;
    uint32_t SizeInWords = (sizeof(SysConfig_t) + 3) / 4; // 计算需要写多少个 32 位

    for (uint32_t i = 0; i < SizeInWords; i++) {
        HAL_FLASH_Program(FLASH_TYPEPROGRAM_WORD, FLASH_USER_START_ADDR + (i * 4), pData[i]);
    }

    HAL_FLASH_Lock();
}

void Load_Config_From_Flash(SysConfig_t *config) {
    memcpy(config, (void*)FLASH_USER_START_ADDR, sizeof(SysConfig_t));
    
    // 如果 Flash 是空的 (0xFF)，初始化默认值
    if ((uint8_t)config->password[0] == 0xFF) {
        strcpy(config->password, "123456");
        config->rfid_enrolled = 0;
        memset(config->rfid_uid, 0, 5);
    }
}