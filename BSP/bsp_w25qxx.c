#include "bsp_w25qxx.h"


// ───────────────────────────────────────────────
//  底层 SPI 发送/接收 函数（使用 FL 库）
// ───────────────────────────────────────────────

/**
 * @brief  设置SPI片选信号为Low ->Enable
 */
static void W25Qxx_CS_Low(void) {
    FL_SPI_SetSSNPin(FLASH_SPI0, FL_SPI_SSN_LOW);
}

/**
 * @brief  设置SPI片选信号为High ->Disable
 */
static void W25Qxx_CS_High(void) {
    FL_SPI_SetSSNPin(FLASH_SPI0, FL_SPI_SSN_HIGH);
}

/**
 * @brief  通过 SPI0 发送并同时接收 1 字节
 */
static uint8_t W25Qxx_SPI_RW_Byte(uint8_t txdata) {

    while (1 != FL_SPI_IsActiveFlag_TXBuffEmpty(SPI0));
    FL_SPI_WriteTXBuff(SPI0, txdata);

    while (1 != FL_SPI_IsActiveFlag_RXBuffFull(SPI0));
    return FL_SPI_ReadRXBuff(SPI0);

}

/**
 * @brief  发送指令 + 地址（3字节地址）
 */
static void W25Qxx_SendCmdAddr(uint8_t cmd, uint32_t addr) {
    W25Qxx_SPI_RW_Byte(cmd);
    W25Qxx_SPI_RW_Byte((uint8_t)(addr >> 16));
    W25Qxx_SPI_RW_Byte((uint8_t)(addr >> 8));
    W25Qxx_SPI_RW_Byte((uint8_t)addr);
}

// ───────────────────────────────────────────────
//  状态 / 等待
// ───────────────────────────────────────────────

uint8_t W25Qxx_IsBusy(void) {
    uint8_t sr1;
    W25Qxx_CS_Low();
    W25Qxx_SPI_RW_Byte(W25QXX_CMD_READ_STATUS_REG1);
    sr1 = W25Qxx_SPI_RW_Byte(0xFF);
    W25Qxx_CS_High();
    return (sr1 & W25QXX_STATUS_BUSY) ? 1 : 0;
}

uint8_t W25Qxx_WaitNotBusy(uint32_t timeout_ms) {
    uint32_t start = sys.time.run_timer;
    while (W25Qxx_IsBusy()) {
        if ((sys.time.run_timer - start) >= timeout_ms) {
            my_printf("[W25Qxx] Wait timeout!\n");
            return 0;
        }
        FL_DelayMs(1);
    }
		return 1;
}

// ───────────────────────────────────────────────
//  初始化 & 芯片信息
// ───────────────────────────────────────────────

uint8_t W25Qxx_Init(void)
{
    uint32_t id = 0;
    FL_GPIO_InitTypeDef      gpio_initstruct = {0};
    FL_SPI_InitTypeDef       spi_initstruct = {0};

    gpio_initstruct.pin = FLASH_CS_PIN | FLASH_SCK_PIN | FLASH_MISO_PIN | FLASH_MOSI_PIN;
    gpio_initstruct.mode = FL_GPIO_MODE_DIGITAL;
    gpio_initstruct.outputType = FL_GPIO_OUTPUT_PUSHPULL;
    gpio_initstruct.pull = FL_DISABLE;
    gpio_initstruct.remapPin = FL_DISABLE;
    FL_GPIO_Init(FLASH_PROT, &gpio_initstruct);

    spi_initstruct.transferMode = FL_SPI_TRANSFER_MODE_FULL_DUPLEX;
    spi_initstruct.mode = FL_SPI_WORK_MODE_MASTER;
    spi_initstruct.dataWidth = FL_SPI_DATA_WIDTH_8B;
    spi_initstruct.clockPolarity = FL_SPI_POLARITY_INVERT;
    spi_initstruct.clockPhase = FL_SPI_PHASE_EDGE2;
    spi_initstruct.softControl = FL_ENABLE;
    spi_initstruct.baudRate = FL_SPI_BAUDRATE_DIV2;
    spi_initstruct.bitOrder = FL_SPI_BIT_ORDER_MSB_FIRST;

    FL_SPI_Init(FLASH_SPI0, &spi_initstruct);

    FL_SPI_ClearTXBuff(FLASH_SPI0); //清除TX和RX缓存
    FL_SPI_ClearRXBuff(FLASH_SPI0);

    // 3. 读 JEDEC ID 验证芯片是否存在
    id = W25Qxx_ReadJEDEC_ID();
    if ((id & 0x00FF0000) != 0x00EF0000) {  // Winbond 厂家 ID = 0xEF
        my_printf("[W25Qxx] JEDEC ID invalid: 0x%08X\n", id);
        return 1;  // 失败
    }

    //my_printf("[W25Qxx] Detected, JEDEC ID = 0x%08X\n", id);
    return 0;  // 成功
}


