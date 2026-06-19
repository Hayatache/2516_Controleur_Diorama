#ifndef GES_PWM_H
#define GES_PWM_H

#include <stdint.h>
#include <stdbool.h>

void Gestion_Moteur();

typedef struct {
    uint8_t absSpeedS0;    // vitesse 0 à 99
    uint8_t absSpeedS1;    // vitesse 0 à 99
    uint8_t absAngleS0;    // Angle  0 à 180
    uint8_t absAngleS1;    // Angle  0 à 180
    int8_t SpeedSettingS0; // consigne vitesse -99 à +99
    int8_t SpeedSettingS1; // consigne vitesse -99 à +99
    int8_t AngleSettingS0; // consigne angle  -90 à +90
    int8_t AngleSettingS1; // consigne angle  -90 à +90
} S_pwmSettings;

#define PLAGEOC3 9000
#define PLAGE_ABS_ANGLE_MAX 180
#define OFFSET_OC3 2999
void GPWM_ExecPWM(S_pwmSettings *pData);
/*** Définition de la structure ***/
void GPWM_Initialize(S_pwmSettings *pData);

#endif
