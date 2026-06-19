/* ************************************************************************** */
/**
 * @file    PCA9635.c
 * @brief   Implémentation du driver PCA9635
 *
 * Principe "shadow registers + flush explicite" :
 *   Les fonctions Set* et AddToGroup ne font que modifier la struct PCA9635_Dev
 *   en RAM. L'accès I2C est différé jusqu'à l'appel d'une fonction Flush*.
 *
 *   Séquence typique :
 *     PCA9635_SetLedPwm(3, 128, &dev);   // RAM seulement
 *     PCA9635_SetLedPwm(7, 200, &dev);   // RAM seulement
 *     PCA9635_SetGroupPwm(64, &dev);     // RAM seulement
 *     PCA9635_FlushAll(addr, &dev);      // une seule rafale I2C
 */
/* ************************************************************************** */

#include "PCA9625.h"
#include "Mc32_I2cUtilCCS.h"
#include <string.h>


 
/* -------------------------------------------------------------------------- */
void PCA9635_Init(PCA9635_Dev *dev)
{
    memset(dev, 0, sizeof(*dev));
}
/**
 * @brief  Retourne un pointeur sur le registre LEDOUTx contenant la LED.
 * @param  dev  Contexte du chip.
 * @param  led  Numéro de LED (0?15).
 */
static inline PCA9635_LedOut *_ledout_of(PCA9635_Dev *dev, uint8_t led)
{
    return &dev->ledout[led >> 2];   /* led / 4 */
}

/**
 * @brief  Retourne un pointeur sur le groupe PWM contenant la LED.
 */
static inline PCA9635_PwmGroup *_pwmgrp_of(PCA9635_Dev *dev, uint8_t led)
{
    return &dev->pwm[led >> 2];
}

/**
 * @brief  Écrit les bits de mode (2 bits) d'une LED dans son registre LEDOUTx.
 * @param  reg    Pointeur sur le registre LEDOUTx.
 * @param  index  Position dans le registre (0?3).
 * @param  mode   Valeur PCA9635_LED_* (2 bits).
 */
static void _set_led_mode(PCA9635_LedOut *reg, uint8_t index, uint8_t mode)
{
    reg->Raw &= ~(0x03u << (index * 2));
    reg->Raw |=  (mode  << (index * 2));
}

/**
 * @brief  Envoie MODE1 et MODE2 en une seule transaction auto-increment.
 */
static void _write_modes(uint8_t write_addr, uint8_t mode1, uint8_t mode2)
{
    i2c_start();
    i2c_write(write_addr);
    i2c_write(PCA9635_AI_MODE1);
    i2c_write(mode1);
    i2c_write(mode2);
    i2c_stop();
}

/* -------------------------------------------------------------------------- */
void PCA9635_HardwareInit(uint8_t addr, PCA9635_Dev *dev)
{
    PCA9635_Init(dev);

    uint8_t w = addr << 1;

    /* MODE1 = normal, MODE2 = open-drain */
    _write_modes(w, PCA9635_MODE1_NORMAL, PCA9635_MODE2_OPENDRAIN);

    /* Synchronise le chip avec l'état initial (tout éteint, PWM = 0) */
    PCA9635_FlushAll(addr, dev);
}

/* ========================================================================== */
/* API publique ? Contrôle global                                             */
/* ========================================================================== */

/* -------------------------------------------------------------------------- */
void PCA9635_Sleep(uint8_t addr)
{
    /* Commande immédiate : pas de notion de shadow pour les modes de veille */
    _write_modes(addr << 1, PCA9635_MODE1_SLEEP, PCA9635_MODE2_OPENDRAIN);
}

/* -------------------------------------------------------------------------- */
void PCA9635_Wakeup(uint8_t addr)
{
    _write_modes(addr << 1, PCA9635_MODE1_NORMAL, PCA9635_MODE2_OPENDRAIN);
}

/* -------------------------------------------------------------------------- */
void PCA9635_AllOn(uint8_t addr, PCA9635_Dev *dev)
{
    uint8_t i;
    for (i = 0; i < 4; i++)
        dev->ledout[i].Raw = 0x55;   /* 0b01_01_01_01 : FULL_ON × 4 */

    PCA9635_FlushLedOut(addr, dev);
}

