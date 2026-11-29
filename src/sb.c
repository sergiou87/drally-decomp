#include "dma.h"
#include "drally.h"
#include "network.h"
#include "soundcfg.h"
#include "dpmi.h"
#include "music.h"
#include "fixed.h"
#include <string.h>

void stop_sound_backend_sb(void)
{
    disable_timer_2();
    restore_sb_irq();
    release_dma_buffer(sound_dma);
    release_software_mixer_tables();
}

void initialize_sound_backend_sb(void)
{
    int clock;
    int frames, factor;
    unsigned char mode;
    configure_sb_ports(sound_port, sound_irq, sound_dma);
    reset_sb_dsp();
    reset_sb_dsp();
    if (sb_dsp_version < 0x201 || sound_device == SOUND_DEVICE_SB_PRO || sound_device == SOUND_DEVICE_SB_COMPAT_PRO) {
        if (sound_rate > 21739)
            sound_rate = 21739;
        else if (sound_rate > 43478)
            sound_rate = 43478;
    }
    clock = sound_device == SOUND_DEVICE_SB_PRO || sound_device == SOUND_DEVICE_SB_COMPAT_PRO ? 500000 : 1000000;
    sound_rate = clock / (clock / sound_rate);
    sb_time_constant = 256 - clock / sound_rate;
    sb_frame_samples = sound_rate / 50;
    switch (sound_device) {
    case SOUND_DEVICE_SB_MONO:
    case SOUND_DEVICE_SB_COMPAT_MONO:
        if (sound_device == SOUND_DEVICE_SB_MONO) {
            factor = 3;
            frames = sb_frame_samples;
        } else {
            factor = 12;
            frames = sb_frame_samples;
        }
        sb_buffer_bytes = frames * factor;
        sb_dma_buffer_size = sb_buffer_bytes;
        sb_dsp_block_size = sound_device == SOUND_DEVICE_SB_MONO ? 65536 : sb_buffer_bytes;
        sb_stereo = 0;
        soft_gain = sound_quality_level * 16384 / 100;
        initialize_software_mixer(sb_frame_samples, 0, 0, 0, 0, 255);
        sb_dma_buffer_address = allocate_dma_buffer(sound_dma, sb_buffer_bytes, 128);
        sb_current_pointer = sound_device == SOUND_DEVICE_SB_MONO ? sb_dma_buffer_address :
                             sb_dma_buffer_address + sb_frame_samples * 4;
        break;
    case SOUND_DEVICE_SB_PRO:
    case SOUND_DEVICE_SB_COMPAT_PRO:
        sb_buffer_bytes = sb_frame_samples * 2 * (sound_device == SOUND_DEVICE_SB_PRO ? 3 : 12);
        sb_dma_buffer_size = sb_buffer_bytes;
        sb_dsp_block_size = sound_device == SOUND_DEVICE_SB_PRO ? 65536 : sb_buffer_bytes;
        sb_stereo = 1;
        soft_gain = sound_quality_level * 3 * 8192 / 100;
        initialize_software_mixer(sb_frame_samples, 1, 0, 0, 0, 255);
        sb_dma_buffer_address = allocate_dma_buffer(sound_dma, sb_buffer_bytes, 128);
        sb_current_pointer = sound_device == SOUND_DEVICE_SB_PRO ? sb_dma_buffer_address :
                             sb_dma_buffer_address + sb_frame_samples * 8;
        break;
    case SOUND_DEVICE_SB16:
        sb_buffer_bytes = ((sound_dma > 3) + 1) * sb_frame_samples * 6;
        sb_dma_buffer_size = sb_buffer_bytes;
        sb_dsp_block_size = 65536;
        sb_stereo = 1;
        soft_gain = sound_quality_level * 3 * 8192 / 100;
        if (sound_dma > 3)
            soft_gain = (unsigned)soft_gain >> 8;
        initialize_software_mixer(sb_frame_samples, sb_stereo, sound_dma > 3 ? 1 : 0, 0, 0, 255);
        sb_dma_buffer_address = allocate_dma_buffer(sound_dma, sb_buffer_bytes, sound_dma <= 3 ? 128 : 0);
        sb_current_pointer = sb_dma_buffer_address;
        break;
    }
    configure_sb_stereo();
    install_sb_irq(sb_irq_handler);
    enable_timer_2(sb_stream_tick);
    mode = sound_device == SOUND_DEVICE_SB_COMPAT_MONO || sound_device == SOUND_DEVICE_SB_COMPAT_PRO ? 0x48 : 0x58;
    program_dma_transfer(sound_dma, mode, (unsigned)sb_dma_buffer_address, sb_dma_buffer_size);
}
