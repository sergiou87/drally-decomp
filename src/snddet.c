#include "drally.h"
#include "soundcfg.h"
#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include "sbprobe.h"

unsigned char detect_sound_device(unsigned char device, unsigned short port,
                                  unsigned char irq, unsigned char dma)
{
    switch (device) {
    case SOUND_DEVICE_SB_AUTODETECT:
    case SOUND_DEVICE_SB_COMPAT:
        if (probe_sb_reset(port)) {
            switch (probe_sb_version(port) >> 8) {
            case 1:
            case 2:
                if (device == SOUND_DEVICE_SB_AUTODETECT)
                    device = SOUND_DEVICE_SB_MONO;
                else
                    device = SOUND_DEVICE_SB_COMPAT_MONO;
                break;
            case 3:
                if (device == SOUND_DEVICE_SB_AUTODETECT)
                    device = SOUND_DEVICE_SB_PRO;
                else
                    device = SOUND_DEVICE_SB_COMPAT_PRO;
                break;
            default:
                device = SOUND_DEVICE_SB16;
                break;
            }
        }
        return device;
    default:
        return SOUND_DEVICE_NONE;
    }
}

unsigned char detect_gus_environment(unsigned char *device, unsigned short *port,
                                     unsigned char *irq, unsigned char *dma)
{
    char *environment;
    int base, dma1, dma2, irq1, irq2;
    environment = getenv("ULTRASND");
    if (environment) {
        *port = *irq = *dma = 0;
        sscanf(environment, "%x,%d,%d,%d,%d", &base, &dma1, &dma2, &irq1, &irq2);
        *port = ((base) > 0 ? (base) : -(base));
        *dma = max(((dma1) > 0 ? (dma1) : -(dma1)), ((dma2) > 0 ? (dma2) : -(dma2)));
        *irq = min(((irq1) > 0 ? (irq1) : -(irq1)), ((irq2) > 0 ? (irq2) : -(irq2)));
        *device = SOUND_DEVICE_GUS;
        return *device && *port && *irq && *dma;
    }
    return 0;
}

int detect_sb_environment(unsigned char *device, unsigned short *port,
                           unsigned char *irq, unsigned char *dma)
{
    char *environment;
    int base, low_dma, high_dma, irq_value;
    unsigned short probe_port;
    unsigned char detected;
    environment = getenv("BLASTER");
    if (environment) {
        *port = *irq = *dma = 0;
        high_dma = 0;
        while (*environment) {
            switch (toupper(*environment)) {
            case 'A':
                sscanf(++environment, "%x", &base);
                *port = ((base) > 0 ? (base) : -(base));
                break;
            case 'I':
                sscanf(++environment, "%d", &irq_value);
                *irq = ((irq_value) > 0 ? (irq_value) : -(irq_value));
                break;
            case 'D':
                sscanf(++environment, "%d", &low_dma);
                low_dma = ((low_dma) > 0 ? (low_dma) : -(low_dma));
                if (low_dma <= 3)
                    *dma = ((low_dma) > 0 ? (low_dma) : -(low_dma));
                break;
            case 'H':
                sscanf(++environment, "%d", &high_dma);
                high_dma = ((high_dma) > 0 ? (high_dma) : -(high_dma));
                if (high_dma <= 3)
                    high_dma = 0;
                break;
            case 'P':
                environment += 4;
                break;
            case 'T':
                environment += 2;
                break;
            default:
                ++environment;
                break;
            }
        }
        if (*port && *irq) {
            probe_port = *port;
            detected = SOUND_DEVICE_SB_AUTODETECT;
            if (probe_sb_reset(probe_port)) {
                switch (probe_sb_version(probe_port) >> 8) {
                case 1:
                case 2:
                    detected = SOUND_DEVICE_SB_MONO;
                    break;
                case 3:
                    detected = SOUND_DEVICE_SB_PRO;
                    break;
                default:
                    detected = SOUND_DEVICE_SB16;
                    break;
                }
            }
            *device = detected;
        }
        if (*device == SOUND_DEVICE_SB16 && high_dma)
            *dma = high_dma;
        return *device && *port && *irq && *dma;
    }
    return 0;
}

unsigned char apply_sound_device(unsigned char device, unsigned short port,
                                  unsigned char irq, unsigned char dma)
{
    unsigned short detected_port;
    unsigned char detected_dma, detected_irq, detected_device;
    detected_port = 0;
    detected_irq = 0;
    detected_dma = 0;
    detected_device = 0;
    switch (device) {
    case SOUND_DEVICE_PC_SPEAKER:
    case SOUND_DEVICE_LPT_DAC:
        return 1;
    case SOUND_DEVICE_SB_AUTODETECT:
        break;
    case SOUND_DEVICE_SB_COMPAT:
        return 0;
    case SOUND_DEVICE_GUS:
    case SOUND_DEVICE_GUS_SOFTWARE:
        if (detect_gus_environment(&detected_device, &detected_port, &detected_irq, &detected_dma)
                && port == detected_port && irq == detected_irq && dma == detected_dma)
            return 1;
        break;
    case SOUND_DEVICE_SB_MONO:
    case SOUND_DEVICE_SB_COMPAT_MONO:
        if (detect_sb_environment(&detected_device, &detected_port, &detected_irq, &detected_dma)
                && detected_device == SOUND_DEVICE_SB_MONO && port == detected_port
                && irq == detected_irq && dma == detected_dma)
            return 1;
        break;
    case SOUND_DEVICE_SB_PRO:
    case SOUND_DEVICE_SB_COMPAT_PRO:
        if (detect_sb_environment(&detected_device, &detected_port, &detected_irq, &detected_dma)
                && detected_device == SOUND_DEVICE_SB_PRO && port == detected_port
                && irq == detected_irq && dma == detected_dma)
            return 1;
        break;
    case SOUND_DEVICE_SB16:
        if (detect_sb_environment(&detected_device, &detected_port, &detected_irq, &detected_dma)
                && detected_device == SOUND_DEVICE_SB16 && port == detected_port
                && irq == detected_irq && dma == detected_dma)
            return 1;
        break;
    }
    return 0;
}

void detect_sound_configuration(unsigned char *device, unsigned short *port,
                                unsigned char *irq, unsigned char *dma)
{
    if (!detect_gus_environment(device, port, irq, dma)
            && !detect_sb_environment(device, port, irq, dma)) {
        *port = *irq = *dma = 0;
        *device = SOUND_DEVICE_PC_SPEAKER;
    }
}
