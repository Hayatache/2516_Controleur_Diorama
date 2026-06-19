#include "Ges_PWM.h"

#include "app.h"
#include "peripheral/oc/plib_oc.h"


extern S_pwmSettings PWMData;

void Gestion_Moteur(){
    //enable du pont H
    PLIB_PORTS_PinWrite(PORTS_ID_0,HBridge_Standby__PORT,HBridge_Standby__PIN,true);
    
    //choix des angles 
    PWMData.AngleSettingS0 = -90;   // moteur 1
    PWMData.AngleSettingS1 = 0;     // moteur 2
    PWMData.SpeedSettingS0 = -50;   // servo 1
    PWMData.SpeedSettingS1 = 99;    // servo 2
    //execution des PWM
    GPWM_ExecPWM(&PWMData);
}


void GPWM_Initialize(S_pwmSettings *pData)
{
    pData->absSpeedS0 = 0 ;    // vitesse 0 à 99
    pData->absSpeedS1 = 0;    // vitesse 0 à 99
    pData->absAngleS0 = 0;    // Angle  0 à 180
    pData->absAngleS1 = 0;    // Angle  0 à 180
    pData->SpeedSettingS0 = 0; // consigne vitesse -99 à +99
    pData->SpeedSettingS1 = 0; // consigne vitesse -99 à +99
    pData->AngleSettingS0 = 0; // consigne angle  -90 à +90
    pData->AngleSettingS1 = 0; // consigne angle  -90 à +90
}


// Execution PWM et gestion moteur à partir des info dans structure
void GPWM_ExecPWM(S_pwmSettings *pData)
{
    static uint16_t PwmOC1 = 0; // pwm moteur b
    static uint16_t PwmOC2 = 0; // pwm servo 1
    static uint16_t PwmOC3 = 0; // pwm servo 2
    static uint16_t PwmOC4 = 0; // pwm moteur A
    uint16_t period;
    
    // =======================
    // MOTEUR S0
    // =======================


    if (pData->SpeedSettingS0 < 0)
    {
        // Enable H-Bridge
        PLIB_PORTS_PinWrite(PORTS_ID_0,
                            HBridge_Standby__PORT,
                            HBridge_Standby__PIN,
                            true);

        // Direction arrière
        PLIB_PORTS_PinWrite(PORTS_ID_0,
                            HBridge_BIN1__PORT,
                            HBridge_BIN1__PIN,
                            false);

        PLIB_PORTS_PinWrite(PORTS_ID_0,
                            HBridge_BIN2__PORT,
                            HBridge_BIN2__PIN,
                            true);
    }
    else if (pData->SpeedSettingS0 == 0)
    {
        // Standby OFF
        PLIB_PORTS_PinWrite(PORTS_ID_0,
                            HBridge_Standby__PORT,
                            HBridge_Standby__PIN,
                            false);
    }
    else
    {
        // Enable H-Bridge
        PLIB_PORTS_PinWrite(PORTS_ID_0,
                            HBridge_Standby__PORT,
                            HBridge_Standby__PIN,
                            true);

        // Direction avant
        PLIB_PORTS_PinWrite(PORTS_ID_0,
                            HBridge_BIN1__PORT,
                            HBridge_BIN1__PIN,
                            true);

        PLIB_PORTS_PinWrite(PORTS_ID_0,
                            HBridge_BIN2__PORT,
                            HBridge_BIN2__PIN,
                            false);
    }


    // =======================
    // MOTEUR S1
    // =======================

    if (pData->SpeedSettingS1 < 0)
    {
        // Enable H-Bridge
        PLIB_PORTS_PinWrite(PORTS_ID_0,
                            HBridge_Standby__PORT,
                            HBridge_Standby__PIN,
                            true);

        // Direction arrière
        PLIB_PORTS_PinWrite(PORTS_ID_0,
                            HBridge_AIN1__PORT,
                            HBridge_AIN1__PIN,
                            false);

        PLIB_PORTS_PinWrite(PORTS_ID_0,
                            HBridge_AIN2__PORT,
                            HBridge_AIN2__PIN,
                            true);
    }
    else if (pData->SpeedSettingS1 == 0)
    {
        // Standby OFF
        PLIB_PORTS_PinWrite(PORTS_ID_0,
                            HBridge_Standby__PORT,
                            HBridge_Standby__PIN,
                            false);
    }
    else
    {
        // Enable H-Bridge
        PLIB_PORTS_PinWrite(PORTS_ID_0,
                            HBridge_Standby__PORT,
                            HBridge_Standby__PIN,
                            true);

        // Direction avant
        PLIB_PORTS_PinWrite(PORTS_ID_0,
                            HBridge_AIN1__PORT,
                            HBridge_AIN1__PIN,
                            true);

        PLIB_PORTS_PinWrite(PORTS_ID_0,
                            HBridge_AIN2__PORT,
                            HBridge_AIN2__PIN,
                            false);
    }
    
    
    
    pData->absSpeedS0 = abs(pData->SpeedSettingS0) ;   
    pData->absSpeedS1 = abs(pData->SpeedSettingS1);    
    pData->absAngleS0 = (pData->AngleSettingS0 + 90);    
    pData->absAngleS1 = (pData->AngleSettingS1 + 90); 
    
    
    period = DRV_TMR2_PeriodValueGet();

    // Calcul de la largeur d'impulsion (Pulse Width) pour la sortie OC2 en fonction de la vitesse
    PwmOC1 = (pData->absSpeedS0 * period) / 100;
    // Calcul de la largeur d'impulsion (Pulse Width) pour la sortie OC2 en fonction de la vitesse
    PwmOC4 = (pData->absSpeedS1 * period) / 100;

    //modification de la largeur de pulse sur les OCs 
    PLIB_OC_PulseWidth16BitSet(OC_ID_1, PwmOC1);
    PLIB_OC_PulseWidth16BitSet(OC_ID_4, PwmOC4);


    // Calcul de la largeur d'impulsion (Pulse Width) pour la sortie OC3 en fonction de l'angle
    PwmOC2 = ((pData->absAngleS0 * PLAGEOC3 ) / PLAGE_ABS_ANGLE_MAX ) + OFFSET_OC3 ;
    PLIB_OC_PulseWidth16BitSet(OC_ID_2, PwmOC2);
    // Calcul de la largeur d'impulsion (Pulse Width) pour la sortie OC3 en fonction de l'angle
    PwmOC3 = ((pData->absAngleS1 * PLAGEOC3 ) / PLAGE_ABS_ANGLE_MAX ) + OFFSET_OC3 ;
    PLIB_OC_PulseWidth16BitSet(OC_ID_3, PwmOC3);
}
