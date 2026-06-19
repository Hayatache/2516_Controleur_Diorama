/*******************************************************************************
  MPLAB Harmony Application Source File
  
  Company:
    Microchip Technology Inc.
  
  File Name:
    app.c

  Summary:
    This file contains the source code for the MPLAB Harmony application.

  Description:
    This file contains the source code for the MPLAB Harmony application.  It 
    implements the logic of the application's state machine and it may call 
    API routines of other MPLAB Harmony modules in the system, such as drivers,
    system services, and middleware.  However, it does not call any of the
    system interfaces (such as the "Initialize" and "Tasks" functions) of any of
    the modules in the system or make any assumptions about when those functions
    are called.  That is the responsibility of the configuration-specific system
    files.
 *******************************************************************************/

// DOM-IGNORE-BEGIN
/*******************************************************************************
Copyright (c) 2013-2014 released Microchip Technology Inc.  All rights reserved.

Microchip licenses to you the right to use, modify, copy and distribute
Software only when embedded on a Microchip microcontroller or digital signal
controller that is integrated into your product or third party product
(pursuant to the sublicense terms in the accompanying license agreement).

You should refer to the license agreement accompanying this Software for
additional information regarding your rights and obligations.

SOFTWARE AND DOCUMENTATION ARE PROVIDED "AS IS" WITHOUT WARRANTY OF ANY KIND,
EITHER EXPRESS OR IMPLIED, INCLUDING WITHOUT LIMITATION, ANY WARRANTY OF
MERCHANTABILITY, TITLE, NON-INFRINGEMENT AND FITNESS FOR A PARTICULAR PURPOSE.
IN NO EVENT SHALL MICROCHIP OR ITS LICENSORS BE LIABLE OR OBLIGATED UNDER
CONTRACT, NEGLIGENCE, STRICT LIABILITY, CONTRIBUTION, BREACH OF WARRANTY, OR
OTHER LEGAL EQUITABLE THEORY ANY DIRECT OR INDIRECT DAMAGES OR EXPENSES
INCLUDING BUT NOT LIMITED TO ANY INCIDENTAL, SPECIAL, INDIRECT, PUNITIVE OR
CONSEQUENTIAL DAMAGES, LOST PROFITS OR LOST DATA, COST OF PROCUREMENT OF
SUBSTITUTE GOODS, TECHNOLOGY, SERVICES, OR ANY CLAIMS BY THIRD PARTIES
(INCLUDING BUT NOT LIMITED TO ANY DEFENSE THEREOF), OR OTHER SIMILAR COSTS.
 *******************************************************************************/
// DOM-IGNORE-END


// *****************************************************************************
// *****************************************************************************
// Section: Included Files 
// *****************************************************************************
// *****************************************************************************

#include "app.h"
#include "Mc32_I2cUtilCCS.h"
//#include "SDCard_WavReader_JMO.h"
#include "Ad5620.h"
#include "adc.h"
#include "peripheral/oc/plib_oc.h"
#include "PCA9625.h"
//#include "audio.h"
#include "GesS9.h"
#include <math.h>

#include "Ges_PWM.h"
#include "Ges_Led.h"
#include "Ges_Audio.h"
// *****************************************************************************
// *****************************************************************************
// Section: Global Data Definitions
// *****************************************************************************
// *****************************************************************************

// *****************************************************************************
/* Application Data

  Summary:
    Holds application data

  Description:
    This structure holds the application's data.

  Remarks:
    This structure should be initialized by the APP_Initialize function.
    
    Application strings and buffers are be defined outside this structure.
*/

APP_DATA appData;

// *****************************************************************************
// *****************************************************************************
// Section: Application Callback Functions
// *****************************************************************************
// *****************************************************************************

/* TODO:  Add any necessary callback functions.
*/

// *****************************************************************************
// *****************************************************************************
// Section: Application Local Functions
// *****************************************************************************
// *****************************************************************************

/* TODO:  Add any necessary local functions.
*/