uint32_t W25Qxx_ReadJEDEC_ID(void) {
    uint32_t id = 0;
    W25Qxx_CS_Low();
    W25Qxx_SPI_RW_Byte(W25QXX_CMD_JEDEC_ID);
    id |= (uint32_t)W25Qxx_SPI_RW_Byte(0xFF) << 16;
    id |= (uint32_t)W25Qxx_SPI_RW_Byte(0xFF) << 8;
    id |=  W25Qxx_SPI_RW_Byte(0xFF);
    W25Qxx_CS_High();
    return id;
}

// ───────────────────────────────────────────────
//  读 / 写 / 擦除
// ───────────────────────────────────────────────

uint8_t W25Qxx_Read(uint32_t addr, uint8_t *buf, uint32_t len) {
    if (!len || !buf) return 1;

    W25Qxx_CS_Low();
    W25Qxx_SendCmdAddr(W25QXX_CMD_READ_DATA, addr);
    for (uint32_t i = 0; i < len; i++) {
        buf[i] = W25Qxx_SPI_RW_Byte(0xFF);
    }
    W25Qxx_CS_High();
    return 0;
}

uint8_t W25Qxx_Write(uint32_t addr, const uint8_t *buf, uint32_t len) {
    uint32_t remain, cur_len;

    while (len) {
        // 自动跨越页面（256字节对齐）
        remain = 256 - (addr & 0xFF);
        cur_len = (len < remain) ? len : remain;

        // 写使能
        W25Qxx_CS_Low();
        W25Qxx_SPI_RW_Byte(W25QXX_CMD_WRITE_ENABLE);
        W25Qxx_CS_High();

        // 等待上一操作完成
        W25Qxx_WaitNotBusy(100);

        W25Qxx_CS_Low();
        W25Qxx_SendCmdAddr(W25QXX_CMD_PAGE_PROGRAM, addr);
        for (uint32_t i = 0; i < cur_len; i++) {
            W25Qxx_SPI_RW_Byte(buf[i]);
        }
        W25Qxx_CS_High();

        W25Qxx_WaitNotBusy(20);  // 页编程一般 1~3ms

        addr += cur_len;
        buf  += cur_len;
        len  -= cur_len;
    }
    return 0;
}

uint8_t W25Qxx_SectorErase(uint32_t addr) {
    // 地址必须 4KB 对齐
    if (addr & 0xFFF) return 1;

    W25Qxx_CS_Low();
    W25Qxx_SPI_RW_Byte(W25QXX_CMD_WRITE_ENABLE);
    W25Qxx_CS_High();

    W25Qxx_WaitNotBusy(100);

    W25Qxx_CS_Low();
    W25Qxx_SendCmdAddr(W25QXX_CMD_SECTOR_ERASE, addr);
    W25Qxx_CS_High();

    W25Qxx_WaitNotBusy(150);  // 扇区擦除典型 30~150ms
    return 0;
}

// 64KB 块擦除（最常用）
uint8_t W25Qxx_BlockErase_64K(uint32_t addr) {
    if (addr & 0xFFFF) return 1;

    W25Qxx_CS_Low();
    W25Qxx_SPI_RW_Byte(W25QXX_CMD_WRITE_ENABLE);
    W25Qxx_CS_High();

    W25Qxx_WaitNotBusy(100);

    W25Qxx_CS_Low();
    W25Qxx_SendCmdAddr(W25QXX_CMD_64KB_BLOCK_ERASE, addr);
    W25Qxx_CS_High();

    W25Qxx_WaitNotBusy(800);  // 典型 150~800ms
    return 0;
}


/**
 * @brief  使用 64KB Block Erase 擦除多个连续块
 * @param  addr  起始地址，必须是 64KB 对齐（低16位为0）
 * @param  size  要擦除的大小（字节），必须是 64*1024 的整数倍
 * @return 0 = 成功，其他 = 失败
 */
uint8_t W25Qxx_BlockErase_Multiple_64K(uint32_t addr, uint32_t size)
{
    uint32_t num_blocks;

    /* 参数合法性检查 */
    if (size == 0 || (size % (64 * 1024)) != 0) {
        printf("[W25QXX] Error: size must be multiple of 64KB\r\n");
        return 1;
    }
    if (addr & 0xFFFF) {        // 检查 64KB 对齐
        printf("[W25QXX] Error: addr 0x%08X is not 64KB aligned!\r\n", addr);
        return 1;
    }

    num_blocks = size / (64 * 1024);

    for (uint32_t i = 0; i < num_blocks; i++)
    {
        uint32_t current_addr = addr + i * 64 * 1024;

        /* 1. 等待 Flash 空闲 */
        W25Qxx_WaitNotBusy(200);

        /* 2. 执行擦除 */
        if (W25Qxx_BlockErase_64K(current_addr) != 0) {
            printf("[W25QXX] 64KB Block Erase failed at 0x%08X\r\n", current_addr);
            return 1;
        }

        /* 3. 等待本次 Block 擦除完成（关键！） */
        if (W25Qxx_WaitNotBusy(5000) != 1) {   // 超时返回为0
            printf("[W25QXX] WaitNotBusy timeout at 0x%08X\r\n", current_addr);
            return 2;
        }
    }

    printf("64KB Multiple Block Erase OK: 0x%08X + %uKB (%u blocks)\r\n",
           addr, size/1024, num_blocks);
    return 0;
}


