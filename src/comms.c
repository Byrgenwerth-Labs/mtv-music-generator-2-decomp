// comms.c -- Talks to the sound program on the IOP, and converts samples to and from Sony's ADPCM (VAG).
// Each command is written into out_data, its number first and its arguments after it, and sent.

#include "common.h"

static void test_f0(void *p, void *q);
static void test_f1(void *p, void *q);

int comms_frame = 0;
int comms_count = 0;
int transfer_complete = 0;
int comms_wait = 0;
int long_data_wait = 0;
struct { int type; int *data; } comms_info[] = {
    { 18, NULL },
    { 30, NULL },
    { 31, NULL }
};
int current_command = 0;
int data_count = 0;
int item_count = 0;
int last_riff = -1;
static int f10[5] = { 0, -60, -115, -98, -122 };
static int f11[5] = { 0, 0, 52, 55, 60 };
SS_ENVELOPE_COMMS SS_envelope_comms[6];
unsigned int out_data[8192];
int COMMS_result[16];
TRACK_ENVELOPES SS_te;
SS_VB_UPDATE ss_vb_update;
int SS_loop_offset;
u_int SS_loop_change;
SS_HARD_CHANNEL ss_hard_channel[2][24];
sceSifCmdHdr sch;
sceSifCmdSRData srd;
static int test0;
static int test1;
static sceSifCmdData cmdbuffer[16];
int *comms_buf;
int *iop_comms_buf;
int bpm_time[1000];
int gsc1;
int gsc2;
int gsp1;
int gsp2;
int gsd1;
int gsd2;
char *vag_temp_heap;
static int sample_size;
int old_frame[2][48];

/*
================
WaitForTransferComplete

Waits until the IOP has reported that the transfer is done.
================
*/
void WaitForTransferComplete(void)
{
    do {
        FlushCache(0);
    } while (transfer_complete == 0);
}

/*
================
SS_comms_send_data

Sends a command of length bytes to the IOP and waits until it has been carried out.
================
*/
void SS_comms_send_data(unsigned int *data, int length)
{
    unsigned int id;

    transfer_complete = 0;

    comms_wait = 1;
    FlushCache(0);

    sch.opt = 255;

    do {
        id = sceSifSendCmd(1, &sch, 112, data, iop_comms_buf, length + 8);
    } while (id == 0);
    while (sceSifDmaStat(id) >= 0) {
    }
    WaitForTransferComplete();

    // any command but the one of SS_get_riff_instance may change the instance it remembers
    if (*data != 72) {
        last_riff = -1;
    }
}

/*
================
SS_put_riff_buffer_in_track

Puts an instance of the riff buffer into a track at a song position. Returns the IOP's answer.
================
*/
int SS_put_riff_buffer_in_track(int track_nr, int song_pos, int instance)
{
    int i = 0;

    out_data[i++] = 1;
    out_data[i++] = track_nr;
    out_data[i++] = song_pos;
    out_data[i++] = (unsigned int) COMMS_result;
    out_data[i++] = instance;
    SS_comms_send_data(out_data, i * 4);

    return COMMS_result[0];
}

/*
================
SS_get_riff_save_size

Returns the size of a riff in its saved form.
================
*/
int SS_get_riff_save_size(int riff_nr)
{
    int i = 0;

    out_data[i++] = 45;
    out_data[i++] = riff_nr;
    out_data[i++] = (unsigned int) COMMS_result;
    SS_comms_send_data(out_data, i * 4);

    return COMMS_result[0];
}

/*
================
SS_get_riff_save

Has the saved form of a riff copied to ee_addr.
================
*/
void SS_get_riff_save(int riff_nr, int ee_addr)
{
    int i = 0;

    out_data[i++] = 46;
    out_data[i++] = riff_nr;
    out_data[i++] = ee_addr;
    SS_comms_send_data(out_data, i * 4);
}

/*
================
SS_clone_riff

Makes a copy of a riff. Returns the IOP's answer.
================
*/
int SS_clone_riff(int riff_nr)
{
    int i = 0;

    out_data[i++] = 44;
    out_data[i++] = riff_nr;
    out_data[i++] = (unsigned int) COMMS_result;
    SS_comms_send_data(out_data, i * 4);

    return COMMS_result[0];
}

/*
================
SS_play_riff_edit

Plays the riff that is being edited.
================
*/
int SS_play_riff_edit(int offset, int song_pos, int real_time, int loop_pos, int from_key, int to_key)
{
    int i = 0;

    out_data[i++] = 43;
    out_data[i++] = offset;
    out_data[i++] = song_pos;
    out_data[i++] = real_time;
    out_data[i++] = loop_pos;
    out_data[i++] = from_key;
    out_data[i++] = to_key;
    SS_comms_send_data(out_data, i * 4);
    return 0;
}

/*
================
SS_play_riff

Plays a riff.
================
*/
int SS_play_riff(int riff_nr)
{
    int i = 0;

    out_data[i++] = 20;
    out_data[i++] = riff_nr;
    SS_comms_send_data(out_data, i * 4);
    return 0;
}

/*
================
SS_stop_preview_riff

Stops the riff that is being previewed.
================
*/
int SS_stop_preview_riff(void)
{
    int i;

    i = 0;

    out_data[i++] = 41;
    SS_comms_send_data(out_data, i * 4);
    return 0;
}

/*
================
SS_stop_song

Stops the song.
================
*/
int SS_stop_song(void)
{
    int i;

    i = 0;

    out_data[i++] = 42;
    SS_comms_send_data(out_data, i * 4);
    return 0;
}

/*
================
SS_delete_riff

Deletes a riff.
================
*/
int SS_delete_riff(int riff_nr)
{
    int i = 0;

    out_data[i++] = 2;
    out_data[i++] = riff_nr;
    SS_comms_send_data(out_data, i * 4);
    return 0;
}

/*
================
SS_put_riff_in_track

Puts a riff into a track at a song position.
================
*/
int SS_put_riff_in_track(int track_nr, int song_pos, int riff_nr)
{
    int i = 0;

    out_data[i++] = 16;
    out_data[i++] = track_nr;
    out_data[i++] = song_pos;
    out_data[i++] = riff_nr;
    SS_comms_send_data(out_data, i * 4);
    return 0;
}

/*
================
SS_remove_riff_from_track

Takes the riff at a song position out of a track.
================
*/
int SS_remove_riff_from_track(int track_nr, int song_pos)
{
    int i = 0;

    out_data[i++] = 17;
    out_data[i++] = track_nr;
    out_data[i++] = song_pos;
    SS_comms_send_data(out_data, i * 4);
    return 0;
}

/*
================
SS_mute_track

Sets whether a track is muted.
================
*/
int SS_mute_track(int track_nr, int value)
{
    int i = 0;

    out_data[i++] = 54;
    out_data[i++] = track_nr;
    out_data[i++] = value;
    SS_comms_send_data(out_data, i * 4);

    return 0;
}

/*
================
SS_get_track_data

Has length positions of the track data, from song_pos on, copied to ee_address.
================
*/
int SS_get_track_data(int song_pos, int length, int ee_address)
{
    int i = 0;

    out_data[i++] = 18;
    out_data[i++] = song_pos;
    out_data[i++] = length;
    out_data[i++] = ee_address;
    SS_comms_send_data(out_data, i * 4);
    return 0;
}

