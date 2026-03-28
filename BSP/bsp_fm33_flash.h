#ifndef BSP_FM33_FLASH_H
#define BSP_FM33_FLASH_H

#include "fm33lg0xx_fl.h"
#include "fm33lg0xx_fl_flash.h"


#define FLASH_PROG_ADDR         0x0001F800

#define PAGE_BUFFER_SIZE        128
#define SECTOR_BUFFER_SIZE      512
#define DMA_BUFFER_SIZE         64

/**************** FM33LG SRAM 32KB ****************/
#define FM33LG_RAM_START_ADDR   0x20000000
#define FM33LG_RAM_END_ADDR     0x20007FFF

/************************ FM33LG048 On-chip FLASH ***************************/
// FLASH SIZE 256KB
#define FM33_FLASH_START_ADDR        0x00000000 //FLASH 起始地址
#define FM33_FLASH_END_ADDR          0x0003FFFF	//FLASH 结束地址
#define FM33_FLASH_PAGE_SIZE         512    	// FLASH 页大小512byte
#define FM33_FLASH_SECTOR_SIZE       2048   	// FLASH 扇区大小2kb

#define FM33_FLASH_SECTOR_NUM        128     	// FLASH 扇区总个数
#define FM33_FLASH_BOOT_SECTOR_NUM   20     	// 设置boot的分区为20个扇区共40KB
#define FM33_FLASH_APP_SECTOR_NUM    (FM33_FLASH_SECTOR_NUM - FM33_FLASH_BOOT_SECTOR_NUM)	// APP 扇区个数
#define FM33_FLASH_APP_START_SECNUM   FM33_FLASH_BOOT_SECTOR_NUM   // APP 起始扇区号
#define FM33_FLASH_APP_START_ADDR    (FM33_FLASH_START_ADDR + FM33_FLASH_BOOT_SECTOR_NUM * FM33_FLASH_SECTOR_SIZE)	// APP 起始地址



/* Page大小为512字节 即128个字 */
extern uint32_t PageDataBuffer[PAGE_BUFFER_SIZE];
/* Sector大小为2048字节 即512个字 */
extern uint32_t SectorDataBuffer[SECTOR_BUFFER_SIZE];
/* DMA 写 FLASH 大小为64个字 */
extern uint32_t DMADataBuffer[DMA_BUFFER_SIZE];

void FlashTest(void);
void FlashTest_Dma(void);

void BSP_FM33LG_EraseFlashSector(uint16_t start, uint16_t num);
FL_ErrorStatus bsp_fm33_writeflash(uint32_t address, uint32_t *data, uint32_t len);
//void BSP_FM33LG_EraseFlashSector(uint16_t start, uint16_t num);
//FL_ErrorStatus bsp_fm33_writeflash(uint32_t address, uint32_t *data, uint32_t len);




#endif





