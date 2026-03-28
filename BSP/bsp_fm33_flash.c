#include "bsp_fm33_flash.h"
#include <string.h>
#include "glb.h"


/* Page大小为512字节 即128个字 */
uint32_t PageDataBuffer[PAGE_BUFFER_SIZE];
/* Sector大小为2048字节 即512个字 */
uint32_t SectorDataBuffer[SECTOR_BUFFER_SIZE];
/* DMA 写 FLASH 大小为64个字 */
uint32_t DMADataBuffer[DMA_BUFFER_SIZE];

uint32_t ReadData;

void FlashTest(void)
{
    FL_FLASH_PageErase(FLASH, FLASH_PROG_ADDR);
    memset(PageDataBuffer, 0x55, PAGE_BUFFER_SIZE * 4);
    FL_FLASH_Program_Word(FLASH, FLASH_PROG_ADDR, PageDataBuffer[0]);
    ReadData = *((uint32_t *)FLASH_PROG_ADDR);//将flash数据读出

    FL_FLASH_PageErase(FLASH, FLASH_PROG_ADDR);
    memset(PageDataBuffer, 0xAA, PAGE_BUFFER_SIZE * 4);
    FL_FLASH_Program_Page(FLASH, FLASH_PROG_ADDR / FM33_FLASH_PAGE_SIZE, PageDataBuffer);
    ReadData = *((uint32_t *)FLASH_PROG_ADDR);//将flash数据读出

    FL_FLASH_SectorErase(FLASH, FLASH_PROG_ADDR);
    memset(SectorDataBuffer, 0x00, SECTOR_BUFFER_SIZE * 4);
    FL_FLASH_Program_Sector(FLASH, FLASH_PROG_ADDR / FL_FLASH_SECTOR_SIZE_BYTE, SectorDataBuffer);
    ReadData = *((uint32_t *)FLASH_PROG_ADDR);//将flash数据读出

    FL_FLASH_SectorErase(FLASH, FLASH_PROG_ADDR);
}

extern FL_ErrorStatus FL_FLASH_Write_Dma(FLASH_Type *FLASHx, uint32_t address, uint32_t *data);
extern FL_ErrorStatus FL_FLASH_Read_Dma(FLASH_Type *FLASHx, uint32_t address, uint32_t *data, uint16_t length);

void FlashTest_Dma(void)
{
    FL_FLASH_PageErase(FLASH, FLASH_PROG_ADDR);
    memset(DMADataBuffer, 0x00, DMA_BUFFER_SIZE * 4);
    FL_FLASH_Read_Dma(FLASH, FLASH_PROG_ADDR, DMADataBuffer, DMA_BUFFER_SIZE);
    memset(DMADataBuffer, 0x55, DMA_BUFFER_SIZE * 4);
    FL_FLASH_Write_Dma(FLASH, FLASH_PROG_ADDR, DMADataBuffer);
    memset(DMADataBuffer, 0x00, DMA_BUFFER_SIZE * 4);
    FL_FLASH_Read_Dma(FLASH, FLASH_PROG_ADDR, DMADataBuffer, DMA_BUFFER_SIZE);

    FL_FLASH_PageErase(FLASH, FLASH_PROG_ADDR);
    memset(DMADataBuffer, 0x00, DMA_BUFFER_SIZE * 4);
    FL_FLASH_Read_Dma(FLASH, FLASH_PROG_ADDR, DMADataBuffer, DMA_BUFFER_SIZE);
    memset(DMADataBuffer, 0xAA, DMA_BUFFER_SIZE * 4);
    FL_FLASH_Write_Dma(FLASH, FLASH_PROG_ADDR, DMADataBuffer);
    memset(DMADataBuffer, 0x00, DMA_BUFFER_SIZE * 4);
    FL_FLASH_Read_Dma(FLASH, FLASH_PROG_ADDR, DMADataBuffer, DMA_BUFFER_SIZE);

    FL_FLASH_PageErase(FLASH, FLASH_PROG_ADDR);
}

/**
 * @brief  擦除扇区
 * @param  start: 要擦除的起始扇区号
 * @param  num:   扇区数量
*/
void BSP_FM33LG_EraseFlashSector(uint16_t start, uint16_t num)
{
    uint16_t i;
    //擦除num个扇区
    for(i = 0; i < num; i++)
    {
        FL_FLASH_SectorErase(FLASH , ((i + start)*FL_FLASH_SECTOR_SIZE_BYTE ));
				FL_DelayMs(10);
    }
}


/**
 * @brief  写入Flash数据
 * @param  address:  写入到Flash的首地址
 * @param  data:  待写入的数据
 * @param  len:   写入的数据长度（字节长度）
 * @retval 错误状态，可能值：
 *         -FL_FAIL 编程发生错误
 *         -FL_PASS 编程成功
*/
FL_ErrorStatus bsp_fm33_writeflash(uint32_t address, uint32_t *data, uint32_t len)
{
    uint32_t count;
    uint32_t primask;
    uint32_t timeout;
    FL_ErrorStatus ret = FL_PASS;
    /* 入口参数检查 */
//    assert_param(IS_FLASH_ALL_INSTANCE(FLASH));
//    assert_param(IS_FL_FLASH_MAX_ADDR((uint32_t)address));
    /* 页对齐*/
    if((address % FL_FLASH_PGAE_SIZE_BYTE) != 0)
    {
        /*地址未对齐*/
        return FL_FAIL;
    }
    FL_CMU_EnableGroup2BusClock(FL_CMU_GROUP2_BUSCLK_FLASH);
    FL_CMU_EnableGroup3OperationClock(FL_CMU_GROUP3_OPCLK_FLASH);
    FL_FLASH_EnableProgram(FLASH);
    /* Key 序列*/
    primask = __get_PRIMASK();
    __disable_irq();
    FL_FLASH_UnlockFlash(FLASH, FL_FLASH_PROGRAM_KEY1);
    FL_FLASH_UnlockFlash(FLASH, FL_FLASH_PROGRAM_KEY2);
    __set_PRIMASK(primask);
    FL_FLASH_ClearFlag_ClockError(FLASH);
    FL_FLASH_ClearFlag_AuthenticationError(FLASH);
    for(count = 0; count < len; count += 4)
    {
        timeout = 0;
        FL_FLASH_EnableProgram(FLASH);
        *((uint32_t *)address) =  *data;
        address += 4;
        data++;
        while(1)
        {
            timeout++;
            if((timeout > FL_FLASH_ERASE_TIMEOUT)\
                    || (FL_FLASH_IsActiveFlag_ClockError(FLASH))\
                    || (FL_FLASH_IsActiveFlag_KeyError(FLASH))\
                    || (FL_FLASH_IsActiveFlag_AuthenticationError(FLASH)))
            {
                /* 超时或出现错误 */
                ret = FL_FAIL;
                break;
            }
            if(FL_FLASH_IsActiveFlag_ProgramComplete(FLASH))
            {
                /*编程成功*/
                FL_FLASH_ClearFlag_ProgramComplete(FLASH);
                ret = FL_PASS;
                break;
            }
        }
        if(ret == FL_FAIL)
        {
            break;
        }
    }
    FL_FLASH_LockFlash(FLASH);
    FL_CMU_DisableGroup3OperationClock(FL_CMU_GROUP3_OPCLK_FLASH);
    FL_CMU_DisableGroup2BusClock(FL_CMU_GROUP2_BUSCLK_FLASH);
    return ret;

}