/*
================
SS_get_riff_data

Has the data of a riff copied to ee_address.
================
*/
int SS_get_riff_data(int riff_nr, int ee_address)
{
    int i = 0;

    out_data[i++] = 9;
    out_data[i++] = riff_nr;
    out_data[i++] = ee_address;
    SS_comms_send_data(out_data, i * 4);

    return 0;
}

/*
================
SS_play_sample

Plays a sample at a key.
================
*/
int SS_play_sample(int sample_nr, int key)
{
    int i = 0;

    out_data[i++] = 21;
    out_data[i++] = sample_nr;
    out_data[i++] = key;
    SS_comms_send_data(out_data, i * 4);
    return 0;
}

/*
================
SS_create_and_paste_note

Makes a note of a sample and puts it into the riff. Returns the new note's number, read from the riff at ee_addr.
================
*/
int SS_create_and_paste_note(int key, int offset, int sample, int length, int ee_addr, int song_pos)
{
    int i = 0;
    SS_RIFF_EDIT *riff;

    out_data[i++] = 28;
    out_data[i++] = key;
    out_data[i++] = offset;
    out_data[i++] = sample;
    out_data[i++] = length;
    out_data[i++] = ee_addr;
    out_data[i++] = song_pos;
    SS_comms_send_data(out_data, i * 4);

    riff = (SS_RIFF_EDIT *) ee_addr;

    return riff->notes[key][offset].note_nr;
}

/*
================
SS_remove_note_from_riff

Takes a note out of the riff at ee_addr.
================
*/
int SS_remove_note_from_riff(int key, int offset, int ee_addr)
{
    int i = 0;

    out_data[i++] = 7;
    out_data[i++] = key;
    out_data[i++] = offset;
    out_data[i++] = ee_addr;
    SS_comms_send_data(out_data, i * 4);

    return 0;
}

/*
================
SS_play_song

Plays the song from song_pos.
================
*/
int SS_play_song(int song_pos)
{
    int i = 0;

    out_data[i++] = 19;
    out_data[i++] = song_pos;
    SS_comms_send_data(out_data, i * 4);
    return 0;
}

/*
================
SS_play_preview_sample

Previews a sample at a key.
================
*/
int SS_play_preview_sample(int sample_nr, int key)
{
    int i = 0;

    out_data[i++] = 38;
    out_data[i++] = sample_nr;
    out_data[i++] = key;
    SS_comms_send_data(out_data, i * 4);
    return 0;
}

/*
================
SS_stop_preview_sample

Stops the sample that is being previewed.
================
*/
int SS_stop_preview_sample(void)
{
    int i;

    i = 0;
    out_data[i++] = 39;
    SS_comms_send_data(out_data, i * 4);
    return 0;
}

/*
================
SS_clear_effects

Has the IOP clear the sound effects.
================
*/
int SS_clear_effects(void)
{
    int i;

    i = 0;
    out_data[i++] = 85;
    SS_comms_send_data(out_data, i * 4);
    return 0;
}

/*
================
EncodePCMtoVAG

Encodes 16-bit samples to VAG blocks of 16 bytes, 28 samples each, until source_size bytes are written.
sample_offset is the place of the first block in the VAG data; the blocks are flagged for a loop from
SS_loop_offset. The last block is flagged as the end if last_block is 1. Returns the number of bytes written.
================
*/
int EncodePCMtoVAG(u_char *source, u_char *dest, int source_size, int sample_offset, char last_block)
{
    short *ptr;
    int **workSpace;
    int predict_nr;
    int shift_factor;
    int flags;
    int size;
    int i;
    int j;
    unsigned char d;
    int loop;
    char *opPtr;

    size = 0;

    gsp2 = 0;
    gsp1 = 0;
    gsd2 = 0;
    gsd1 = 0;
    gsc2 = 0;
    gsc1 = 0;

    // in the scratchpad: five pointers, then five buffers of 28 ints
    workSpace = (int **) 0x70000000;
    opPtr = (char *) (workSpace + 5);
    for (loop = 0; loop < 5; loop++) {
        workSpace[loop] = (int *) opPtr;
        opPtr += 112;
    }

    i = source_size / 16;

    if (SS_loop_offset == 0xFFFFFFFF) {
        flags = 0;
    } else {
        flags = 2;
    }

    printf("sample_offset = %d\n", sample_offset);
    printf("source size   = %d\n", source_size);
    while (source_size > 0) {
        for (j = 0; j < i; j++) {
            if (sample_offset == SS_loop_offset) {
                flags = 6;
            }

            ptr = (short *) &source[j * 56];

            find_predict(ptr, workSpace, &predict_nr, &shift_factor, 0);

            d = (predict_nr << 4) | shift_factor;

            *dest++ = d;
            if (flags == 3) {
                printf("flags %d @pos %d\n", flags, size);
            }
            *dest++ = flags;

            size += 16;

            pack(workSpace, dest, predict_nr, shift_factor, 0);

            if (sample_offset == SS_loop_offset) {
                flags = 2;
            }
            dest += 14;

            source_size -= 16;
            sample_offset += 16;

            if (source_size <= 16 && last_block == 1) {
                if (SS_loop_offset == 0xFFFFFFFF) {
                    flags = 1;
                    printf("end flag %d\n", flags);
                } else {
                    flags = 3;
                    printf("end flag %d\n", flags);
                }
            }
        }
    }

    printf("vagsize %d\n", size);
    return size;
}

/*
================
find_predict

The first half of the encoder: filters a block of 28 samples with each of the five predictors into buffer,
chooses the predictor whose largest value is smallest, and the shift that suits that value.
================
*/
int find_predict(short *samples, int **buffer, int *predict_nr, int *shift_factor, char clear)
{
    register int s_0;
    register int s_1;
    register int s_2;
    int i;
    int j;
    int min;
    int *max;
    int ds;
    int min2;
    int shift_mask;
    short *newSamp;
    int predict;
    int *buf;
    int *f1lookup;
    int *f2lookup;
    int thisMax;

    min = 0x7FFFFFFF;

    // in the scratchpad, behind the buffers of EncodePCMtoVAG
    newSamp = (short *) 0x70000244;
    for (i = 0; i < 28; i++) {
        newSamp[i] = MAX(-30720, MIN(30719, samples[i]));
    }
    predict = *predict_nr;

    max = (int *) 0x7000027C;
    f1lookup = (int *) 0x7000029C;
    f2lookup = (int *) 0x700002A0;

    for (i = 0; i < 5; i++) {
        max[i] = 0;
        s_1 = gsc1;
        s_2 = gsc2;
        buf = buffer[i];
        *f1lookup = f10[i];
        *f2lookup = f11[i];
        thisMax = max[i];

        for (j = 0; j < 28; j++) {
            s_0 = newSamp[j];
            ds = (s_0 << 6) + *f1lookup * s_1 + *f2lookup * s_2;
            buf[j] = ds;

            if (abs(ds) > thisMax) {
                max[i] = abs(ds);
                thisMax = abs(ds);
            }
            s_2 = s_1;
            s_1 = s_0;
        }

        if (max[i] < min) {
            min = max[i];
            if (min < 8) {
                predict = 0;
                break;
            }

            predict = i;
        }
    }

    gsc1 = s_1;
    gsc2 = s_2;

    min2 = min >> 6;

    *predict_nr = predict;

    shift_mask = 0x4000;
    *shift_factor = 0;

    while (*shift_factor < 12) {
        if (((shift_mask >> 3) + min2) & shift_mask) {
            break;
        }
        (*shift_factor)++;
        shift_mask >>= 1;
    }
    return 0;
}

