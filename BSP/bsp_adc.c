#include "bsp_adc.h"


/**
 * @brief  ADC 公共初始化（只调用一次）
 */
static void ADC_Common_Init(void)
{
    FL_ADC_CommonInitTypeDef Common_InitStruct = {0};

    Common_InitStruct.clockSource     = FL_CMU_ADC_CLK_SOURCE_RCHF;
    Common_InitStruct.clockPrescaler  = FL_ADC_CLK_PSC_DIV8;
    Common_InitStruct.referenceSource = FL_ADC_REF_SOURCE_VDDA;
    Common_InitStruct.bitWidth        = FL_ADC_BIT_WIDTH_12B;

    FL_ADC_CommonInit(&Common_InitStruct);
}

/**
 * @brief  初始化单个 ADC 通道的 GPIO（不初始化 ADC 本身）
 */
static void ADC_Channel_GPIO_Init(uint32_t pin, GPIO_Type *gpio)
{
    FL_GPIO_InitTypeDef GPIO_InitStruct = {0};

    GPIO_InitStruct.pin           = pin;
    GPIO_InitStruct.mode          = FL_GPIO_MODE_ANALOG;
    GPIO_InitStruct.outputType    = FL_GPIO_OUTPUT_PUSHPULL;
    GPIO_InitStruct.pull           = FL_DISABLE;
    GPIO_InitStruct.remapPin      = FL_DISABLE;
    GPIO_InitStruct.analogSwitch  = FL_DISABLE;

    FL_GPIO_Init(gpio, &GPIO_InitStruct);
}

/**
 * @brief  ADC 整体初始化（只调用一次 ADC_Init）
 */
void bsp_adc_init(void)
{
    // 1. ADC 公共配置（只一次）
    ADC_Common_Init();

    // 2. ADC 模块初始化（只一次）
    FL_ADC_InitTypeDef ADC_InitStruct = {0};

    ADC_InitStruct.conversionMode       = FL_ADC_CONV_MODE_SINGLE;
    ADC_InitStruct.autoMode             = FL_ADC_SINGLE_CONV_MODE_AUTO;
    ADC_InitStruct.waitMode             = FL_ENABLE;
    ADC_InitStruct.overrunMode          = FL_ENABLE;
    ADC_InitStruct.scanDirection        = FL_ADC_SEQ_SCAN_DIR_FORWARD;
    ADC_InitStruct.externalTrigConv     = FL_ADC_TRIGGER_EDGE_NONE;
    ADC_InitStruct.triggerSource        = FL_DISABLE;
    ADC_InitStruct.fastChannelTime      = FL_ADC_FAST_CH_SAMPLING_TIME_2_ADCCLK;
    ADC_InitStruct.lowChannelTime       = FL_ADC_SLOW_CH_SAMPLING_TIME_512_ADCCLK;
    ADC_InitStruct.oversamplingMode     = FL_DISABLE;
    ADC_InitStruct.overSampingMultiplier= FL_ADC_OVERSAMPLING_MUL_16X;
    ADC_InitStruct.oversamplingShift    = FL_ADC_OVERSAMPLING_SHIFT_4B;

    FL_ADC_Init(ADC, &ADC_InitStruct);

    // 3. 配置各个通道的 GPIO
    ADC_Channel_GPIO_Init(ADC_BAT_PIN, ADC_BAT_PORT);   // 电池电压通道 GPIO
    ADC_Channel_GPIO_Init(ADC_EV_PIN,  ADC_EV_PORT);    // 另一个通道 GPIO

    // 4. 启用所有需要的 sequencer 通道（一次性全部或上）
    FL_ADC_EnableSequencerChannel(ADC, ADC_BAT_CH9 |
                                        ADC_EV_CH2  |
                                        FL_ADC_INTERNAL_VREF1P2);
}



/**
 * @brief  轮询方式获取单个通道采样值
 * @param  channel: 要采样的通道（如 FL_ADC_CHANNEL_9, FL_ADC_CHANNEL_2 等）
 * @param  ADCRdresult: 指向存储采样值的 uint32_t 指针
 * @retval 0: 成功获取采样值
 *         1: 超时未获取到采样值
*/
static uint8_t GetSingleChannelSample_POLL(uint32_t channel, uint32_t *ADCRdresult)
{
    uint32_t counter = 0;
    uint32_t EOC_Flag;
    uint8_t State;

    FL_CMU_SetADCPrescaler(FL_CMU_ADC_PSC_DIV1);                  //配置ADC工作时钟分频
    FL_ADC_DisableSequencerChannel(ADC, FL_ADC_ALL_CHANNEL);      //清空打开的通道
    FL_ADC_EnableSequencerChannel(ADC, channel);                  //通道选择

    FL_ADC_ClearFlag_EndOfConversion(ADC);                        //清标志
    FL_ADC_Enable(ADC);                                           //启动ADC
    FL_ADC_EnableSWConversion(ADC);                               //开始转换


    do
    {
        EOC_Flag = FL_ADC_IsActiveFlag_EndOfConversion(ADC);
        counter++;
    } while((counter != 0xFFFFFFFFU) && (EOC_Flag == 0U));           //等待转换完成

    if(EOC_Flag == 0x01U)
    {
        FL_ADC_ClearFlag_EndOfConversion(ADC);                        //清标志
        *ADCRdresult = FL_ADC_ReadConversionData(ADC);                 //获取采样值

        FL_ADC_Disable(ADC);                                          //关闭ADC
        FL_ADC_DisableSequencerChannel(ADC, channel);                 //通道关闭
        State = 0;
    }
    else
    {
        State = 1 ;
    }
    return State;
}





