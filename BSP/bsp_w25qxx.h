#ifndef __BSP_W25QXX_H__
#define __BSP_W25QXX_H__

#include "bsp.h"
#include "string.h"

//  常用指令码（Winbond W25Qxx 通用）
#define W25QXX_CMD_WRITE_ENABLE         0x06
#define W25QXX_CMD_WRITE_DISABLE        0x04
#define W25QXX_CMD_READ_STATUS_REG1     0x05
#define W25QXX_CMD_READ_STATUS_REG2     0x35
#define W25QXX_CMD_WRITE_STATUS_REG     0x01
#define W25QXX_CMD_READ_DATA            0x03
#define W25QXX_CMD_FAST_READ            0x0B
#define W25QXX_CMD_PAGE_PROGRAM         0x02
#define W25QXX_CMD_SECTOR_ERASE         0x20    // 4KB
#define W25QXX_CMD_32KB_BLOCK_ERASE     0x52
#define W25QXX_CMD_64KB_BLOCK_ERASE     0xD8
#define W25QXX_CMD_CHIP_ERASE           0xC7    // 或 0x60
#define W25QXX_CMD_JEDEC_ID             0x9F
#define W25QXX_CMD_READ_UNIQUE_ID       0x4B
#define W25QXX_CMD_READ_SFDP            0x5A

// 状态寄存器1 常用位
#define W25QXX_STATUS_BUSY              (1<<0)  // 1=正在写/擦除
#define W25QXX_STATUS_WEL               (1<<1)  // 1=写使能已打开
#define W25QXX_DUMMY_BYTE               0xFF    // 读取数据时的占位字节

// 容量（字节）

#define W25QXX_CAPACITY_16Mbit          (2UL*1024*1024)     // 2MB
#define W25QXX_CAPACITY_64Mbit          (8UL*1024*1024)     // 8MB
#define W25QXX_CAPACITY_128Mbit         (16UL*1024*1024)    // 16MB

//单元（字节）
#define W25QXX_PAGE_SIZE                256     // 每页 256 字节
#define W25QXX_SECTOR_SIZE              4096    // 每个扇区 4KB
#define W25QXX_BLOCK_SIZE_32K            (32*1024)    // 每个 32KB 块
#define W25QXX_BLOCK_SIZE_64K            (64*1024)    // 每个 64KB 块

//基准地址
#define W25QXX_BASE_ADDR                0x00000000


/** w25q16 地址分配 **/
#define W25QXX_SECTOR_NUM0              0       // 第0个扇区
#define W25QXX_SECTOR0_ADDR             (W25QXX_BASE_ADDR + W25QXX_SECTOR_SIZE * W25QXX_SECTOR_NUM0)
#define W25QXX_SECTOR_NUM1              1       // 第1个扇区
#define W25QXX_SECTOR1_ADDR             (W25QXX_BASE_ADDR + W25QXX_SECTOR_SIZE * W25QXX_SECTOR_NUM1)
#define W25QXX_SECTOR_NUM2              2       // 第2个扇区
#define W25QXX_SECTOR2_ADDR             (W25QXX_BASE_ADDR + W25QXX_SECTOR_SIZE * W25QXX_SECTOR_NUM2)

#define W25QXX_PAGE_NUM0                0       // 第0页
#define W25QXX_PAGE0_ADDR               (W25QXX_BASE_ADDR + W25QXX_PAGE_SIZE * W25QXX_PAGE_NUM0)
#define W25QXX_PAGE_NUM1                1       // 第1页
#define W25QXX_PAGE1_ADDR               (W25QXX_BASE_ADDR + W25QXX_PAGE_SIZE * W25QXX_PAGE_NUM1)

//内存映射
#define W25QXX_MEMORY_MAP_SIZE          W25QXX_CAPACITY_16Mbit

//储存区域划分

//关键参数
#define ADDR_FACTORY_INFO               0x00000000  //关键参数地址
#define SIZE_FACTORY_INFO               (4*1024)         // 关键参数占用 4KB 空间

//用户配置ADDR 4k
#define ADDR_USER_CONFIG                (ADDR_FACTORY_INFO + SIZE_FACTORY_INFO)  //用户配置地址
#define SIZE_USER_CONFIG                (4*1024)        // 用户配置占用 4KB 空间

//日志
#define ADDR_LOG                        (ADDR_USER_CONFIG + SIZE_USER_CONFIG)  //日志地址
#define SIZE_LOG                        (504*1024)         // 日志占用 504KB 空间

//OTA存储区
#define ADDR_OTA                        (ADDR_LOG + SIZE_LOG)  //OTA存储区地址
#define SIZE_OTA                        (256*1024)         // OTA存储区占用 256KB 空间





// 函数声明
uint8_t  W25Qxx_Init(void);
uint32_t W25Qxx_ReadJEDEC_ID(void);               // 返回 0xEF4017 / 0xEF4018 等
uint8_t  W25Qxx_IsBusy(void);
uint8_t  W25Qxx_WaitNotBusy(uint32_t timeout_ms);

uint8_t  W25Qxx_Read(uint32_t addr, uint8_t *buf, uint32_t len);
uint8_t  W25Qxx_Write(uint32_t addr, const uint8_t *buf, uint32_t len);

uint8_t  W25Qxx_SectorErase(uint32_t sector_addr);     // 4KB
uint8_t  W25Qxx_BlockErase_32K(uint32_t addr);
uint8_t  W25Qxx_BlockErase_64K(uint32_t addr);
uint8_t  W25Qxx_BlockErase_Multiple_64K(uint32_t addr, uint32_t size);
uint8_t  W25Qxx_ChipErase(void);                       // 非常慢！慎用

uint8_t W25Qxx_Update(uint32_t addr, const uint8_t *buf, uint32_t len);

// 调试用
void     W25Qxx_PrintChipInfo(void);



void bsp_flash_init(void);


#endif