/* -------------------------------------------------------------------------- */
void PCA9635_AllOff(uint8_t addr, PCA9635_Dev *dev)
{
    uint8_t i;
    for (i = 0; i < 4; i++)
        dev->ledout[i].Raw = 0x00;

    PCA9635_FlushLedOut(addr, dev);
}

/* ========================================================================== */
/* API publique ? Setters (shadow registers, pas d'I2C)                      */
/* ========================================================================== */

/* -------------------------------------------------------------------------- */
void PCA9635_SetLedOn(uint8_t led, PCA9635_Dev *dev)
{
    if (led >= PCA9635_LED_COUNT)
        return;

    _set_led_mode(_ledout_of(dev, led), led & 0x03, PCA9635_LED_FULL_ON);
}

/* -------------------------------------------------------------------------- */
void PCA9635_SetLedOff(uint8_t led, PCA9635_Dev *dev)
{
    if (led >= PCA9635_LED_COUNT)
        return;

    _set_led_mode(_ledout_of(dev, led), led & 0x03, PCA9635_LED_OFF);
}

/* -------------------------------------------------------------------------- */
void PCA9635_SetLedPwm(uint8_t led, uint8_t pwm, PCA9635_Dev *dev)
{
    if (led >= PCA9635_LED_COUNT)
        return;

    /* Mode individuel PWM dans le shadow LEDOUTx */
    _set_led_mode(_ledout_of(dev, led), led & 0x03, PCA9635_LED_INDIV_PWM);

    /* Valeur PWM dans le shadow PwmGroup */
    uint8_t *p = (uint8_t *)&_pwmgrp_of(dev, led)->Raw;
    p[led & 0x03] = pwm;
}

/* -------------------------------------------------------------------------- */
void PCA9635_AddToGroup(uint8_t led, PCA9635_Dev *dev)
{
    if (led >= PCA9635_LED_COUNT)
        return;

    /* Mode GROUP_PWM dans le shadow LEDOUTx */
    _set_led_mode(_ledout_of(dev, led), led & 0x03, PCA9635_LED_GROUP_PWM);

    /* PWM individuel à pleine puissance pour que GRPPWM soit seul maître */
    uint8_t *p = (uint8_t *)&_pwmgrp_of(dev, led)->Raw;
    p[led & 0x03] = 0xFF;
}

/* -------------------------------------------------------------------------- */
void PCA9635_SetGroupPwm(uint8_t pwm, PCA9635_Dev *dev)
{
    dev->grppwm = pwm;
}

/* ========================================================================== */
/* (envoi I2C effectif)                                 */
/* ========================================================================== */

/* -------------------------------------------------------------------------- */
void PCA9635_FlushLedOut(uint8_t addr, const PCA9635_Dev *dev)
{
    /* 4 registres LEDOUTx en une seule transaction auto-increment */
    i2c_start();
    i2c_write(addr << 1);
    i2c_write(PCA9635_AI_LEDOUT0);
    i2c_write(dev->ledout[0].Raw);
    i2c_write(dev->ledout[1].Raw);
    i2c_write(dev->ledout[2].Raw);
    i2c_write(dev->ledout[3].Raw);
    i2c_stop();
}

/* -------------------------------------------------------------------------- */
void PCA9635_FlushPwm(uint8_t addr, const PCA9635_Dev *dev)
{
    uint8_t i;
    const uint8_t *pwm = (const uint8_t *)dev->pwm;   /* 16 octets contigus */

    /* 16 registres PWMx + GRPPWM en une seule transaction auto-increment */
    i2c_start();
    i2c_write(addr << 1);
    i2c_write(PCA9635_AI_PWM0);
    for (i = 0; i < PCA9635_LED_COUNT; i++)
        i2c_write(pwm[i]);
    i2c_write(dev->grppwm);
    i2c_stop();
}

/* -------------------------------------------------------------------------- */
void PCA9635_FlushAll(uint8_t addr, const PCA9635_Dev *dev)
{
    PCA9635_FlushLedOut(addr, dev);
    PCA9635_FlushPwm(addr, dev);
}