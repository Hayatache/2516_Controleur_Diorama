/* ************************************************************************** */
/**
 * @file    PCA9635.h
 * @brief   Driver pour le contrôleur de LEDs PCA9635 via I2C
 *
 * Ce driver gère jusqu'à 16 LEDs par chip en mode courant-sink.
 * Il supporte le contrôle on/off individuel, le PWM individuel,
 * le PWM de groupe (GRPPWM), ainsi que la mise en veille.
 *
 * Principe "shadow registers + flush explicite" :
 *   - Les fonctions Set* et AddToGroup ne font que modifier la structure
 *     en RAM (PCA9635_Dev). Aucun accès I2C n'est effectué.
 *   - Appelez PCA9635_FlushLedOut() pour envoyer les registres LEDOUTx.
 *   - Appelez PCA9635_FlushPwm()    pour envoyer les 16 PWM + GRPPWM.
 *   - Appelez PCA9635_FlushAll()    pour tout envoyer en une seule passe.
 */
/* ************************************************************************** */

#ifndef PCA9625_H
#define PCA9625_H

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ========================================================================== */
/* Adresses I2C (7 bits, sans le bit R/W)                                     */
/* ========================================================================== */

#define PCA9635_ADDR_0    0x00   /**< A5..A0 = 000000 */
#define PCA9635_ADDR_1    0x01   /**< A5..A0 = 000001 */

/* ========================================================================== */
/* Registres internes PCA9635                                                 */
/* ========================================================================== */

#define PCA9635_REG_MODE1       0x00
#define PCA9635_REG_MODE2       0x01
#define PCA9635_REG_PWM_BASE    0x02   /**< PWM0..PWM15 : 0x02..0x11 */
#define PCA9635_REG_GRPPWM      0x12
#define PCA9635_REG_GRPFREQ     0x13
#define PCA9635_REG_LEDOUT0     0x14
#define PCA9635_REG_LEDOUT1     0x15
#define PCA9635_REG_LEDOUT2     0x16
#define PCA9635_REG_LEDOUT3     0x17

/* ========================================================================== */
/* Valeurs de contrôle du registre de commande                                */
/* ========================================================================== */

/** Auto-increment activé sur tous les registres, départ LEDOUT0 */
#define PCA9635_AI_LEDOUT0      0x94

/** Auto-increment activé sur tous les registres, départ MODE1 */
#define PCA9635_AI_MODE1        0x80

/** Auto-increment activé sur tous les registres, départ PWM0 */
#define PCA9635_AI_PWM0         0xA2

/* ========================================================================== */
/* Mode LED (2 bits par LED dans LEDOUTx)                                     */
/* ========================================================================== */

#define PCA9635_LED_OFF         0b00   /**< LED éteinte                       */
#define PCA9635_LED_FULL_ON     0b01   /**< LED pleine puissance (sans PWM)   */
#define PCA9635_LED_INDIV_PWM   0b10   /**< Contrôlée par PWMx individuel     */
#define PCA9635_LED_GROUP_PWM   0b11   /**< Contrôlée par PWMx + GRPPWM       */

/* ========================================================================== */
/* Valeurs MODE1                                                               */
/* ========================================================================== */

#define PCA9635_MODE1_NORMAL    0x00   /**< Mode normal (oscillateur actif)   */
#define PCA9635_MODE1_SLEEP     0x10   /**< Mode veille (oscillateur arrêté)  */

/* ========================================================================== */
/* Valeurs MODE2                                                               */
/* ========================================================================== */

#define PCA9635_MODE2_OPENDRAIN 0x00   /**< Sorties open-drain                */
#define PCA9635_MODE2_TOTEM     0x04   /**< Sorties totem-pole                */
#define PCA9635_MODE2_INVRT     0x10   /**< Logique inversée                  */

/* ========================================================================== */
/* Nombre maximum de LEDs                                                     */
/* ========================================================================== */

#define PCA9635_LED_COUNT       16

/* ========================================================================== */
/* Types                                                                      */
/* ========================================================================== */

/**
 * @brief Registre LEDOUTx : 4 LEDs × 2 bits de mode dans un uint8_t.
 */
typedef union
{
    struct
    {
        uint8_t Led0 : 2;
        uint8_t Led1 : 2;
        uint8_t Led2 : 2;
        uint8_t Led3 : 2;
    };
    uint8_t Raw;
} PCA9635_LedOut;

/**
 * @brief Registres PWM de 4 LEDs consécutives (accès individuel ou brut).
 */
typedef union
{
    struct
    {
        uint8_t Led0;
        uint8_t Led1;
        uint8_t Led2;
        uint8_t Led3;
    };
    uint32_t Raw;
} PCA9635_PwmGroup;