// ───────────────────────────────────────────────
//  FLASH 操作函数
// ───────────────────────────────────────────────

/**
 * @brief  SPI-FLASH 按字节数来读取数据
 * @param  addr ：读取数据地址
 * @param  pbuf ：指向数据缓存数组的指针
 * @param  psize：需要读出数据的字节数
 * @return NULL
*/
void bsp_w25qxx_flash_read(uint32_t addr, uint8_t *pbuf,  uint16_t psize)
{
	uint16_t i;
    W25Qxx_CS_Low();

	W25Qxx_SPI_RW_Byte(W25QXX_CMD_READ_DATA);
	W25Qxx_SPI_RW_Byte( (addr & 0X00FF0000)>>16 );
	W25Qxx_SPI_RW_Byte( (addr & 0X0000FF00)>>8 );
	W25Qxx_SPI_RW_Byte( (addr & 0X000000FF) );

	for(i=0; i<psize; i++)
	{
	  pbuf[i] = W25Qxx_SPI_RW_Byte(W25QXX_DUMMY_BYTE);
	}
	W25Qxx_CS_High();
}



/**
 * @brief  原地更新数据到 W25Qxx（读-改-擦-写，支持跨扇区）
 * @note   内部使用 4KB 局部数组，不依赖 malloc
 * @param  addr  目标起始地址
 * @param  buf   要写入的新数据
 * @param  len   新数据长度（字节）
 * @return 0 = 成功，其他 = 失败
 */
// 固定大小缓冲区（栈上或静态），4KB
uint8_t sector_buf[4096];   // ← 关键：去掉 malloc，使用局部数组
uint8_t W25Qxx_Update(uint32_t addr, const uint8_t *buf, uint32_t len)
{
    if (!len || !buf)
        return 1;

    uint8_t ret = 0;
    uint32_t start_sector = addr & 0xFFFFF000UL;          // 起始扇区基址
    uint32_t end_addr     = addr + len - 1;
    uint32_t end_sector   = end_addr & 0xFFFFF000UL;

    for (uint32_t sector = start_sector; sector <= end_sector; sector += 4096UL)
    {
        // 1. 读出整个 4KB 扇区
        W25Qxx_Read(sector, sector_buf, 4096);

        // 2. 计算本次扇区内的偏移和要修改的长度
        uint32_t offset_in_sector = (sector == start_sector) ? (addr - sector) : 0;
        uint32_t modify_len = 4096 - offset_in_sector;

        if (sector == end_sector) {
            modify_len = (end_addr - sector + 1) - offset_in_sector;
        } else if (sector > start_sector) {
            modify_len = 4096;  // 中间扇区全覆盖
        }

        if (modify_len > len) modify_len = len;

        // 3. 修改对应部分
        memcpy(sector_buf + offset_in_sector, buf, modify_len);

        // 4. 擦除该扇区
        if (W25Qxx_SectorErase(sector) != 0) {
            my_printf("[W25Qxx_Update] 扇区擦除失败 @ 0x%08X\n", sector);
            return 2;
        }
        W25Qxx_WaitNotBusy(200);

        // 5. 写回整个 4KB（分多次页编程）
        uint32_t write_addr = sector;
        const uint8_t *write_ptr = sector_buf;
        uint32_t remain = 4096;

        while (remain)
        {
            uint32_t page_len = (remain < 256) ? remain : 256;

            W25Qxx_CS_Low();
            W25Qxx_SPI_RW_Byte(W25QXX_CMD_WRITE_ENABLE);
            W25Qxx_CS_High();
            W25Qxx_WaitNotBusy(10);

            W25Qxx_CS_Low();
            W25Qxx_SendCmdAddr(W25QXX_CMD_PAGE_PROGRAM, write_addr);
            for (uint32_t i = 0; i < page_len; i++) {
                W25Qxx_SPI_RW_Byte(write_ptr[i]);
            }
            W25Qxx_CS_High();
            W25Qxx_WaitNotBusy(20);

            write_addr += page_len;
            write_ptr += page_len;
            remain    -= page_len;
        }

        // 更新剩余部分
        buf += modify_len;
        len -= modify_len;
        if (len == 0) break;
    }

    return ret;
}








// ───────────────────────────────────────────────
//  调试打印（可选）
// ───────────────────────────────────────────────

void W25Qxx_PrintChipInfo(void) {
    uint32_t id = W25Qxx_ReadJEDEC_ID();
    my_printf("W25Qxx JEDEC ID: 0x%08X  ", id);

    switch (id & 0xFFFFFF) {
        case 0xEF4015: my_printf("(W25Q16JV  2MB)\n"); break;
        case 0xEF4016: my_printf("(W25Q32JV  4MB)\n"); break;
        case 0xEF4017: my_printf("(W25Q64JV  8MB)\n"); break;
        case 0xEF4018: my_printf("(W25Q128JV 16MB)\n"); break;
        default:       my_printf("(Unknown capacity)\n"); break;
    }
}