/*
================
pack

The second half of the encoder: quantizes the filtered block of the chosen predictor to 4 bits a sample
and writes its 14 bytes.
================
*/
int pack(int **workSpace, unsigned char *dest, int predict_nr, int shift_factor, char clear)
{
    int *d_samples;
    int ds;
    int di;
    int s_0;
    int i;
    int f1;
    int f2;
    unsigned int opByte;

    d_samples = workSpace[predict_nr];
    f1 = f10[predict_nr];
    f2 = f11[predict_nr];

    for (i = 0; i < 28; i++) {
        s_0 = d_samples[i] + ((gsp1 * f1) >> 6) + ((gsp2 * f2) >> 6);
        ds = s_0 << shift_factor;

        di = ((ds >> 6) + 2048) & 0xFFFFF000;

        if (di > 0x7FFF) {
            di = 0x7FFF;
        }
        if (di < -32768) {
            di = -32768;
        }
        opByte = (di >> 12) & 0xF;

        di >>= shift_factor;
        gsp2 = gsp1;

        gsp1 = (di << 6) - s_0;

        i++;

        s_0 = d_samples[i] + ((gsp1 * f1) >> 6) + ((gsp2 * f2) >> 6);
        ds = s_0 << shift_factor;

        di = ((ds >> 6) + 2048) & 0xFFFFF000;

        if (di > 0x7FFF) {
            di = 0x7FFF;
        }
        if (di < -32768) {
            di = -32768;
        }
        opByte |= (di >> 8) & 0xF0;
        *dest++ = opByte;

        di >>= shift_factor;

        gsp2 = gsp1;
        gsp1 = (di << 6) - s_0;
    }
    return 0;
}

/*
================
DecodeVAGtoPCM

Decodes size bytes of VAG data to 16-bit samples, in floating point. Notes where a loop starts in SS_loop_change.
================
*/
int DecodeVAGtoPCM(u_char *src, u_char *dst, int size)
{
    float f[5][2] = {
        { 0.0f }, { 0.9375f }, { 1.796875f, -0.8125f }, { 1.53125f, -0.859375f }, { 1.90625f, -0.9375f }
    };
    float samples[28];
    int predict_nr;
    int shift_factor;
    int flags;
    int i;
    int d;
    int s;
    float s_1;
    float s_2;
    u_char *source;
    u_char *dest;
    int source_size;
    int sample_offset;

    s_1 = 0.0f;
    s_2 = 0.0f;

    sample_offset = 0;

    SS_loop_change = 0xFFFFFFFF;

    source = src;
    dest = dst;
    source_size = size;

    while (1) {
        predict_nr = *source++;

        shift_factor = predict_nr & 0xF;
        predict_nr >>= 4;
        flags = *source++;

        if (flags == 7) {
            break;
        }

        if (flags == 6) {
            SS_loop_change = sample_offset;
        }

        sample_offset += 16;

        for (i = 0; i < 28; i += 2) {
            d = *source++;
            s = (d & 0xF) << 12;
            if (s & 0x8000) {
                s |= 0xFFFF0000;
            }
            samples[i] = s >> shift_factor;
            s = (d & 0xF0) << 8;

            if (s & 0x8000) {
                s |= 0xFFFF0000;
            }
            samples[i + 1] = s >> shift_factor;
        }

        for (i = 0; i < 28; i++) {
            samples[i] = samples[i] + s_1 * f[predict_nr][0] + s_2 * f[predict_nr][1];

            s_2 = s_1;

            s_1 = samples[i];

            d = samples[i] + 0.5;

            *dest++ = d & 0xFF;
            *dest++ = d >> 8;
        }

        source_size -= 16;
        if (source_size == 0) {
            break;
        }
    }

    return 0;
}

/*
================
OldDecodeVAGtoPCM

Decodes VAG data in fixed point, sample_offset being the place of its first block.
Returns the number of bytes written.
================
*/
int OldDecodeVAGtoPCM(u_char *source, u_char *dest, int source_size, int sample_offset)
{
    int f[5][2] = {
        { 0 }, { 60 }, { 115, -52 }, { 98, -55 }, { 122, -60 }
    };
    int samples[28];
    int predict_nr;
    int shift_factor;
    int flags;
    int i;
    int length;
    int d;
    int s;

    length = 0;

    gsp2 = 0;
    gsp1 = 0;
    gsd2 = 0;
    gsd1 = 0;
    gsc2 = 0;
    gsc1 = 0;

    while (1) {
        predict_nr = *source;
        source++;

        shift_factor = predict_nr & 0xF;
        predict_nr >>= 4;
        flags = *source;
        source++;

        if (flags == 7) {
            break;
        }
        if (flags == 6) {
            SS_loop_change = sample_offset;
        }

        sample_offset += 16;

        for (i = 0; i < 28; i += 2) {
            d = *source;
            source++;

            s = (d & 0xF) << 12;
            if (s & 0x8000) {
                s |= 0xFFFF0000;
            }
            samples[i] = s >> shift_factor << 6;
            s = (d & 0xF0) << 8;
            if (s & 0x8000) {
                s |= 0xFFFF0000;
            }
            samples[i + 1] = s >> shift_factor << 6;
        }

        source_size -= 16;
        for (i = 0; i < 28; i++) {
            samples[i] = (samples[i] + gsd1 * f[predict_nr][0] + gsd2 * f[predict_nr][1]) >> 6;
            gsd2 = gsd1;
            gsd1 = samples[i];
            d = ((samples[i] << 1) + 1) >> 1;
            *dest++ = d & 0xFF;
            *dest++ = d >> 8;
            length += 2;
        }
        if (source_size == 0) {
            break;
        }
    }
    return length;
}

/*
================
OldCalcVAGSize

Returns the VAG size for pcmsize bytes of 16-bit samples, with one block to spare, or two if the number of
bytes doesn't divide by 28.
================
*/
int OldCalcVAGSize(int pcmsize)
{
    int vagsize;
    int nr_blocks;

    if (pcmsize % 28 != 0) {
        vagsize = pcmsize / 2;

        nr_blocks = vagsize / 28 + 2;
        vagsize = nr_blocks * 16;
        return vagsize;
    } else {
        vagsize = pcmsize / 2;

        nr_blocks = vagsize / 28 + 1;
        vagsize = nr_blocks * 16;
        return vagsize;
    }
}

/*
================
CalcVAGSize

Returns the bytes of the whole VAG blocks that pcmsize samples fill.
================
*/
int CalcVAGSize(int pcmsize)
{
    int vagsize;
    int nr_blocks;

    vagsize = pcmsize;

    nr_blocks = vagsize / 28;
    vagsize = nr_blocks * 16;
    return vagsize;
}

/*
================
CalcPCMSize

Returns the bytes of 16-bit samples that vagsize bytes of VAG data decode to.
================
*/
int CalcPCMSize(int vagsize)
{
    int pcmsize;

    printf("vagsize %d (rem %d)\n", vagsize, vagsize % 16);
    pcmsize = vagsize / 16;
    pcmsize *= 28;
    pcmsize *= 2;
    return pcmsize;
}

