/* ************************************************************************** */
/** Descriptive File Name

  @Company
    Company Name

  @File Name
    filename.c

  @Summary
    Brief description of the file.

  @Description
    Describe the purpose of this file.
 */
/* ************************************************************************** */

/* ************************************************************************** */
/* ************************************************************************** */
/* Section: Included Files                                                    */
/* ************************************************************************** */
/* ************************************************************************** */

/* This section lists the other files that are included in this file.
 */

/* TODO:  Include other files here if needed. */
#include "GesS9.h"
#include "Mc32Debounce.h"

/* ************************************************************************** */
/* ************************************************************************** */
/* Section: File Scope or Global Data                                         */
/* ************************************************************************** */
/* ************************************************************************** */

/*  A brief description of a section can be given directly below the section
    banner.
 */
typedef struct {
    uint8_t Inc : 1;
    uint8_t Dec : 1;
    uint8_t OK  : 1;
    uint8_t ESC : 1;
    uint8_t DoubleClick : 1;
    uint8_t NoActivity : 1;
    uint8_t WaitSecondClick : 1;

    uint16_t PressDuration;
    uint16_t InactivityDuration;
    uint16_t DoubleClickTimer;
} S_Pec12_Descriptor;

S_SwitchDescriptor DescrS9;

S_Pec12_Descriptor S9;
/* ************************************************************************** */
/** Descriptive Data Item Name

  @Summary
    Brief one-line summary of the data item.
    
  @Description
    Full description, explaining the purpose and usage of data item.
    <p>
    Additional description in consecutive paragraphs separated by HTML 
    paragraph breaks, as necessary.
    <p>
    Type "JavaDoc" in the "How Do I?" IDE toolbar for more information on tags.
    
  @Remarks
    Any additional remarks
 */


void ScanS9(bool ValS9)
{
    // Traitement antirebond
    DoDebounce(&DescrS9, ValS9);

    // Gestion attente deuxième clic
    if(S9.WaitSecondClick)
    {
        S9.DoubleClickTimer++;

        // Aucun deuxième clic reçu dans le délai
        if(S9.DoubleClickTimer >= 300)
        {
            S9.OK = 1;

            S9.WaitSecondClick = 0;
            S9.DoubleClickTimer = 0;
        }
    }

    // Bouton appuyé
    if(ValS9 == 0)
    {
        S9.PressDuration++;
    }

    // Bouton relâché
    if(DebounceIsReleased(&DescrS9))
    {
        // Appui long
        if(S9.PressDuration >= 1000)
        {
            S9.ESC = 1;

            // Annule un éventuel simple clic en attente
            S9.WaitSecondClick = 0;
            S9.DoubleClickTimer = 0;
        }
        else
        {
            // Appui court
            if(S9.WaitSecondClick)
            {
                // Deuxième clic détecté
                S9.DoubleClick = 1;

                S9.WaitSecondClick = 0;
                S9.DoubleClickTimer = 0;
            }
            else
            {
                // Premier clic : on attend de voir
                // si un deuxième clic arrive
                S9.WaitSecondClick = 1;
                S9.DoubleClickTimer = 0;
            }
        }

        S9.PressDuration = 0;
    }

    DebounceClearPressed(&DescrS9);
    DebounceClearReleased(&DescrS9);
}
//       S9IsOK         true indique action OK
bool S9IsOK    (void) {
   return (S9.OK);
}

//       S9IsDoubleClick     true indique action Double click
bool S9IsDoubleClick(void)
{
    return S9.DoubleClick;
}

//       S9IsESC        true indique action ESC
bool S9IsESC    (void) {
   return (S9.ESC);
}

//       S9ClearOK      annule indication action OK
void S9ClearOK   (void) {
   S9.OK = 0;
}

//       S9ClearESC     annule indication action ESC
void S9ClearESC   (void) {
   S9.ESC = 0;
}

//       S9ClearClick     annule indication action Double click

void S9ClearDoubleClick(void)
{
    S9.DoubleClick = 0;
}

void S9Init(void)
{
    DebounceInit(&DescrS9);

    S9.Inc = 0;
    S9.Dec = 0;
    S9.OK = 0;
    S9.ESC = 0;
    S9.DoubleClick = 0;
    S9.NoActivity = 0;

    S9.WaitSecondClick = 0;

    S9.PressDuration = 0;
    S9.InactivityDuration = 0;
    S9.DoubleClickTimer = 0;
}

/* *****************************************************************************
 End of File
 */