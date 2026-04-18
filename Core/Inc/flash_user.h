#ifndef __FLASH_USER_H__
#define __FLASH_USER_H__
#define FLASH_USER_START_ADDR    ((uint32_t)0x080E0000) 
#define FLASH_USER_SECTOR        FLASH_SECTOR_11
#include "main.h"
#include "string.h"
typedef struct {
    char password[7];
    uint8_t rfid_uid[5];
    uint8_t rfid_enrolled;
} SysConfig_t;
extern SysConfig_t g_sys_config;
void Save_Config_To_Flash(SysConfig_t *config);
void Load_Config_From_Flash(SysConfig_t *config);
#endif