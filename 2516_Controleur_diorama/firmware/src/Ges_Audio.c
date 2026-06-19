#include "Ges_Audio.h"
#include "Ad5620.h"
#include "app.h"
#include <stdbool.h>

#include <math.h>

//float cpt = 0.0f;
void Gestion_Audio(){
    
static float phase = 0.0f;
static float freq = 200.0f;     // Hz
static bool monte = true;

freq += (monte ? 1.0f : -1.0f);

if(freq >= 1000.0f)
{
    freq = 1000.0f;
    monte = false;
}
else if(freq <= 200.0f)
{
    freq = 200.0f;
    monte = true;
}

/* Fs = fréquence d'appel de cette fonction */
phase += 2.0f * M_PI * freq / 20000.0f;

if(phase >= 2.0f * M_PI)
{
    phase -= 2.0f * M_PI;
}

float cpt = 1.25f + 1.25f * sinf(phase);

/* Limitation 0V - 2.5V */
if(cpt > 2.5f) cpt = 2.5f;
if(cpt < 0.0f) cpt = 0.0f;

AD5620_SetVoltage(cpt);

}
