//
// Included Files
//
#include "driverlib.h"
#include "device.h"
#include "board.h"
#include "scicomm.h"
#include "math.h"

#define TAM_BUFFER_DAC 200
#define TAM_BUFFER_ADC 264
extern uint16_t dac_buffer[];
volatile uint16_t adc_buffer[TAM_BUFFER_ADC];
volatile float gain = 1.0f;

#define MAX_DAC_SAMPLES 264

uint16_t g_dac_buffer[MAX_DAC_SAMPLES] = {0};
volatile uint16_t g_dac_samples_received = 0;

volatile Protocol_Header_t g_prot_header = {CMD_NONE,0};
volatile int g_dado;

//
// Fun��o Principal
//
void main(void)
{
    // Inicializa��o do dispositivo
    Device_init();
    Interrupt_initModule();
    Interrupt_initVectorTable();
    Board_init();

    // Habilita interrup��es globais e de tempo real
    EINT;
    ERTM;

    while (1)
    {
        if (g_prot_header.cmd != CMD_NONE)
        {
            switch (g_prot_header.cmd)
            {
                case CMD_RECEIVE_INT:
                    g_dado = protocolReceiveInt(SCI0_BASE);
                    break;

                case CMD_SEND_INT:
                    protocolSendInt(SCI0_BASE, g_dado);
                    break;
            }

            // Limpa status de interrup��o e reseta comando
            SCI_clearInterruptStatus(SCI0_BASE, SCI_INT_RXFF);
            g_prot_header.cmd = CMD_NONE;
        }
    }
}

//
// Rotina de Interrup��o da SCI (Recep��o)
//
// SCI Python part
__interrupt void INT_SCI0_RX_ISR(void)
{
    uint16_t header[3];
    uint16_t i;

    // Read command + length
    SCI_readCharArray(SCI0_BASE, header, 3);

    g_prot_header.cmd = (SCI_Command_e)header[0];

    g_prot_header.data_len =
        header[1] |
        ((uint16_t)header[2] << 8);

    g_dac_samples_received =
        g_prot_header.data_len / 2;

    if(g_dac_samples_received > MAX_DAC_SAMPLES)
    {
        g_dac_samples_received = MAX_DAC_SAMPLES;
    }

    // Receive all uint16_t samples
    for(i = 0; i < g_dac_samples_received; i++)
    {
        uint16_t low;
        uint16_t high;

        low  = SCI_readCharBlockingFIFO(SCI0_BASE);
        high = SCI_readCharBlockingFIFO(SCI0_BASE);

        g_dac_buffer[i] = low | (high << 8);
    }

    Interrupt_clearACKGroup(INT_SCI0_RX_INTERRUPT_ACK_GROUP);
}

// DAC/ADC part
__interrupt void INT_ADC0_1_ISR(void)
{
    static uint16_t cnt_adc = 0;
    uint16_t i;

    adc_buffer[cnt_adc] =
        ADC_readResult(ADC0_RESULT_BASE, ADC0_SOC0);

    cnt_adc++;

    if(cnt_adc >= TAM_BUFFER_ADC)
    {
        cnt_adc = 0;

        for(i = 0; i < TAM_BUFFER_ADC; i++)
        {
            uint16_t sample = adc_buffer[i];

            SCI_writeCharBlockingFIFO(
                SCI0_BASE,
                sample & 0xFF
            );

            SCI_writeCharBlockingFIFO(
                SCI0_BASE,
                (sample >> 8) & 0xFF
            );
        }
    }

    ADC_clearInterruptStatus(ADC0_BASE, ADC_INT_NUMBER1);
    Interrupt_clearACKGroup(INT_ADC0_1_INTERRUPT_ACK_GROUP);
}
/*
__interrupt void INT_ADC0_1_ISR(void)
{
    static uint16_t cnt_adc =0;
    cnt_adc = (cnt_adc+1)%TAM_BUFFER_ADC;
    adc_buffer[cnt_adc] = ADC_readResult(ADC0_RESULT_BASE, ADC0_SOC0);
    ADC_clearInterruptStatus(ADC0_BASE, ADC_INT_NUMBER1);
    Interrupt_clearACKGroup(INT_ADC0_1_INTERRUPT_ACK_GROUP);

}
*/
__interrupt void INT_myCPUTIMER1_ISR(void)
{
    static uint16_t cnt_dac = 0;

    if(g_dac_samples_received == 0)
    {
        return;
    }

    DAC_setShadowValue(
        DAC0_BASE,
        (uint16_t)(gain * g_dac_buffer[cnt_dac])
    );

    cnt_dac++;

    if(cnt_dac >= g_dac_samples_received)
    {
        cnt_dac = 0;
    }
}