/*
================
reverseint

Returns r with its four bytes in the opposite order.
================
*/
int reverseint(int r)
{
    int v;

    v = 0;

    v |= (r & 0xFF) << 24;
    v |= (r & 0xFF00) << 8;
    v |= (r & 0xFF0000) >> 8;
    v |= (r & 0xFF000000) >> 24;

    return v;
}

/*
================
SS_comms_send_sample

Encodes size bytes of 16-bit samples and sends them to sound memory as sample sample_nr.
Returns -1 if there is no room for it.
================
*/
int SS_comms_send_sample(int sample_nr, short *sampledata, int size, int delete_flag)
{
    short *data;
    int vagsize;
    int i = 0;

    data = sampledata;

    vagsize = CalcVAGSize(size / 2);
    if (vagsize > SS_get_sram_available()) {
        return -1;
    }

    vag_temp_heap = memalign(64, vagsize);

    if (!vag_temp_heap) {
        // the number is surely __LINE__, here and in the messages below
        printf("COMMS.C (COMMS_SEND_SAMPLE) LINE %d -NOT ENOUGH MEMORY\n", 1107);
        return -1;
    }
    FlushCache(0);
    EncodePCMtoVAG((u_char *) data, vag_temp_heap, vagsize, 0, 1);
    FlushCache(0);
    printf("Encoded vag to %x, size %d\n", vag_temp_heap, vagsize);

    i = 0;
    out_data[i++] = 29;
    out_data[i++] = sample_nr;
    out_data[i++] = (unsigned int) vag_temp_heap;
    out_data[i++] = vagsize;
    out_data[i++] = delete_flag;

    SS_comms_send_data(out_data, i * 4);

    free(vag_temp_heap);

    return 0;
}

/*
================
sync_comms

Sets a system register of the IOP and waits until it reads back, with the other value every time.
================
*/
void sync_comms(void)
{
    static int toggle = 1;

    srd.rno = 31;
    srd.value = toggle;
    sceSifSendCmd(0x80000001, &srd, 24, NULL, NULL, 0);
    while (sceSifGetSreg(31) != toggle) {
    }
    toggle = ~toggle & 1;
}

/*
================
SS_get_sample_vag_size

Returns the size of a sample's VAG data, -1 if the IOP doesn't answer it.
================
*/
int SS_get_sample_vag_size(int sample_nr)
{
    int i;

    sample_size = -1;

    i = 0;

    out_data[i++] = 30;
    out_data[i++] = sample_nr;
    out_data[i++] = (unsigned int) &sample_size;
    SS_comms_send_data(out_data, i * 4);

    return sample_size;
}

/*
================
SS_get_vag_sample

Returns a new buffer with the VAG data of a sample, and its length in size. NULL if it has none.
================
*/
char *SS_get_vag_sample(int sample_nr, int *size)
{
    int i;
    char *vag;

    *size = SS_get_sample_vag_size(sample_nr);

    if (*size > 0) {
        // BUG: a failed memalign is not checked for
        vag = memalign(64, *size);
    } else {
        printf("allocation failed @line %d\n", 1233);
        return NULL;
    }
    i = 0;
    out_data[i++] = 26;
    out_data[i++] = sample_nr;
    out_data[i++] = (unsigned int) vag;
    SS_comms_send_data(out_data, i * 4);

    return vag;
}

/*
================
SS_comms_get_sample

Returns a new buffer with a sample decoded to 16-bit samples, and its length in bytes in size.
NULL if it has none or there is no memory for the samples.
================
*/
short *SS_comms_get_sample(int sample_nr, int *size)
{
    int i;
    int pcmsize;
    char *vag;
    short *pcm;

    *size = SS_get_sample_vag_size(sample_nr);
    if (*size > 0) {
        // BUG: a failed memalign is not checked for
        vag = memalign(64, *size);
    } else {
        printf("allocation failed @line %d\n", 1271);
        return NULL;
    }

    i = 0;
    out_data[i++] = 26;
    out_data[i++] = sample_nr;
    out_data[i++] = (unsigned int) vag;
    SS_comms_send_data(out_data, i * 4);

    pcmsize = CalcPCMSize(*size);
    printf("pcm size = %d\n", pcmsize);
    pcm = memalign(64, pcmsize);
    if (!pcm) {
        // BUG: vag is not freed
        printf("allocation failed @line %d\n", 1286);
        return NULL;
    }

    memset(pcm, 0, pcmsize);
    FlushCache(0);
    DecodeVAGtoPCM(vag, (u_char *) pcm, *size);
    FlushCache(0);
    free(vag);
    printf("done!!!\n");

    *size = pcmsize;
    return pcm;
}

/*
================
FindText

Returns where text first occurs in the max bytes at bin, or NULL.
================
*/
char *FindText(char *bin, char *text, int max)
{
    char *ptr;
    int len;
    int i;

    len = strlen(text);
    ptr = bin;
    for (i = 0; i < max - len; i++) {
        if (!memcmp(ptr, text, len)) {
            return ptr;
        }
        ptr++;
    }

    return NULL;
}

/*
================
SS_comms_send_vag

Sends VAG data that is in memory to sound memory as sample sample_nr. Returns -1 if there is no room for it.
================
*/
int SS_comms_send_vag(int sample_nr, char *data, int size, int delete_flag)
{
    int i;

    if (size > SS_get_sram_available()) {
        return -1;
    }

    i = 0;
    out_data[i++] = 29;
    out_data[i++] = sample_nr;
    out_data[i++] = (unsigned int) data;
    out_data[i++] = size;
    out_data[i++] = delete_flag;
    SS_comms_send_data(out_data, i * 4);

    return 0;
}

/*
================
SS_comms_load_vag

Loads a VAG file from the wad and sends it to sound memory as sample sample_nr. Returns -1 if there is no
room for it, else 0.
================
*/
int SS_comms_load_vag(char *filename, int sample_nr, int delete_flag)
{
    int i;
    int filesize;

    filesize = WadPositionFile(filename);
    if (filesize > SS_get_sram_available()) {
        return -1;
    }

    vag_temp_heap = memalign(64, filesize);
    if (!vag_temp_heap) {
        printf("out of memory in load vag\n");
        return -1;
    }

    printf("COMMS LOAD VAG %s sample_nr %d file size %d\n", filename, sample_nr, filesize);
    WadReadFile(vag_temp_heap, filesize);

    i = 0;
    out_data[i++] = 29;
    out_data[i++] = sample_nr;
    // the first 64 bytes of the file are not sent: a VAG header is 48 of them
    out_data[i++] = (unsigned int) (vag_temp_heap + 64);
    out_data[i++] = filesize - 64;
    out_data[i++] = delete_flag;
    SS_comms_send_data(out_data, i * 4);

    free(vag_temp_heap);

    return 0;
}

