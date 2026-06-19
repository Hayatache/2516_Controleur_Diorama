/**
 * @file    adc_lib.h
 * @brief   Librairie ADC pour PIC32MX230F256D
 *
 * Canaux utilisés :
 *   - AN0  (RA0) : Light_Sensor_
 *   - AN8  (RC2) : Battery_lvl
 *
 * Référence : PIC32MX1XX/2XX Family Data Sheet (DS60001168)
 *
 * Configuration matérielle supposée :
 *   - Oscillateur système   : PBCLK = 40 MHz (adaptable)
 *   - Référence ADC         : AVDD / AVSS
 *   - Résolution            : 10 bits
 */

#ifndef ADC_H
#define ADC_H

#include <xc.h>
#include <stdint.h>
#include <stdbool.h>

/* -----------------------------------------------------------------------
 * Constantes publiques
 * --------------------------------------------------------------------- */

/** Résolution de l'ADC (10 bits ? valeurs 0?1023) */
#define ADC_RESOLUTION          1023u

/** Tension de référence positive en millivolts (AVDD = 3.3 V) */
#define ADC_VREF_MV             3300u

/**
 * Identifiants de canal ? utilisés avec toutes les fonctions de la lib.
 * Ajouter d'autres canaux ici si besoin.
 */
typedef enum
{
    ADC_CH_LIGHT_SENSOR = 0,   /**< AN0  ? RA0 ? Light_Sensor_ */
    ADC_CH_BATTERY_LVL  = 8,   /**< AN8  ? RC2 ? Battery_lvl   */
} adc_channel_t;

/* -----------------------------------------------------------------------
 * Prototypes publics
 * --------------------------------------------------------------------- */

/**
 * @brief  Initialise le module ADC.
 *
 * Configure les registres AD1CON1..3, AD1CHS, ANSEL et TRIS pour les
 * canaux AN0 et AN8. À appeler une seule fois au démarrage.
 */
void ADC_Init(void);

/**
 * @brief  Lit la valeur brute (0?1023) d'un canal.
 *
 * @param  channel  Canal à lire : ADC_CH_LIGHT_SENSOR ou ADC_CH_BATTERY_LVL
 * @return Valeur ADC sur 10 bits, ou 0 si canal invalide.
 */
uint16_t ADC_ReadRaw(adc_channel_t channel);

/**
 * @brief  Convertit une valeur brute en millivolts.
 *
 * @param  raw  Valeur brute issue de ADC_ReadRaw()
 * @return Tension en millivolts (0 ? ADC_VREF_MV).
 */
uint16_t ADC_RawToMillivolts(uint16_t raw);

/**
 * @brief  Lit directement la tension d'un canal en millivolts.
 *
 * Raccourci combinant ADC_ReadRaw() + ADC_RawToMillivolts().
 *
 * @param  channel  Canal à lire.
 * @return Tension en millivolts.
 */
uint16_t ADC_ReadMillivolts(adc_channel_t channel);

/**
 * @brief  Lit le niveau de batterie et retourne un pourcentage (0?100 %).
 *
 * Suppose VBAT_MAX = 3300 mV et VBAT_MIN = 2000 mV.
 * Modifier les constantes dans adc_lib.c selon votre topologie réelle.
 *
 * @return Pourcentage de charge 0?100, saturé aux bornes.
 */
uint8_t ADC_ReadBatteryPercent(void);

/**
 * @brief  Effectue N acquisitions et retourne la moyenne (anti-bruit).
 *
 * @param  channel  Canal à lire.
 * @param  samples  Nombre d'échantillons (1?32 recommandé).
 * @return Moyenne des valeurs brutes.
 */
uint16_t ADC_ReadAveraged(adc_channel_t channel, uint8_t samples);

#endif /* ADC_LIB_H */