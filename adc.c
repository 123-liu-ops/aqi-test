#include "adc.h"
#include "stm32f10x.h"

// ADC1初始化（专属F1C8T6，PA1 = ADC1_CH1）
void ADC1_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct;
    ADC_InitTypeDef ADC_InitStruct;

    // 使能时钟（F1C8T6的ADC1挂载在APB2）
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA | RCC_APB2Periph_ADC1, ENABLE);
    // ADC预分频（F1C8T6主频72MHz，分频6→12MHz，符合ADC时钟要求）
    RCC_ADCCLKConfig(RCC_PCLK2_Div6);

    // 配置PA1（MQ-7/ADC_CH1）和PA2（MQ-135/ADC_CH2）为模拟输入
    GPIO_InitStruct.GPIO_Pin = GPIO_Pin_1 | GPIO_Pin_2;
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_AIN; // 纯模拟输入，无上下拉
    GPIO_Init(GPIOA, &GPIO_InitStruct);

    // ADC配置（适配F1C8T6的独立ADC模式）
    ADC_InitStruct.ADC_Mode = ADC_Mode_Independent;
    ADC_InitStruct.ADC_ScanConvMode = DISABLE; // 单通道，关闭扫描
    ADC_InitStruct.ADC_ContinuousConvMode = DISABLE; // 单次转换，节省功耗
    ADC_InitStruct.ADC_ExternalTrigConv = ADC_ExternalTrigConv_None; // 软件触发
    ADC_InitStruct.ADC_DataAlign = ADC_DataAlign_Right; // 右对齐，方便计算
    ADC_InitStruct.ADC_NbrOfChannel = 1; // 仅1个通道
    ADC_Init(ADC1, &ADC_InitStruct);

    // 使能ADC1并校准（F1C8T6必须校准，否则数据不准）
    ADC_Cmd(ADC1, ENABLE);
    ADC_ResetCalibration(ADC1);
    while(ADC_GetResetCalibrationStatus(ADC1)); // 等待校准复位完成
    ADC_StartCalibration(ADC1);
    while(ADC_GetCalibrationStatus(ADC1));     // 等待校准完成
}

// 读取指定ADC通道值（F1C8T6专用，简化函数）
u16 ADC1_Read_Channel(u8 ch)
{
    // 配置规则通道（F1C8T6仅支持ADC1，通道1对应PA1）
    ADC_RegularChannelConfig(ADC1, ch, 1, ADC_SampleTime_239Cycles5);
    // 软件触发转换
    ADC_SoftwareStartConvCmd(ADC1, ENABLE);
    // 等待转换完成（F1C8T6 ADC转换时间约20us）
    while(!ADC_GetFlagStatus(ADC1, ADC_FLAG_EOC));
    // 返回结果（F1C8T6 ADC结果寄存器为16位，低12位有效）
    return ADC_GetConversionValue(ADC1);
}