/*
================
SS_comms_load_aif

Loads an AIFF file from the wad, with its loop markers, and sends it to sound memory as sample sample_nr.
================
*/
void SS_comms_load_aif(char *filename, int sample_nr)
{
    short *PCM_sample;
    int size;
    short *ptr;
    unsigned char *cptr;
    int i;
    int aiffsize;
    int begloop;
    int endloop;
    int loop;
    int filesize;

    filesize = WadPositionFile(filename);
    size = (filesize / 28 + 1) * 28;
    PCM_sample = memalign(64, size);
    memset(PCM_sample, 0, size);

    WadReadFile((char *) PCM_sample, size);

    printf("PCM SAMPLE %x\n", PCM_sample);

    ptr = (short *) FindText((char *) PCM_sample, "COMM", 100);
    if (!ptr) {
        printf("ERROR TEXT NOT FOUND @line %d\n", 1438);
        // BUG: PCM_sample is not freed, here and at the return for a missing "SSND"
        return;
    }
    // the big-endian number of sample frames, 10 bytes into the chunk
    ptr += 5;
    cptr = (unsigned char *) ptr;
    aiffsize = 0;
    aiffsize |= *cptr++ << 24;
    aiffsize |= *cptr++ << 16;
    aiffsize |= *cptr++ << 8;
    aiffsize |= *cptr;
    aiffsize *= 2;
    aiffsize = (aiffsize / 28 + 1) * 28;
    printf("[AIFF HEADER] SAMPLE SIZE : %d\n", aiffsize);

    ptr = (short *) FindText((char *) PCM_sample, "beg loop", 200);
    if (!ptr) {
        loop = 0;
        SS_loop_offset = -1;
    } else {
        loop = 1;
        // the marker's big-endian position ends before the length byte of its name
        cptr = (unsigned char *) ptr;
        cptr -= 2;
        begloop = 0;
        begloop |= *cptr--;
        begloop |= *cptr-- << 8;
        begloop |= *cptr-- << 16;
        begloop |= *cptr << 24;
        begloop *= 2;
        printf("[AIFF HEADER] BEGIN LOOP  : %d\n", begloop);
    }

    ptr = (short *) FindText((char *) PCM_sample, "end loop", 200);
    if (!ptr) {
        loop = 0;
        SS_loop_offset = -1;
    } else {
        loop = 1;
        cptr = (unsigned char *) ptr;
        cptr -= 2;
        endloop = 0;
        endloop |= *cptr--;
        endloop |= *cptr-- << 8;
        endloop |= *cptr-- << 16;
        endloop |= *cptr << 24;
        endloop *= 2;
        printf("[AIFF HEADER] END   LOOP  : %d\n", endloop);
    }

    ptr = (short *) FindText((char *) PCM_sample, "SSND", 200);
    if (!ptr) {
        printf("ERROR TEXT NOT FOUND @line %d\n", 1498);
        return;
    }
    // only the name is skipped: the 12 bytes of size, offset and block size are encoded with the samples
    ptr++;
    ptr++;
    cptr = (unsigned char *) ptr;
    printf("sample starts @ %d\n", (int) ptr - (int) PCM_sample);

    if (loop == 1) {
        // BUG: begloop is not set if the file has "end loop" but no "beg loop"
        // BUG: begloop counts bytes and CalcVAGSize takes samples, so the loop starts at twice the marker's place
        SS_loop_offset = CalcVAGSize((begloop + 15) & ~0xF);
        aiffsize = endloop;
        printf("loop start = %d\n", SS_loop_offset);
    }

    // AIFF samples are big-endian
    for (i = 0; i < aiffsize / 2; i++) {
        *ptr = ((*ptr & 0xFF00) >> 8) | ((*ptr & 0xFF) << 8);
        ptr++;
    }

    ptr = (short *) cptr;

    SS_comms_send_sample(sample_nr, ptr, aiffsize, 0);

    printf("PCM SAMPLE %x\n", PCM_sample);
    free(PCM_sample);
}

/*
================
SS_delete_sample

Deletes a sample.
================
*/
void SS_delete_sample(int sample_nr)
{
    int i;

    i = 0;
    out_data[i++] = 25;
    out_data[i++] = sample_nr;
    SS_comms_send_data(out_data, i * 4);
}

/*
================
SS_update_envelope

Sends the envelopes in SS_envelope_comms for one of a note's envelope types. Returns the note's number,
which may be a new one.
================
*/
int SS_update_envelope(int note_nr, int envelope_type, int offset)
{
    int i;
    int new_note_nr;

    i = 0;
    out_data[i++] = 32;
    out_data[i++] = note_nr;
    out_data[i++] = envelope_type;
    out_data[i++] = offset;
    out_data[i++] = (unsigned int) COMMS_result;

    memcpy(&out_data[i], SS_envelope_comms, sizeof(SS_envelope_comms));
    i += sizeof(SS_envelope_comms) / 4;

    SS_comms_send_data(out_data, i * 4);
    new_note_nr = COMMS_result[0];
    printf("returned new note nr of %d\n", new_note_nr);
    return new_note_nr;
}

/*
================
SS_update_riff_envelope

Sends the envelopes in SS_envelope_comms for a riff.
================
*/
void SS_update_riff_envelope(int riff_nr)
{
    int i;

    i = 0;
    out_data[i++] = 48;
    out_data[i++] = riff_nr;
    memcpy(&out_data[i], SS_envelope_comms, sizeof(SS_envelope_comms));
    i += sizeof(SS_envelope_comms) / 4;

    SS_comms_send_data(out_data, i * 4);
}

/*
================
SS_get_envelope

Has an envelope of a note copied to ee_address.
================
*/
void SS_get_envelope(int note_nr, int type, int ee_address)
{
    int i = 0;

    out_data[i++] = 33;
    out_data[i++] = note_nr;
    out_data[i++] = type;
    out_data[i++] = ee_address;
    SS_comms_send_data(out_data, i * 4);
}

/*
================
SS_get_riff_envelope

Has the envelope of a riff copied to ee_address.
================
*/
void SS_get_riff_envelope(int riff_nr, int ee_address)
{
    int i = 0;

    out_data[i++] = 49;
    out_data[i++] = riff_nr;
    out_data[i++] = ee_address;
    SS_comms_send_data(out_data, i * 4);
}

/*
================
SS_new_vol_track_env

Puts a volume ramp into the volume track.
================
*/
void SS_new_vol_track_env(int offset, int length, int from_vol, int to_vol, int ramp_id)
{
    int i = 0;

    out_data[i++] = 36;
    out_data[i++] = offset;
    out_data[i++] = length;
    out_data[i++] = from_vol;
    out_data[i++] = to_vol;
    out_data[i++] = ramp_id;
    SS_comms_send_data(out_data, i * 4);
}

/*
================
SS_get_bpm_vol_sfx_tracks

Has the tempo, volume and effect tracks copied to ee_addr.
================
*/
void SS_get_bpm_vol_sfx_tracks(int ee_addr)
{
    int i = 0;

    out_data[i++] = 34;
    out_data[i++] = ee_addr;
    SS_comms_send_data(out_data, i * 4);
}

/*
================
GetTime

Returns a number of seconds as hours, minutes and seconds, a byte each, hours highest.
================
*/
int GetTime(int seconds)
{
    int t;
    int h;
    int m;
    int s;

    t = seconds;
    s = t % 60;
    t /= 60;
    m = t % 60;
    t /= 60;
    h = t % 60;
    t = (h << 16) | (m << 8) | s;
    return t;
}

