#include "stm32f10x.h"                  // Device header
#include "delay.h"                      // 需确保该延时文件适配F1C8T6
#include "OLED.h"                       // OLED驱动（I2C/SPI适配F1C8T6）
#include "dht11.h"                      // DHT11驱动
#include "FMQ.h"                        // 蜂鸣器驱动
#include "Serial.h"                     // 串口驱动（USART1）
#include "adc.h"                        // ADC专属适配代码
#include "mq135.h"                      // MQ-135计算/标定
#include <string.h>                     // strcmp

// ===================== MQ-135 =====================
u16 mq135_adc_value;
MQ135_Data mq135;

#define MQ135_R0_INIT          10.0f     // 初始R0占位：用 CAL135 标定后，把串口打印的R0填回这里
#define MQ135_THRESHOLD_PPM    1000.0f   // 示例阈值：eCO2(估算)>1000ppm 提示空气差（可按需改）

static u16 MQ135_ADC_Read(void)
{
    return ADC1_Read_Channel(ADC_Channel_2); // PA2
}

// 串口命令行缓冲（命令最长31字节）
static char cmd_buf[32];
static uint8_t cmd_len = 0;

// 串口命令轮询：支持 CAL135 / R0135?
static void UART_CommandPoll(void)
{
    while (Serial_GetRxFlag())
    {
        char c = (char)Serial_GetRxData();

        if (c == '\r' || c == '\n')
        {
            if (cmd_len == 0) continue;
            cmd_buf[cmd_len] = '\0';

            if (strcmp(cmd_buf, "CAL135") == 0)
            {
                Serial_Printf("MQ135 calibration start: keep in clean air...\r\n");
                // 采样100次，每次间隔100ms，假定干净空气 400ppm（eCO2估算）
                float r0 = MQ135_CalibrateR0(MQ135_ADC_Read, 100, 100, 400.0f);
                Serial_Printf("MQ135 calibration done: R0=%.2fk (set MQ135_R0_INIT to this)\r\n", r0);
            }
            else if (strcmp(cmd_buf, "R0135?") == 0)
            {
                Serial_Printf("MQ135 R0=%.2fk\r\n", MQ135_GetR0());
            }
            else
            {
                Serial_Printf("Unknown cmd: %s\r\n", cmd_buf);
                Serial_Printf("Commands: CAL135, R0135?\r\n");
            }

            cmd_len = 0; // 清空，等待下一条命令
        }
        else
        {
            if (cmd_len < sizeof(cmd_buf) - 1)
                cmd_buf[cmd_len++] = c;
            else
                cmd_len = 0; // 溢出就丢弃该条命令
        }
    }
}

// ===================== 原有全局变量 =====================
u8 temp, humi;
u16 mq7_adc_value;       // MQ-7 ADC原始值（12位 0-4095）
float mq7_voltage;       // MQ-7输出电压（0-3.3V）
float co_concentration;  // CO浓度（ppm，参考值）

// ===================== 配置宏 =====================
#define MQ7_ADC_MAX     4095
#define MQ7_VREF        3.3f
#define CO_THRESHOLD    50.0f
#define READ_INTERVAL   1000  // 1秒

int main(void)
{
    // 初始化模块（按资源顺序初始化，避免冲突）
    Serial_Init();          // 串口
    ADC1_Init();            // ADC（请确保你的 ADC 初始化支持 PA1(Ch1) + PA2(Ch2)）
    DHT11_Init();           // DHT11
    mfq_Init();             // 蜂鸣器
    OLED_Init();            // OLED

    MQ135_Init(MQ135_R0_INIT);

    // OLED固定界面
    OLED_ShowChinese(0, 0, "温度：");
    OLED_ShowChinese(94, 0, "℃");

    OLED_ShowChinese(0, 16, "湿度：");
    OLED_ShowString(94, 16, "RH", OLED_8X16);

    OLED_ShowString(0, 32, "CO:", OLED_8X16);
    OLED_ShowString(94, 32, "ppm", OLED_8X16);

    OLED_ShowString(0, 48, "MQ135:", OLED_8X16);
    OLED_ShowString(94, 48, "ppm", OLED_8X16);

    OLED_Update();

    Serial_Printf("System ready. Commands: CAL135, R0135?\r\n");

    while (1)
    {
        // 随时处理串口命令（CAL135 / R0135?）
        UART_CommandPoll();

        // 读取温湿度
        if (DHT11_Read_Data(&temp, &humi) == 0)
        {
            // ---------- MQ-135 ----------
            mq135_adc_value = ADC1_Read_Channel(ADC_Channel_2);   // PA2
            MQ135_ComputeFromADC(mq135_adc_value, &mq135);

            // ---------- MQ-7 ----------
            mq7_adc_value = ADC1_Read_Channel(ADC_Channel_1);     // PA1
            mq7_voltage = (float)mq7_adc_value * MQ7_VREF / MQ7_ADC_MAX;
            if (mq7_voltage > 3.3f) mq7_voltage = 3.3f;

            // CO浓度转换（你的临时线性近似）
            {
                float zero_voltage = 1.04f; // 需你自行校准
                co_concentration = (mq7_voltage - zero_voltage) * 500.0f / (3.3f - zero_voltage);
                if (co_concentration < 0) co_concentration = 0;
            }

            // ---------- OLED显示 ----------
            OLED_ShowNum(47, 0, temp, 2, OLED_8X16);
            OLED_ShowNum(47, 16, humi, 2, OLED_8X16);
            OLED_ShowNum(47, 32, (u16)co_concentration, 3, OLED_8X16);
            OLED_ShowNum(47, 48, (u16)mq135.ppm, 4, OLED_8X16);
            OLED_Update();

            // ---------- 报警逻辑 ----------
            // 保持你原来的 CO 报警逻辑
            fmq(temp, humi, co_concentration);

            // MQ-135：这里只给“提示”逻辑（可按需合并到你的蜂鸣器策略）
            if (mq135.ppm >= MQ135_THRESHOLD_PPM)
            {
                // 这里只打印提示，不强制鸣叫，避免油烟/酒精等误报
                // 若你想鸣叫，可在这里调用蜂鸣器控制函数或扩展 fmq()
                Serial_Printf("Air quality warning: MQ135 eCO2(est)=%.0fppm\r\n", mq135.ppm);
            }

            // ---------- 串口打印 ----------
            Serial_Printf("STM32F103C8T6: temp=%dC, humi=%dRH, CO=%.1fppm (MQ7ADC=%d)\r\n",
                          temp, humi, co_concentration, mq7_adc_value);

            Serial_Printf("MQ135: adc=%u v=%.2fV Rs=%.2fk R0=%.2fk ratio=%.2f eCO2(est)=%.0fppm\r\n",
                          mq135.adc, mq135.vout, mq135.rs_kohm, MQ135_GetR0(), mq135.ratio, mq135.ppm);
        }
        else
        {
            Serial_Printf("DHT11 read failed, check wiring!\r\n");
        }

        Delay_ms(READ_INTERVAL);
    }
}