#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <sys/types.h>
#include "wav.h"
#include "iir.h"
#include "fir_coeffs.h"
#include "fir.h"
#include "notch_coeffs.h"


#define AUDIO_IO_SIZE 256
#define NOTCH notch_2000Hz_r099
#define INPUT_FILE "../../9.wav"


static void ensure_output_dir(void) {
    struct stat st = {0};
    if (stat("output", &st) == -1) {
        if (mkdir("output", 0755) != 0) { perror("mkdir"); exit(EXIT_FAILURE); }
    }
}

// FIR memory: svaki filter i svaki kanal ima svoju poziciju i istoriju
static uint16_t state35L = 0,  state35R = 0;
static uint16_t state77L = 0,  state77R = 0;
static uint16_t state129L = 0, state129R = 0;
static int16_t history35L[FIR35_LENGTH] = {0},   history35R[FIR35_LENGTH] = {0};
static int16_t history77L[FIR77_LENGTH] = {0},   history77R[FIR77_LENGTH] = {0};
static int16_t history129L[FIR129_LENGTH] = {0}, history129R[FIR129_LENGTH] = {0};

// Notch memorija (2. red): posle FIR35 (Output2) i posle FIR129 (Output_notch2)
static int16_t x_hist35L[2] = {0},  y_hist35L[2] = {0};
static int16_t x_hist35R[2] = {0},  y_hist35R[2] = {0};
static int16_t x_hist129L[2] = {0}, y_hist129L[2] = {0};
static int16_t x_hist129R[2] = {0}, y_hist129R[2] = {0};

// Notch 4. i 6. reda: svaka sekcija ima svoja 2 odbirka memorije
static int16_t x_hist4L[2][2] = {{0}}, y_hist4L[2][2] = {{0}};
static int16_t x_hist4R[2][2] = {{0}}, y_hist4R[2][2] = {{0}};
static int16_t x_hist6L[3][2] = {{0}}, y_hist6L[3][2] = {{0}};
static int16_t x_hist6R[3][2] = {{0}}, y_hist6R[3][2] = {{0}};

static void finish_wav(FILE *f, WAVHeader hdr, size_t frames)
{
    hdr.subchunk2Size = (uint32_t)(frames * hdr.blockAlign);
    hdr.chunkSize     = 36 + hdr.subchunk2Size;
    fseek(f, 0, SEEK_SET);
    fwrite(&hdr, sizeof(WAVHeader), 1, f);
    fclose(f);
}

// Otvara izlazni fajl i upisuje privremeni header
static FILE *open_wav(const char *name, const WAVHeader *hdr)
{
    FILE *f = fopen(name, "wb+");
    if (!f) { perror(name); exit(EXIT_FAILURE); }
    fwrite(hdr, sizeof(WAVHeader), 1, f);
    return f;
}

// Spaja levi i desni kanal (L R L R ...) i upisuje blok u fajl
static void write_stereo(FILE *f, const int16_t *L, const int16_t *R, size_t n)
{
    int16_t out[AUDIO_IO_SIZE * 2];
    for (size_t i = 0; i < n; i++) {
        out[2*i]     = L[i];
        out[2*i + 1] = R[i];
    }
    fwrite(out, sizeof(int16_t) * 2, n, f);
}