/*
================
SS_calculate_bpm_times

Works out from the tempo track at which time each song position is reached, into bpm_time.
================
*/
void SS_calculate_bpm_times(void)
{
    int i;
    int j;
    double total_seconds;
    double time;
    double bpm;
    double div;

    printf("### SS_CALCULATE_BPM_TIMES\n");
    SS_get_bpm_vol_sfx_tracks((int) &SS_te);

    bpm = 0.0;
    total_seconds = 0.0;
    for (i = 0; i < 998; i++) {
        if (SS_te.bpm_track[i].ramp_id) {
            div = SS_te.bpm_track[i].to - SS_te.bpm_track[i].from;
            div /= SS_te.bpm_track[i].length;

            bpm = SS_te.bpm_track[i].from;
            for (j = i; j < SS_te.bpm_track[i].length + i; j++) {
                bpm += div;

                time = bpm / 60.0;
                time = 4.0 / time;
                total_seconds += time;

                bpm_time[j + 1] = GetTime(total_seconds);
            }
            i += SS_te.bpm_track[i].length - 1;
        } else {
            // a position is four beats long
            time = bpm / 60.0;
            time = 4.0 / time;
            total_seconds += time;

            bpm_time[i + 1] = GetTime(total_seconds);
        }
    }
}

/*
================
SS_new_bpm_track_env

Puts a tempo ramp into the tempo track and works out the times again.
================
*/
void SS_new_bpm_track_env(int offset, int length, int from_bpm, int to_bpm, int ramp_id)
{
    int i = 0;

    out_data[i++] = 35;
    out_data[i++] = offset;
    out_data[i++] = length;
    out_data[i++] = from_bpm;
    out_data[i++] = to_bpm;
    out_data[i++] = ramp_id;
    SS_comms_send_data(out_data, i * 4);
    printf("ramp id %d\n", ramp_id);
    SS_calculate_bpm_times();
}

/*
================
SS_new_fx_track_env

Puts ramps of delay, depth and feedback, with a reverb type, into the effect track.
================
*/
void SS_new_fx_track_env(int offset, int length, int from_delay, int to_delay, int from_depth, int to_depth,
        int from_feedback, int to_feedback, int reverb_type)
{
    int i = 0;

    out_data[i++] = 37;
    out_data[i++] = offset;
    out_data[i++] = length;
    out_data[i++] = from_delay;
    out_data[i++] = to_delay;
    out_data[i++] = from_depth;
    out_data[i++] = to_depth;
    out_data[i++] = from_feedback;
    out_data[i++] = to_feedback;
    out_data[i++] = reverb_type;
    SS_comms_send_data(out_data, i * 4);
}

/*
================
SS_get_track_time

Returns the time of a song position, packed as GetTime does.
================
*/
int SS_get_track_time(int pos)
{
    return bpm_time[pos];
}

/*
================
SS_set_vb_update_address

Tells the IOP where ss_vb_update is, for it to write to.
================
*/
void SS_set_vb_update_address(int ee_addr)
{
    int i = 0;

    out_data[i++] = 40;
    out_data[i++] = ee_addr;
    SS_comms_send_data(out_data, i * 4);
}

/*
================
SS_set_vb_channel_address

Tells the IOP where ss_hard_channel is, for it to write to.
================
*/
void SS_set_vb_channel_address(int ee_addr)
{
    int i = 0;

    out_data[i++] = 82;
    out_data[i++] = ee_addr;
    SS_comms_send_data(out_data, i * 4);
}

/*
================
SS_send_library_riff

Has the IOP take a riff of the library from memory. Returns its answer, and the riff's length in riff_length.
================
*/
int SS_send_library_riff(int address, int size, int *riff_length)
{
    int i = 0;

    printf("send library riff to ee\n");

    out_data[i++] = 47;
    out_data[i++] = address;
    out_data[i++] = size;
    out_data[i++] = (unsigned int) COMMS_result;
    SS_comms_send_data(out_data, i * 4);

    printf("riff nr %d length %d\n", COMMS_result[0], COMMS_result[1]);

    *riff_length = COMMS_result[1];
    return COMMS_result[0];
}

/*
================
SS_IOP_save_riffs

Sends the names and types of riffs 1 to 999 to the IOP, with the address that goes with command 56.
================
*/
void SS_IOP_save_riffs(int inst_addr)
{
    int i = 0;
    RIFF_NAMES *nameptr;
    RIFF_NAMES *name;

    // BUG: the buffer is never freed, and a failed memalign is not checked for
    nameptr = memalign(64, 999 * sizeof(RIFF_NAMES));
    name = nameptr;
    memset(nameptr, 0, 999 * sizeof(RIFF_NAMES));

    for (i = 1; i < 1000; i++) {
        RIFF *riff;

        riff = get_riff_info(i);
        if (riff) {
            strncpy((char *) name, riff->name, 32);
            name->type = riff->type;
        }
        name++;
    }

    i = 0;
    out_data[i++] = 56;
    out_data[i++] = inst_addr;
    out_data[i++] = (unsigned int) nameptr;
    SS_comms_send_data(out_data, i * 4);
}

/*
================
SS_play_pcm_sample

Plays 16-bit samples from memory.
================
*/
void SS_play_pcm_sample(int ee_addr, int size, int rate, int loop_point)
{
    int i = 0;

    out_data[i++] = 53;
    out_data[i++] = ee_addr;
    out_data[i++] = size;
    out_data[i++] = rate;
    out_data[i++] = loop_point;
    SS_comms_send_data(out_data, i * 4);
}

/*
================
SS_stop_pcm_sample

Stops the samples of SS_play_pcm_sample.
================
*/
void SS_stop_pcm_sample(void)
{
    int i;

    i = 0;
    out_data[i++] = 55;
    SS_comms_send_data(out_data, i * 4);
}

/*
================
SS_get_note_structure

Has a note's data copied to note_ptr.
================
*/
void SS_get_note_structure(int note_nr, int note_ptr)
{
    int i = 0;

    out_data[i++] = 13;
    out_data[i++] = note_nr;
    out_data[i++] = note_ptr;
    SS_comms_send_data(out_data, i * 4);
}

/*
================
SS_trash_riff_edit

Has the IOP throw away the riff edit at a track and offset.
================
*/
void SS_trash_riff_edit(int track_nr, int offset)
{
    int i = 0;

    out_data[i++] = 60;
    out_data[i++] = offset;
    out_data[i++] = track_nr;
    SS_comms_send_data(out_data, i * 4);
}

/*
================
SS_set_note_structure

Sets a note's data from note_ptr. Returns the note's number, which may be a new one.
================
*/
int SS_set_note_structure(int note_nr, int note_ptr, int offset)
{
    int new_note_nr;
    int i;

    i = 0;
    out_data[i++] = 14;
    out_data[i++] = note_nr;
    out_data[i++] = note_ptr;
    out_data[i++] = offset;
    out_data[i++] = (unsigned int) COMMS_result;
    SS_comms_send_data(out_data, i * 4);

    new_note_nr = COMMS_result[0];
    return new_note_nr;
}

/*
================
SS_set_timing

Sets the number of notes to a beat.
================
*/
void SS_set_timing(int notes_per_beat)
{
    int i = 0;

    out_data[i++] = 57;
    out_data[i++] = notes_per_beat;
    SS_comms_send_data(out_data, i * 4);
}

/*
================
SS_wipe_song

Wipes the song.
================
*/
void SS_wipe_song(int wipe_flag)
{
    int i = 0;

    out_data[i++] = 69;
    out_data[i++] = wipe_flag;
    SS_comms_send_data(out_data, i * 4);
}

