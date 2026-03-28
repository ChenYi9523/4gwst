#ifndef _BSP_TIMER_H
#define _BSP_TIMER_H

#include "mf_config.h"
#include "fm33lg0xx_fl.h"
#include "glb.h"


void MF_BSTIM32_Init(void);
void MF_NVIC_Init(void);
void BSP_SysTickTimer_Init(void);
extern void (*BSP_SYSTIM_IRQCALLBACK)(void);

#endif