// *****************************************************************************
// *****************************************************************************
// Section: Application Initialization and State Machine Functions
// *****************************************************************************
// *****************************************************************************

/*******************************************************************************
  Function:
    void APP_Initialize ( void )

  Remarks:
    See prototype in app.h.
 */

void APP_Initialize ( void )
{
    /* Place the App state machine in its initial state. */
    appData.state = APP_STATE_INIT;

    
    /* TODO: Initialize your application's state machine and other
     * parameters.
     */
}

/******************************************************************************
  Function:
    void APP_Tasks ( void )

  Remarks:
    See prototype in app.h.
 */

bool light_hysteresis = true;

extern bool LedSequenceChanged;
Module Module_enable; 

PCA9635_Dev PCA9635_drv0;   /* chip adresse 0x00 */
PCA9635_Dev PCA9635_drv1;   /* chip adresse 0x01 */

PCA9635_Dev all_off;

S_pwmSettings PWMData;



bool OC_stop_start = true;


void APP_Tasks ( void )
{
    static uint16_t light_raw, light_mv;
    static uint16_t bat_mv;
    static uint8_t  bat_pct;
    static uint16_t light_avg;
    static uint8_t Mode = 0;
    static uint16_t compteur_bat = 0;
    /* Check the application's current state. */
    switch ( appData.state )
    {
        /* Application's initial state. */
        case APP_STATE_INIT:
        {
            DRV_TMR0_Start(); 
            DRV_TMR1_Start(); 
            DRV_TMR2_Start(); 
            DRV_TMR3_Start(); 
            
            ADC_Init();
            
            PLIB_PORTS_PinSet(PORTS_ID_0, PORT_CHANNEL_B, PORTS_BIT_POS_10);
            PLIB_PORTS_PinClear(PORTS_ID_0, PORT_CHANNEL_A, PORTS_BIT_POS_7);
            //SDCard_WavReader_Initialize();
            i2c_init(1);
            S9Init();


            //PCA9635_AddLedGroup(0x01,0,&PCA9625_led_drv1);
            DRV_OC0_Start();
            DRV_OC1_Start();
            DRV_OC2_Start();
            DRV_OC3_Start();
            
            GPWM_Initialize(&PWMData);

            
                        /* Init driver (shadow registers + hardware) */
            PCA9635_HardwareInit(0x00, &PCA9635_drv0);
            PCA9635_HardwareInit(0x01, &PCA9635_drv1);
 
            /* Toutes les LEDs éteintes au démarrage */
            PCA9635_AllOff(0x00, &PCA9635_drv0);
            PCA9635_AllOff(0x01, &PCA9635_drv1);
            AD5620_Init();
            
            APP_LedUser();
            
            appData.state = APP_STATE_WAIT;
            
            
            PLIB_PORTS_PinWrite(PORTS_ID_0, PORT_CHANNEL_B, PORTS_BIT_POS_7,false);
            PLIB_PORTS_PinWrite(PORTS_ID_0, PORT_CHANNEL_A, PORTS_BIT_POS_8,false);
            
            //shutdown aop
            PLIB_PORTS_PinWrite(PORTS_ID_0, PORT_CHANNEL_B, PORTS_BIT_POS_5,true);
            
            Module_enable.Audio =   Is_disable;
            Module_enable.Motor =   Is_disable;
            Module_enable.Servo =   Is_disable;
            Module_enable.Led   =   Is_disable;
            break;
        }

        case APP_STATE_SERVICE_TASKS:
        {
            

            /* ---- Lecture brute + tension du capteur de lumière ---- */
            light_raw = ADC_ReadRaw(ADC_CH_LIGHT_SENSOR);
            light_mv  = ADC_RawToMillivolts(light_raw);

            /* ---- Lecture de la tension batterie ---- */
            bat_mv  = (2* ADC_ReadMillivolts(ADC_CH_BATTERY_LVL))+100;
            bat_pct = ADC_ReadBatteryPercent();
            //mode suivant 
            if(S9IsOK()){
                S9ClearOK();
                
                if(Mode <= 2){
                    Mode ++;
                }
                else{
                    Mode = MODE_0;
                }
            }
            //mode precedent
            if(S9IsDoubleClick())
            {
                S9ClearDoubleClick();
                if(Mode >= 1){
                    Mode --;
                }
                else{
                    Mode = MODE_3;
                }
            }
            //enable audio
            if(S9IsESC()){
                S9ClearESC();
                //shutdown aop
                PLIB_PORTS_PinToggle(PORTS_ID_0, PORT_CHANNEL_B, PORTS_BIT_POS_5);
                if(Module_enable.Audio == Is_disable){
                    Module_enable.Audio = Is_enable;
                }
                else{
                    Module_enable.Audio = Is_disable;
                }
            }
            
            //fonction qui gere le clignotement des modes sur la led de vie pour que l'utilisateur puisse savoir dans quel mode il se trouve
            LedModeDisplay(Mode);
            
            switch(Mode){
                //IDLE
                case MODE_0:
                    Module_enable.Motor =   Is_disable;
                    Module_enable.Servo =   Is_disable;
                    Module_enable.Led   =   Is_disable;
                    break;
                // Led
                case MODE_1:
                    Module_enable.Motor =   Is_disable;
                    Module_enable.Servo =   Is_disable;
                    Module_enable.Led   =   Is_enable;
                    LedSequenceChanged = true;
                    
                    break;
                case MODE_2:
                //moteur
                    Module_enable.Motor =   Is_enable;
                    Module_enable.Servo =   Is_enable;
                    Module_enable.Led   =   Is_disable;
                    break;
                case MODE_3:
                //Led et Moteur
                    Module_enable.Motor =   Is_enable;
                    Module_enable.Servo =   Is_enable;
                    Module_enable.Led   =   Is_enable;
                    LedSequenceChanged = true;
                    break;
            }
            
            //si on est a 2900mV ou que l'hysterese est en true
            if(light_mv >= 2900 || light_hysteresis ){
                //ca veut dire qu'il y a trop de lumiere et on eteint les led
                Module_enable.Led   =   Is_disable;
                light_hysteresis = true;
            }
            //si la tension est redescendu a 2800mV 
            if(light_mv <= 2800 ){
                //on reset l'hysterese de la lumiere
                light_hysteresis = false;
            }
            
            //si on est allé dans le timer2, cela veut dire que 10ms se sont ecouler
            if(APP_Get_Flag_TMR2()){
                //on clear de flage du timer 2
                APP_Clear_Flag_TMR2();
                if(Module_enable.Motor == Is_enable){
                    //on va dans la fonction qui gere la sequences des moteurs
                    Gestion_Moteur();
                    //lors du premier passage on allume les deux oc 
                    if(OC_stop_start == true){
                        DRV_OC2_Start();
                        DRV_OC3_Start();
                        OC_stop_start = false;
                    }

                }
                else{
                    // disable H-Bridge
                    PLIB_PORTS_PinWrite(PORTS_ID_0,HBridge_Standby__PORT,HBridge_Standby__PIN,false);
                    //lors du premier passage, on stop les deux Oc 
                    if(OC_stop_start == false){
                        DRV_OC2_Stop();
                        DRV_OC3_Stop();
                        OC_stop_start = true;
                    }
                }

                //si les leds sont actives
                if(Module_enable.Led == Is_enable){
                    //on va dans la fonction qui gere la sequence des leds
                    Gestion_Led();
                }
                else{
                    //sinon on eteint les deux drivers
                    PCA9635_AllOff(0x00, &all_off);
                    PCA9635_AllOff(0x01, &all_off);
                }
            }
            
            //si la batterie est au dessus ou egal a 21 pourcent et que la batterie est inferieur a 50%
            if(bat_pct <= 50 && bat_pct >= 21){
                //on allume la led de gestion de la batterie
                PLIB_PORTS_PinWrite(PORTS_ID_0, PORT_CHANNEL_A, PORTS_BIT_POS_7,true);
            }            
            else if(bat_pct <= 20){
                //si la batterie est en dessous de 20% de charge,
                //on fait clignoter la led a une frequence de 1Hz
                
                //check si le compteur de temps est a 500ms
                if(compteur_bat >= BATTERY_ON_OFF_MS ){
                    //si oui on toggle la led 
                    PLIB_PORTS_PinToggle(PORTS_ID_0, PORT_CHANNEL_A, PORTS_BIT_POS_7);
                    //reset du compteur de batterie
                    compteur_bat = 0;
                }
                else{
                    //sinon on incremente le compteur
                    compteur_bat++;
                }
            }
            else{
                //dans le cas ou la batterie est superieur a 50%, on eteint la led indicatrice
                PLIB_PORTS_PinWrite(PORTS_ID_0, PORT_CHANNEL_A, PORTS_BIT_POS_7,false);
            }
            
            //dans le cas ou l'audio est activé
            if(Module_enable.Audio == Is_enable){
                    //on va dans la fonction qui fait la gestion des sequences audio
                    Gestion_Audio();
                }
                else{
                    //sinon on set la tension de l'ADC à 0
                    AD5620_SetVoltage(0);
                }

            //retour dans le wait
            appData.state = APP_STATE_WAIT;


            break;
        }
        
        case APP_STATE_WAIT:
        {
        
            break;
        }

        /* TODO: implement your application state machine.*/
        

        /* The default state should never be executed. */
        default:
        {
            /* TODO: Handle error in application's state machine. */
            break;
        }
    }
}

  void APP_UpdateState(APP_STATES newState){
     appData.state = newState;
 }

  
  void APP_LedUser(void)
{
    /* --- Exemples, à remplacer par votre logique applicative --- */
 
    /* LED 0 : allumée pleine puissance */
    PCA9635_SetLedOn(0, &PCA9635_drv1);
 
    /* LED 1 : éteinte */
    PCA9635_SetLedOff(1, &PCA9635_drv1);
 
    /* LED 2 : PWM individuel à 50% (~128/255) */
    PCA9635_SetLedPwm(2, 128, &PCA9635_drv1);
 
    /* LEDs 4 et 5 : contrôlées par le groupe */
    PCA9635_AddToGroup(4, &PCA9635_drv1);
    PCA9635_AddToGroup(5, &PCA9635_drv1);
 
    /* Luminosité du groupe à 25% (~64/255) */
    PCA9635_SetGroupPwm(64, &PCA9635_drv1);
 
}
  

  bool Flag_TMR_2 = false;
          
