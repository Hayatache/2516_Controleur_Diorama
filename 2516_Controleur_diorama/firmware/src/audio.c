#include "audio.h"
#include "system_config.h"
#include "system_definitions.h"
#include <string.h>
#include "app.h"

/******************************************************************************/
// CONFIG
/******************************************************************************/
#define AUDIO_BUFFER_SAMPLES 512

/******************************************************************************/
// WAV HEADER
/******************************************************************************/
typedef struct
{
    char riff[4];
    uint32_t fileSize;
    char wave[4];
    char fmt[4];
    uint32_t fmtSize;
    uint16_t audioFormat;
    uint16_t numChannels;
    uint32_t sampleRate;
    uint32_t byteRate;
    uint16_t blockAlign;
    uint16_t bitsPerSample;
    char data[4];
    uint32_t dataSize;
} WAV_HEADER;

/******************************************************************************/
// VARIABLES
/******************************************************************************/
static SYS_FS_HANDLE wavFile = SYS_FS_HANDLE_INVALID;
static WAV_HEADER wavHeader;

static uint16_t bufferA[AUDIO_BUFFER_SAMPLES];
static uint16_t bufferB[AUDIO_BUFFER_SAMPLES];

static volatile uint16_t *playBuffer = bufferA;
static uint16_t *fillBuffer = bufferB;

static volatile uint32_t playIndex = 0;
static volatile uint32_t playCount = 0;
static uint32_t fillCount = 0;

static volatile bool playReady = false;
static volatile bool fillReady = false;
static volatile bool needSwap = false;
static volatile bool playing = false;
static volatile bool finished = false;

/******************************************************************************/
// HARDWARE (A ADAPTER)
/******************************************************************************/
static void AUDIO_OutputSample(uint16_t sample)
{
    // ?? A remplacer par ton DAC réel
    (void)sample;
}

static void AUDIO_TimerStart(uint32_t sampleRate)
{
    // ?? A remplacer par ton timer Harmony
    (void)sampleRate;
}

static void AUDIO_TimerStop(void)
{
    // ?? A remplacer
}

/******************************************************************************/
// WAV
/******************************************************************************/
static bool WAV_Open(const char *filename)
{
    wavFile = SYS_FS_FileOpen(filename, SYS_FS_FILE_OPEN_READ);
    if (wavFile == SYS_FS_HANDLE_INVALID)
        return false;

    if (SYS_FS_FileRead(wavFile, &wavHeader, sizeof(WAV_HEADER)) != sizeof(WAV_HEADER))
        return false;

    if (wavHeader.audioFormat != 1)
        return false;

    return true;
}

static bool WAV_Read(uint16_t *buffer, uint32_t *count)
{
    uint32_t i;
    if (finished)
        return false;

    int16_t temp[AUDIO_BUFFER_SAMPLES];

    int32_t bytes = SYS_FS_FileRead(wavFile, temp, sizeof(temp));

    if (bytes <= 0)
    {
        finished = true;
        return false;
    }

    uint32_t samples = bytes / 2;
    
    for (i = 0; i < samples; i++)
    {
        int32_t s = temp[i] + 32768;
        buffer[i] = (uint16_t)(s >> 4);
    }

    *count = samples;
    return true;
}

/******************************************************************************/
// PUBLIC
/******************************************************************************/
bool AUDIO_Init(const char *filename)
{
    uint32_t count;

    if (!WAV_Open(filename))
        return false;

    if (!WAV_Read(bufferA, &count))
        return false;

    playCount = count;
    playReady = true;

    if (WAV_Read(bufferB, &count))
    {
        fillCount = count;
        fillReady = true;
    }

    AUDIO_TimerStart(wavHeader.sampleRate);
    playing = true;

    return true;
}

void AUDIO_Task(void)
{
    if (needSwap && fillReady)
    {
        __builtin_disable_interrupts();

        uint16_t *tmpBuf = (uint16_t *)playBuffer;
        playBuffer = fillBuffer;
        fillBuffer = tmpBuf;

        playCount = fillCount;
        playIndex = 0;

        fillReady = false;
        needSwap = false;

        __builtin_enable_interrupts();

        uint32_t newCount;
        if (WAV_Read(fillBuffer, &newCount))
        {
            fillCount = newCount;
            fillReady = true;
        }
    }

    if (finished && !fillReady && !playReady)
    {
        playing = false;
        AUDIO_TimerStop();
    }
}

void AUDIO_ISR(void)
{
    uint16_t sample = 2048;

    if (!playing)
        return;

    if (playReady && playIndex < playCount)
    {
        sample = playBuffer[playIndex++];
    }
    else
    {
        if (fillReady)
            needSwap = true;
    }

    AUDIO_OutputSample(sample);
}

bool AUDIO_IsPlaying(void)
{
    return playing;
}