int main(void)
{
    const char *input_filename  = INPUT_FILE;


    ensure_output_dir();

    FILE *fin = fopen(input_filename, "rb");
    if (!fin) { perror("fopen input"); return EXIT_FAILURE; }

    WAVHeader input_hdr;
    if (read_wav_header(fin, &input_hdr) != 0) {
        fprintf(stderr, "Failed to read WAV header from %s\n", input_filename);
        fclose(fin);
        return EXIT_FAILURE;
    }

    if (input_hdr.audioFormat != 1 || input_hdr.bitsPerSample != 16 || input_hdr.numChannels != 2) {
        fprintf(stderr, "Unsupported WAV format: need 16-bit stereo PCM\n");
        fclose(fin);
        return EXIT_FAILURE;
    }

    WAVHeader output_hdr = input_hdr;
    // Izlazni fajlovi: svaki dobija privremeni header
    FILE *fout1     = open_wav("output/Output1.wav",       &output_hdr);  // FIR35
    FILE *fout2     = open_wav("output/Output2.wav",       &output_hdr);  // FIR35 + notch
    FILE *fout77    = open_wav("output/Output_FIR77.wav",  &output_hdr);  // FIR77
    FILE *fout129   = open_wav("output/Output_FIR129.wav", &output_hdr);  // FIR129
    FILE *fout4_notch     = open_wav("output/Output_notch4.wav", &output_hdr);  // FIR129 + notch 4. reda
    FILE *fout6_notch     = open_wav("output/OutputFinal.wav", &output_hdr);  // FIR129 + notch 6. reda
    FILE *fout2_notch = open_wav("output/Output_notch2.wav",   &output_hdr);  // FIR129 + notch 2. reda

    int16_t interleavedIn[AUDIO_IO_SIZE * 2];
    int16_t inputL[AUDIO_IO_SIZE],     inputR[AUDIO_IO_SIZE];
    int16_t buffer35L[AUDIO_IO_SIZE],  buffer35R[AUDIO_IO_SIZE];
    int16_t buffer77L[AUDIO_IO_SIZE],  buffer77R[AUDIO_IO_SIZE];
    int16_t buffer129L[AUDIO_IO_SIZE], buffer129R[AUDIO_IO_SIZE];
    int16_t notch35L[AUDIO_IO_SIZE],   notch35R[AUDIO_IO_SIZE];
    int16_t notch4L[AUDIO_IO_SIZE],    notch4R[AUDIO_IO_SIZE];
    int16_t notch6L[AUDIO_IO_SIZE],    notch6R[AUDIO_IO_SIZE];
    int16_t notch2L[AUDIO_IO_SIZE],     notch2R[AUDIO_IO_SIZE];

    size_t total_frames_written = 0;

    size_t frames_read;
    while ((frames_read = fread(interleavedIn, input_hdr.blockAlign, AUDIO_IO_SIZE, fin)) > 0)
    {
        // Deinterleave
        for (size_t i = 0; i < frames_read; i++) {
            inputL[i] = interleavedIn[2*i];
            inputR[i] = interleavedIn[2*i + 1];
        }
        for (size_t i = 0; i < frames_read; i++) {  // FIR filtriranje originalnog signala (35, 77, 129 koeficijenata)
            buffer35L[i]  = fir_circular(inputL[i], fir_bandpass_35,  history35L,  FIR35_LENGTH,  &state35L);
            buffer35R[i]  = fir_circular(inputR[i], fir_bandpass_35,  history35R,  FIR35_LENGTH,  &state35R);
            buffer77L[i]  = fir_circular(inputL[i], fir_bandpass_77,  history77L,  FIR77_LENGTH,  &state77L);
            buffer77R[i]  = fir_circular(inputR[i], fir_bandpass_77,  history77R,  FIR77_LENGTH,  &state77R);
            buffer129L[i] = fir_circular(inputL[i], fir_bandpass_129, history129L, FIR129_LENGTH, &state129L);
            buffer129R[i] = fir_circular(inputR[i], fir_bandpass_129, history129R, FIR129_LENGTH, &state129R);
        }


        for (size_t i = 0; i < frames_read; i++) {  // Notch nad izlazom FIR-a, svaki lanac i kanal ima svoju memoriju
            notch35L[i] = second_order_IIR(buffer35L[i], NOTCH, x_hist35L, y_hist35L);
            notch35R[i] = second_order_IIR(buffer35R[i], NOTCH, x_hist35R, y_hist35R);

            notch2L[i] = second_order_IIR(buffer129L[i], NOTCH, x_hist129L, y_hist129L);
            notch2R[i] = second_order_IIR(buffer129R[i], NOTCH, x_hist129R, y_hist129R);

            // 4. red = 2 sekcije, 6. red = 3 sekcije (poslednji argument je broj sekcija)
            notch4L[i] = Nth_order_IIR(buffer129L[i], notch_2000Hz_r099_4th, x_hist4L, y_hist4L, 2);
            notch4R[i] = Nth_order_IIR(buffer129R[i], notch_2000Hz_r099_4th, x_hist4R, y_hist4R, 2);
            notch6L[i] = Nth_order_IIR(buffer129L[i], notch_2000Hz_r099_6th, x_hist6L, y_hist6L, 3);
            notch6R[i] = Nth_order_IIR(buffer129R[i], notch_2000Hz_r099_6th, x_hist6R, y_hist6R, 3);
        }

            // Upis svih izlaza za ovaj blok
            write_stereo(fout1,     buffer35L,  buffer35R,  frames_read);
            write_stereo(fout2,     notch35L,   notch35R,   frames_read);
            write_stereo(fout77,    buffer77L,  buffer77R,  frames_read);
            write_stereo(fout129,   buffer129L, buffer129R, frames_read);
            write_stereo(fout4_notch,     notch4L,    notch4R,    frames_read);
            write_stereo(fout6_notch,     notch6L,    notch6R,    frames_read);
            write_stereo(fout2_notch, notch2L,     notch2R,     frames_read);

            total_frames_written += frames_read;
    }

    // upis velicina u header i zatvaranje izlaza
    finish_wav(fout1,       output_hdr, total_frames_written);
    finish_wav(fout2,       output_hdr, total_frames_written);
    finish_wav(fout77,      output_hdr, total_frames_written);
    finish_wav(fout129,     output_hdr, total_frames_written);
    finish_wav(fout4_notch, output_hdr, total_frames_written);
    finish_wav(fout6_notch, output_hdr, total_frames_written);
    finish_wav(fout2_notch, output_hdr, total_frames_written);
    fclose(fin);

    return 0;
}
