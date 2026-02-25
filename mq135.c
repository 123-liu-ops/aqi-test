#include "mq135.h"
#include <math.h>
#include "delay.h"

// 你的板子条件
#define MQ135_VC        3.3f
#define MQ135_VREF      3.3f
#define MQ135_ADC_MAX   4095.0f
#define MQ135_RL_KOHM   5.1f   // 由你给的电路图确认

// eCO2(估算) 拟合参数（常用一组；“估算”，需R0标定）
#define MQ135_A         116.6020682f
#define MQ135_B         -2.769034857f

static float g_r0_kohm = 10.0f;

void MQ135_Init(float r0_kohm) { g_r0_kohm = r0_kohm; }
void MQ135_SetR0(float r0_kohm) { g_r0_kohm = r0_kohm; }
float MQ135_GetR0(void) { return g_r0_kohm; }

static float mq135_compute_rs_kohm(float vout)
{
    if (vout < 0.01f) vout = 0.01f;
    if (vout > (MQ135_VC - 0.01f)) vout = MQ135_VC - 0.01f;
    return MQ135_RL_KOHM * (MQ135_VC - vout) / vout;
}

static float mq135_compute_ppm(float ratio)
{
    float ppm = MQ135_A * powf(ratio, MQ135_B);
    if (ppm < 0) ppm = 0;
    if (ppm > 9999) ppm = 9999;
    return ppm;
}

void MQ135_ComputeFromADC(u16 adc_value, MQ135_Data *out)
{
    if (!out) return;

    out->adc = adc_value;
    out->vout = (float)adc_value * MQ135_VREF / MQ135_ADC_MAX;

    out->rs_kohm = mq135_compute_rs_kohm(out->vout);

    if (g_r0_kohm < 0.1f) g_r0_kohm = 0.1f;
    out->ratio = out->rs_kohm / g_r0_kohm;

    out->ppm = mq135_compute_ppm(out->ratio);
}

float MQ135_CalibrateR0(u16 (*adc_read_func)(void), u16 count, u16 interval_ms, float clean_air_ppm)
{
    if (!adc_read_func) return g_r0_kohm;
    if (count < 20) count = 20;
    if (clean_air_ppm < 1.0f) clean_air_ppm = 400.0f;

    // ratio_clean = (ppm/A)^(1/B)
    float ratio_clean = powf(clean_air_ppm / MQ135_A, 1.0f / MQ135_B);

    float rs_sum = 0.0f;
    for (u16 i = 0; i < count; i++)
    {
        u16 adc = adc_read_func();
        float vout = (float)adc * MQ135_VREF / MQ135_ADC_MAX;
        float rs = mq135_compute_rs_kohm(vout);
        rs_sum += rs;
        Delay_ms(interval_ms);
    }

    float rs_avg = rs_sum / count;
    float r0 = rs_avg / ratio_clean;

    if (r0 < 0.1f) r0 = 0.1f;
    if (r0 > 200.0f) r0 = 200.0f;

    g_r0_kohm = r0;
    return r0;
}