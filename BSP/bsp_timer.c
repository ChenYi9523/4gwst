#include "bsp_timer.h"

/**
  * @brief  BSTIM32 Initialization function
  * @param  void
  * @retval None
  */
void MF_BSTIM32_Init(void)
{

    /*IO CONFIG*/
    FL_BSTIM32_InitTypeDef    defaultInitStruct;

    defaultInitStruct.prescaler = 8-1; // 分频系数 分频
    defaultInitStruct.autoReload = 9999;  // 自动重载值 9999 计数 10000次 1s
    defaultInitStruct.autoReloadState = FL_ENABLE;  // 自动重载使能
    defaultInitStruct.clockSource = FL_CMU_BSTIM32_CLK_SOURCE_APBCLK;//    时钟源  APB2CLK 64Mhz 64Mhz/64 = 1Mhz

    FL_BSTIM32_Init(BSTIM32,&defaultInitStruct );

    FL_BSTIM32_EnableIT_Update(BSTIM32 );
}

/**
  * @brief  NVIC  BSTIM_IRQn Initialization function
  * @param  void
  * @retval None
  */
void BSTIM_NVIC_Init(void)
{
    FL_NVIC_ConfigTypeDef    InterruptConfigStruct;

    InterruptConfigStruct.preemptPriority = 0x02;
    FL_NVIC_Init(&InterruptConfigStruct,BSTIM_IRQn );

}


/**
  * @brief  BSTIM32 and NVIC Initialization  And Enable function
  * @param  void
  * @retval None
  */
void BSP_SysTickTimer_Init(void)
{
		MF_BSTIM32_Init();
		BSTIM_NVIC_Init();

		//ʹ��BSTIM32
    FL_BSTIM32_Enable(BSTIM32);
}



void (*BSP_SYSTIM_IRQCALLBACK)(void);


void BSTIM_IRQHandler()
{
    if(FL_BSTIM32_IsEnabledIT_Update(BSTIM32) && FL_BSTIM32_IsActiveFlag_Update(BSTIM32))
    {
        FL_BSTIM32_ClearFlag_Update(BSTIM32);

				if(BSP_SYSTIM_IRQCALLBACK != (void *)0)
				{
					BSP_SYSTIM_IRQCALLBACK();
				}
    }
}













