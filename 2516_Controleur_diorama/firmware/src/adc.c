/**
 * @file    adc_lib.c
 * @brief   Implémentation de la librairie ADC pour PIC32MX230F256D
 *
 */

#include "adc.h"


#define BAT_MV_MAX   4200u   /**< Tension maximale batterie en mV  */
#define BAT_MV_MIN   3500u   /**< Tension minimale batterie en mV  */

static void _adc_delay_acq(void)
{
    /* 20 cycles ? 0.5 µs @ 40 MHz ? largement suffisant (Tacq min = 132 ns) */
    volatile uint8_t i;
    for (i = 0u; i < 20u; i++) { __asm__("nop"); }
}

/* -----------------------------------------------------------------------
 * Sélection du canal dans AD1CHS
 * --------------------------------------------------------------------- */
static void _adc_select_channel(adc_channel_t channel)
{
    /* CH0SA<3:0> = numéro du canal, CH0NA = 0 (référence AVSS) */
    AD1CHSbits.CH0SA = (uint32_t)channel;
    AD1CHSbits.CH0NA = 0u;
}

/* -----------------------------------------------------------------------
 * ADC_Init
 * --------------------------------------------------------------------- */
void ADC_Init(void)
{
    /* ---- 1. Mettre les broches en entrée analogique ---- */

    /* AN0 = RA0 : TRISA<0>=1 (entrée), ANSELA<0>=1 (analogique) */
    TRISAbits.TRISA0  = 1u;
    ANSELAbits.ANSA0  = 1u;

    /* AN8 = RC2 : TRISC<2>=1 (entrée), ANSELC<2>=1 (analogique) */
    TRISCbits.TRISC2  = 1u;
    ANSELCbits.ANSC2  = 1u;

    /* ---- 2. Désactiver l'ADC pour la configuration ---- */
    AD1CON1bits.ON = 0u;

    /* ---- 3. AD1CON1 ---- */
    AD1CON1 = 0u;               /* Réinitialiser                         */
    AD1CON1bits.FORM   = 0u;    /* Résultat entier non signé (10 bits)   */
    AD1CON1bits.SSRC   = 7u;    /* Auto-conversion (internal counter)    */
    AD1CON1bits.CLRASAM= 0u;    /* Arrêter après N conversions           */
    AD1CON1bits.ASAM   = 0u;    /* Démarrage par SAMP = 1 (mode manuel)  */

    /* ---- 4. AD1CON2 ---- */
    AD1CON2 = 0u;
    AD1CON2bits.VCFG   = 0u;    /* VREF+ = AVDD, VREF- = AVSS           */
    AD1CON2bits.CSCNA  = 0u;    /* Pas de scan (sélection manuelle)      */
    AD1CON2bits.SMPI   = 0u;    /* Interruption après 1 conversion       */
    AD1CON2bits.BUFM   = 0u;    /* Buffer 16 mots, mode 1 seul groupe    */
    AD1CON2bits.ALTS   = 0u;    /* Toujours MUX A                        */

    /* ---- 5. AD1CON3 ---- */
    AD1CON3 = 0u;
    /*
     * Tad = (ADCS+1) * TPB
     * Pour ADCS = 1 et PBCLK = 40 MHz : Tad = 2 * 25 ns = 50 ns
     * Tad min = 35 ns (DS) ? OK
     * Tconv = 12 * Tad = 600 ns
     */
    AD1CON3bits.ADCS   = 1u;    /* Tad = 2 * TPB                         */
    AD1CON3bits.SAMC   = 15u;   /* Temps d'échantillonnage = 15 * Tad    */
    AD1CON3bits.ADRC   = 0u;    /* Horloge = PBCLK                       */

    /* ---- 6. Canal par défaut ---- */
    _adc_select_channel(ADC_CH_LIGHT_SENSOR);

    /* ---- 7. Activer l'ADC ---- */
    AD1CON1bits.ON = 1u;
}

/* -----------------------------------------------------------------------
 * ADC_ReadRaw
 * --------------------------------------------------------------------- */
uint16_t ADC_ReadRaw(adc_channel_t channel)
{
    if (channel != ADC_CH_LIGHT_SENSOR && channel != ADC_CH_BATTERY_LVL)
    {
        return 0u;
    }

    /* Sélectionner le canal */
    _adc_select_channel(channel);

    /* Laisser le MUX se stabiliser */
    _adc_delay_acq();

    /* Lancer l'échantillonnage */
    AD1CON1bits.SAMP = 1u;

    /* Attendre la fin de la conversion (DONE mis à 1 par le hardware) */
    while (!AD1CON1bits.DONE) { /* busy-wait */ }

    /* Lire le résultat (registre ADC1BUF0) */
    return (uint16_t)(ADC1BUF0 & 0x03FFu);
}

/* -----------------------------------------------------------------------
 * ADC_RawToMillivolts
 * --------------------------------------------------------------------- */
uint16_t ADC_RawToMillivolts(uint16_t raw)
{
    /*
     * V(mV) = raw * VREF_MV / ADC_RESOLUTION
     * Multiplication en 32 bits pour éviter l'overflow.
     */
    return (uint16_t)(((uint32_t)raw * ADC_VREF_MV) / ADC_RESOLUTION);
}

/* -----------------------------------------------------------------------
 * ADC_ReadMillivolts
 * --------------------------------------------------------------------- */
uint16_t ADC_ReadMillivolts(adc_channel_t channel)
{
    return ADC_RawToMillivolts(ADC_ReadRaw(channel));
}

/* -----------------------------------------------------------------------
 * ADC_ReadBatteryPercent
 * --------------------------------------------------------------------- */
uint8_t ADC_ReadBatteryPercent(void)
{
    uint16_t mv = 2* ADC_ReadMillivolts(ADC_CH_BATTERY_LVL);

    if (mv >= BAT_MV_MAX)
    {
        return 100u;
    }
    if (mv <= BAT_MV_MIN)
    {
        return 0u;
    }

    /* Interpolation linéaire */
    return (uint8_t)(((uint32_t)(mv - BAT_MV_MIN) * 100u) /
                      (BAT_MV_MAX - BAT_MV_MIN));
}

/* -----------------------------------------------------------------------
 * ADC_ReadAveraged
 * --------------------------------------------------------------------- */
uint16_t ADC_ReadAveraged(adc_channel_t channel, uint8_t samples)
{
    uint32_t acc = 0u;
    uint8_t  i;

    if (samples == 0u) { samples = 1u; }

    for (i = 0u; i < samples; i++)
    {
        acc += ADC_ReadRaw(channel);
    }

    return (uint16_t)(acc / samples);
}