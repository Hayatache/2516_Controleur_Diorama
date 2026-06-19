#include "Ges_Led.h"
#include "PCA9625.h"
#include "app.h"

bool LedSequenceChanged = true;
extern PCA9635_Dev PCA9635_drv0;   /* Structure memoire Driver 0 */
extern PCA9635_Dev PCA9635_drv1;   /* Structure memoire Driver 1 */

void Gestion_Led(void)
{
    static uint8_t currentLed = 0;   // Index de la LED actuellement affichée (0 à 31)
    static uint32_t compteur = 0;    // Compteur servant à ralentir l'execution
    uint8_t i;

    // Incrémentation du compteur à chaque appel de la fonction
    compteur++;

    // Exécution du chenillard toutes les 10 fois
    if(compteur >= 10)
    {
        // Remise à zéro du compteur
        compteur = 0;

        /*--------------------------------------------------------------
         * Extinction de toutes les LEDs des deux PCA9635
         *-------------------------------------------------------------*/
        for(i = 0; i < 16; i++)
        {
            PCA9635_SetLedOff(i, &PCA9635_drv0);
            PCA9635_SetLedOff(i, &PCA9635_drv1);
        }

        /*--------------------------------------------------------------
         * Allumage de la LED courante
         *
         * Les LEDs 0 à 15 sont pilotées par PCA9635_drv0
         * Les LEDs 16 à 31 sont pilotées par PCA9635_drv1
         *-------------------------------------------------------------*/
        if(currentLed < 16)
        {
            PCA9635_SetLedOn(currentLed, &PCA9635_drv0);
        }
        else
        {
            PCA9635_SetLedOn(currentLed - 16, &PCA9635_drv1);
        }

        /*--------------------------------------------------------------
         * Envoi des nouvelles valeurs vers les deux PCA9635
         *-------------------------------------------------------------*/
        PCA9635_FlushAll(PCA9635_ADDR_0, &PCA9635_drv0);
        PCA9635_FlushAll(PCA9635_ADDR_1, &PCA9635_drv1);

        /*--------------------------------------------------------------
         * Passage à la LED suivante du chenillard
         *-------------------------------------------------------------*/
        currentLed++;

        /*--------------------------------------------------------------
         * Retour à la première LED lorsque la dernière
         * LED (31) a été affichée
         *-------------------------------------------------------------*/
        if(currentLed >= 32)
        {
            currentLed = 0;
        }
    }
}