/*
================
SS_open_jam_mode

Starts jam mode on the IOP, with an address of EE memory.
================
*/
void SS_open_jam_mode(int ee_addr)
{
    int i = 0;

    out_data[i++] = 58;
    out_data[i++] = ee_addr;
    SS_comms_send_data(out_data, i * 4);
}

/*
================
SS_close_jam_mode

Ends jam mode on the IOP.
================
*/
void SS_close_jam_mode(void)
{
    int i = 0;

    out_data[i++] = 59;
    SS_comms_send_data(out_data, i * 4);
}

/*
================
SS_unload_jam_key

Unloads a key of jam mode.
================
*/
void SS_unload_jam_key(int key_nr)
{
    int i = 0;

    out_data[i++] = 80;
    out_data[i++] = key_nr;
    SS_comms_send_data(out_data, i * 4);
}

/*
================
SS_use_sample

Tells the IOP that a sample is in use.
================
*/
void SS_use_sample(int sample_nr)
{
    int i = 0;

    out_data[i++] = 61;
    out_data[i++] = sample_nr;
    SS_comms_send_data(out_data, i * 4);
}

/*
================
SS_unuse_sample

Gives up a use of a sample.
================
*/
void SS_unuse_sample(int sample_nr)
{
    int i = 0;

    out_data[i++] = 62;
    out_data[i++] = sample_nr;
    SS_comms_send_data(out_data, i * 4);
}

/*
================
SS_use_envelope

Tells the IOP that an envelope is in use.
================
*/
void SS_use_envelope(int envelope_nr)
{
    int i = 0;

    out_data[i++] = 63;
    out_data[i++] = envelope_nr;
    SS_comms_send_data(out_data, i * 4);
}

/*
================
SS_unuse_envelope

Gives up a use of an envelope.
================
*/
void SS_unuse_envelope(int envelope_nr)
{
    int i = 0;

    out_data[i++] = 64;
    out_data[i++] = envelope_nr;
    SS_comms_send_data(out_data, i * 4);
}

/*
================
SS_use_note

Tells the IOP that a note is in use.
================
*/
void SS_use_note(int note_nr)
{
    int i = 0;

    out_data[i++] = 65;
    out_data[i++] = note_nr;
    SS_comms_send_data(out_data, i * 4);
}

/*
================
SS_unuse_note

Gives up a use of a note.
================
*/
void SS_unuse_note(int note_nr)
{
    int i = 0;

    out_data[i++] = 66;
    out_data[i++] = note_nr;
    SS_comms_send_data(out_data, i * 4);
}

/*
================
SS_use_riff

Tells the IOP that a riff is in use.
================
*/
void SS_use_riff(int riff_nr)
{
    int i = 0;

    out_data[i++] = 67;
    out_data[i++] = riff_nr;
    SS_comms_send_data(out_data, i * 4);
}

/*
================
SS_unuse_riff

Gives up a use of a riff.
================
*/
void SS_unuse_riff(int riff_nr)
{
    int i = 0;

    out_data[i++] = 68;
    out_data[i++] = riff_nr;
    SS_comms_send_data(out_data, i * 4);
}

/*
================
SS_reinstate_note

Brings back a note at an offset and key. Returns the note's number.
================
*/
int SS_reinstate_note(int note_nr, int offset, int key_nr)
{
    int new_note_nr;
    int i = 0;

    out_data[i++] = 70;
    out_data[i++] = note_nr;
    out_data[i++] = offset;
    out_data[i++] = key_nr;
    out_data[i++] = (unsigned int) COMMS_result;

    SS_comms_send_data(out_data, i * 4);

    new_note_nr = COMMS_result[0];
    return new_note_nr;
}

/*
================
SS_set_default_note

Sets the default note.
================
*/
void SS_set_default_note(int note_nr)
{
    int i = 0;

    out_data[i++] = 71;
    out_data[i++] = note_nr;
    SS_comms_send_data(out_data, i * 4);
}

/*
================
SS_get_riff_instance

Returns the instance of a riff. It is asked for again only for another riff, or after another command.
================
*/
int SS_get_riff_instance(int riff_nr)
{
    static int riff_instance;
    int i = 0;

    if (last_riff != riff_nr) {
        last_riff = riff_nr;
        out_data[i++] = 72;
        out_data[i++] = riff_nr;
        out_data[i++] = (unsigned int) COMMS_result;

        SS_comms_send_data(out_data, i * 4);

        riff_instance = COMMS_result[0];
    }
    return riff_instance;
}

/*
================
SS_get_notes_used

Returns the number of notes in use.
================
*/
int SS_get_notes_used(void)
{
    int notes_used;
    int i = 0;

    out_data[i++] = 73;
    out_data[i++] = (unsigned int) COMMS_result;

    SS_comms_send_data(out_data, i * 4);

    notes_used = COMMS_result[0];
    return notes_used;
}

/*
================
SS_get_sram_used

Returns how much sound memory is used.
================
*/
int SS_get_sram_used(void)
{
    int sram_used;
    int i = 0;

    out_data[i++] = 74;
    out_data[i++] = (unsigned int) COMMS_result;

    SS_comms_send_data(out_data, i * 4);

    sram_used = COMMS_result[0];
    return sram_used;
}

/*
================
SS_get_sram_available

Returns how much sound memory is free.
================
*/
int SS_get_sram_available(void)
{
    int sram_used;
    int i = 0;

    out_data[i++] = 83;
    out_data[i++] = (unsigned int) COMMS_result;

    SS_comms_send_data(out_data, i * 4);

    sram_used = COMMS_result[0];
    return sram_used;
}

/*
================
SS_get_master_volume

Returns the master volume.
================
*/
int SS_get_master_volume(void)
{
    int master_volume;
    int i = 0;

    out_data[i++] = 75;
    out_data[i++] = (unsigned int) COMMS_result;

    SS_comms_send_data(out_data, i * 4);

    master_volume = COMMS_result[0];
    return master_volume;
}

/*
================
SS_set_master_volume

Sets the master volume.
================
*/
void SS_set_master_volume(int volume)
{
    int i = 0;

    out_data[i++] = 76;
    out_data[i++] = volume;
    SS_comms_send_data(out_data, i * 4);
}

int SS_fast_speed = -1;

/*
================
SS_fast_forward

Plays fast forward at a speed, if that speed isn't set already.
================
*/
void SS_fast_forward(int speed)
{
    int i = 0;

    if (SS_fast_speed != speed) {
        out_data[i++] = 77;
        out_data[i++] = speed;
        SS_comms_send_data(out_data, i * 4);
        SS_fast_speed = speed;
    }
}

/*
================
SS_fast_rewind

Plays backwards at a speed, if that speed isn't set already.
================
*/
void SS_fast_rewind(int speed)
{
    int i = 0;

    if (SS_fast_speed != speed) {
        out_data[i++] = 78;
        out_data[i++] = speed;
        SS_comms_send_data(out_data, i * 4);
        SS_fast_speed = speed;
    }
}

/*
================
SS_normal_play

Goes back to playing at normal speed.
================
*/
void SS_normal_play(void)
{
    int i = 0;

    out_data[i++] = 79;
    SS_comms_send_data(out_data, i * 4);
    SS_fast_speed = -1;
}

/*
================
SS_set_bpm

Sets the tempo in beats a minute.
================
*/
void SS_set_bpm(int bpm)
{
    int i = 0;

    out_data[i++] = 84;
    out_data[i++] = bpm;
    SS_comms_send_data(out_data, i * 4);
}