/**
 * @brief État complet d'un chip PCA9635 (shadow registers).
 *
 * Ce contexte est maintenu en RAM et reflète l'état courant du chip.
 * Il doit être initialisé avec PCA9635_Init() avant toute utilisation.
 *
 * Aucune fonction Set* n'écrit sur le bus I2C : toutes les modifications
 * restent en RAM jusqu'à l'appel d'une fonction Flush*.
 */
typedef struct
{
    PCA9635_LedOut   ledout[4];   /**< Shadow de LEDOUT0..LEDOUT3            */
    PCA9635_PwmGroup pwm[4];      /**< Shadow de PWM0-3, 4-7, 8-11, 12-15   */
    uint8_t          grppwm;      /**< Shadow de GRPPWM                      */
} PCA9635_Dev;


void PCA9635_Init(PCA9635_Dev *dev);
/**
 * @brief  Initialise le chip via I2C (MODE1 normal, MODE2 open-drain).
 * @note   Effectue un flush complet après l'init matérielle.
 */
void PCA9635_HardwareInit(uint8_t addr, PCA9635_Dev *dev);

/* ---------- Contrôle global ------------------------------------------------ */

/**
 * @brief  Allume toutes les LEDs en mode FULL_ON puis flush les LEDOUTx.
 */
void PCA9635_AllOn(uint8_t addr, PCA9635_Dev *dev);

/**
 * @brief  Éteint toutes les LEDs puis flush les LEDOUTx.
 */
void PCA9635_AllOff(uint8_t addr, PCA9635_Dev *dev);

/**
 * @brief  Met le chip en veille (oscillateur arrêté, consommation réduite).
 * @note   Envoie directement sur I2C (commande de contrôle immédiate).
 */
void PCA9635_Sleep(uint8_t addr);

/**
 * @brief  Réveille le chip (reprise du mode normal).
 * @note   Envoie directement sur I2C (commande de contrôle immédiate).
 */
void PCA9635_Wakeup(uint8_t addr);

/* ---------- Setters (shadow registers uniquement, pas d'I2C) -------------- */

/**
 * @brief  Marque une LED en mode FULL_ON dans le shadow register.
 * @note   Appeler PCA9635_FlushLedOut() pour appliquer sur le chip.
 * @param  led  Numéro de LED (0?15).
 */
void PCA9635_SetLedOn(uint8_t led, PCA9635_Dev *dev);

/**
 * @brief  Marque une LED en mode OFF dans le shadow register.
 * @note   Appeler PCA9635_FlushLedOut() pour appliquer sur le chip.
 * @param  led  Numéro de LED (0?15).
 */
void PCA9635_SetLedOff(uint8_t led, PCA9635_Dev *dev);

/**
 * @brief  Configure une LED en PWM individuel dans le shadow register.
 * @note   Appeler PCA9635_FlushLedOut() et PCA9635_FlushPwm() pour appliquer.
 * @param  led  Numéro de LED (0?15).
 * @param  pwm  Valeur PWM (0 = éteint, 255 = pleine puissance).
 */
void PCA9635_SetLedPwm(uint8_t led, uint8_t pwm, PCA9635_Dev *dev);

/* ---------- Contrôle de groupe (GRPPWM) ------------------------------------ */

/**
 * @brief  Ajoute une LED au groupe (mode GROUP_PWM) dans le shadow register.
 * @note   Le PWM individuel de la LED est mis à 0xFF (GRPPWM seul maître).
 *         Appeler PCA9635_FlushLedOut() et PCA9635_FlushPwm() pour appliquer.
 * @param  led  Numéro de LED (0?15).
 */
void PCA9635_AddToGroup(uint8_t led, PCA9635_Dev *dev);

/**
 * @brief  Stocke la valeur GRPPWM dans le shadow register.
 * @note   Appeler PCA9635_FlushPwm() pour appliquer sur le chip.
 * @param  pwm  Valeur PWM de groupe (0?255).
 */
void PCA9635_SetGroupPwm(uint8_t pwm, PCA9635_Dev *dev);

/* ---------- Flush (envoi I2C effectif) ------------------------------------ */

/**
 * @brief  Envoie les 4 registres LEDOUTx vers le chip en une transaction.
 */
void PCA9635_FlushLedOut(uint8_t addr, const PCA9635_Dev *dev);

/**
 * @brief  Envoie les 16 registres PWMx + GRPPWM vers le chip en une transaction.
 */
void PCA9635_FlushPwm(uint8_t addr, const PCA9635_Dev *dev);

/**
 * @brief  Flush complet : LEDOUTx puis PWMx + GRPPWM.
 * @note   Équivaut à PCA9635_FlushLedOut() suivi de PCA9635_FlushPwm().
 */
void PCA9635_FlushAll(uint8_t addr, const PCA9635_Dev *dev);

#ifdef __cplusplus
}
#endif

#endif /* PCA9625_H */