bool APP_Get_Flag_TMR2(){
    return Flag_TMR_2;
}
void APP_Set_Flag_TMR2(){
    Flag_TMR_2 = true;
}
void APP_Clear_Flag_TMR2(){
    Flag_TMR_2 = false;
}


void LedModeDisplay(uint8_t mode)
{
    static uint32_t timer = 0;
    static uint8_t blinkCount = 0;
    static uint8_t state = 0;

    if (mode > 3)
        mode = 3;

    if (timer > 0)
    {
        timer--;
        return;
    }

    switch(state)
    {
        // Allumage LED
        case 0:
            PLIB_PORTS_PinWrite(PORTS_ID_0, PORT_CHANNEL_B, PORTS_BIT_POS_10,true);
            timer = LED_ON_TIME_MS;
            state = 1;
            break;

        // Extinction LED
        case 1:
            PLIB_PORTS_PinWrite(PORTS_ID_0, PORT_CHANNEL_B, PORTS_BIT_POS_10,false);
            blinkCount++;

            if (blinkCount >= (mode + 1))
            {
                blinkCount = 0;
                timer = LED_PAUSE_MS;
                state = 2;
            }
            else
            {
                timer = LED_OFF_TIME_MS;
                state = 0;
            }
            break;

        // Fin de séquence
        case 2:
            state = 0;
            break;
    }
}

/*******************************************************************************
 End of File
 */