/*
================
SS_check_resource_levels

Asks the IOP whether that many samples, bytes of samples, envelopes, notes and riffs can be had.
Returns its answer.
================
*/
int SS_check_resource_levels(int nr_samples, int sample_size, int nr_envelopes, int nr_notes, int nr_riffs)
{
    int result;
    int i = 0;

    out_data[i++] = 81;
    out_data[i++] = nr_samples;
    out_data[i++] = sample_size;
    out_data[i++] = nr_envelopes;
    out_data[i++] = nr_notes;
    out_data[i++] = nr_riffs;
    out_data[i++] = (unsigned int) COMMS_result;

    SS_comms_send_data(out_data, i * 4);

    result = COMMS_result[0];
    return result;
}

/*
================
SS_is_sample_used

Returns the IOP's answer whether a sample is used. It comes back through sample_size.
================
*/
int SS_is_sample_used(int sample_nr)
{
    int i = 0;

    out_data[i++] = 86;
    out_data[i++] = (unsigned int) &sample_size;
    out_data[i++] = sample_nr;
    SS_comms_send_data(out_data, i * 4);

    return sample_size;
}

/*
================
SS_reset_note_to_default

Has the IOP reset the note to the default.
================
*/
void SS_reset_note_to_default(void)
{
    int i = 0;

    out_data[i++] = 87;
    SS_comms_send_data(out_data, i * 4);
}

/*
================
SS_disable_sound_driver

Disables the sound driver on the IOP.
================
*/
void SS_disable_sound_driver(void)
{
    int i = 0;

    out_data[i++] = 99;
    SS_comms_send_data(out_data, i * 4);
}

/*
================
SS_enable_sound_driver

Enables the sound driver again.
================
*/
void SS_enable_sound_driver(void)
{
    int i = 0;

    out_data[i++] = 100;
    SS_comms_send_data(out_data, i * 4);
}

/*
================
SS_comms_loop

The mode that SS_comms_init sets if it is asked to. It does nothing.
================
*/
void SS_comms_loop(void)
{
}

/*
================
SS_comms_init

Sets up the command channel to the IOP and tells it where to write its updates.
If loop is 1, the game's mode becomes SS_comms_loop.
================
*/
void SS_comms_init(int loop)
{
    unsigned int id;

    comms_buf = memalign(16, 32768);
    if (!comms_buf) {
        printf("failed to allocate comms buff\n");
    }

    if (loop == 1) {
        gamemode = SS_comms_loop;
    }
    comms_frame = 0;

    sceSifInitIopHeap();

    // handler 0 receives the IOP's buffer address, handler 1 its messages
    DI();
    sceSifSetCmdBuffer(cmdbuffer, 16);
    sceSifAddCmdHandler(0, test_f0, &test0);
    sceSifAddCmdHandler(1, test_f1, &test1);
    EI();

    test0 = 0;
    test1 = 0;

    srd.rno = 31;
    srd.value = 1;
    sceSifSendCmd(0x80000001, &srd, 24, NULL, NULL, 0);

    while (!sceSifGetSreg(31)) {
    }
    data_count = 0;
    item_count = 0;
    current_command = 0;

    sch.opt = (unsigned int) comms_buf;
    id = sceSifSendCmd(0, &sch, 16, NULL, NULL, 0);
    while (sceSifDmaStat(id) >= 0) {
    }

    sceGsSyncV(0);

    SS_set_vb_update_address((int) &ss_vb_update);
    SS_set_vb_channel_address((int) ss_hard_channel);
}

/*
================
SS_process_comms_data

Acts on a message of the IOP, by its number in comms_info.
================
*/
void SS_process_comms_data(int command)
{
    switch (command) {
    case 18:
        long_data_wait = 0;
        break;
    case 30:
        sample_size = *comms_info[current_command].data;
        break;
    case 31:
        transfer_complete = 1;
        break;
    }
}

/*
================
test_f0

Command handler 0: keeps the address of the IOP's buffer.
================
*/
static void test_f0(void *p, void *q)
{
    sceSifCmdHdr *h = p;

    *(int *) q = h->opt;

    iop_comms_buf = (int *) h->opt;

    comms_count++;
    return;
}

/*
================
test_f1

Command handler 1: on a message with data, finds its number in comms_info and acts on it.
================
*/
static void test_f1(void *p, void *q)
{
    int i;
    unsigned int *data;
    sceSifCmdHdr *h = p;

    *(int *) q = h->opt;

    if (h->opt == 255) {
        data = (unsigned int *) comms_buf;

        for (i = 0; i < sizeof(comms_info) / sizeof(comms_info[0]); i++) {
            if (comms_info[i].type == *data) {
                comms_info[i].data = (int *) (data + 1);
                current_command = i;
                SS_process_comms_data(comms_info[i].type);
                break;
            }
        }
    }

    if (h->opt == 254) {
        // nothing under this test in the release
    }

    comms_count++;
    return;
}

/*
================
USB_check_for_sampler

Asks the IOP about a USB sampler. Returns its answer.
================
*/
int USB_check_for_sampler(int ee_addr, int size)
{
    int i = 0;

    // BUG: here and in USB_open_sampler the length passed is 0 instead of i * 4
    out_data[i++] = 88;
    out_data[i++] = ee_addr;
    out_data[i++] = size;
    out_data[i++] = (unsigned int) COMMS_result;

    SS_comms_send_data(out_data, 0);

    return COMMS_result[0];
}

/*
================
USB_open_sampler

Opens the USB sampler.
================
*/
int USB_open_sampler(int ee_addr, int size)
{
    int i = 0;

    out_data[i++] = 89;
    out_data[i++] = ee_addr;
    out_data[i++] = size;
    out_data[i++] = (unsigned int) COMMS_result;

    SS_comms_send_data(out_data, 0);

    return 0;
}

/*
================
USB_close_sampler

Closes the USB sampler.
================
*/
int USB_close_sampler(void)
{
    out_data[0] = 96;
    SS_comms_send_data(out_data, 0);
    return 0;
}

/*
================
USB_comms_get_sample

As SS_comms_get_sample, for the USB sampler.
================
*/
short *USB_comms_get_sample(int sample_nr, int *size)
{
    int i;
    int pcmsize;
    char *vag;
    short *pcm;

    *size = SS_get_sample_vag_size(sample_nr);

    if (*size > 0) {
        // BUG: a failed memalign is not checked for
        vag = memalign(64, *size);
    } else {
        printf("allocation failed @line %d\n", 2632);
        return NULL;
    }
    i = 0;
    out_data[i++] = 26;
    out_data[i++] = sample_nr;
    out_data[i++] = (unsigned int) vag;
    SS_comms_send_data(out_data, i * 4);

    pcmsize = CalcPCMSize(*size);
    printf("pcm size = %d\n", pcmsize);
    pcm = memalign(64, pcmsize);
    if (!pcm) {
        // BUG: vag is not freed
        printf("allocation failed @line %d\n", 2647);
        return NULL;
    }

    memset(pcm, 0, pcmsize);
    FlushCache(0);
    DecodeVAGtoPCM(vag, (u_char *) pcm, *size);
    FlushCache(0);

    free(vag);
    printf("done!!!\n");

    *size = pcmsize;
    return pcm;
}
