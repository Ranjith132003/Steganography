#ifndef DECODE_H
#define DECODE_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include"types.h"



typedef struct _DecodeInfo
{
    char stego_image_fname[100];
    char output_fname[100];
    char out_file[50];
    FILE *fptr_stego_image;
    FILE *fptr_output;

    int extn_size;
    char extn[10];
    unsigned long int secret_file_size;

} DecodeInfo;

/* Function prototypes */
Status do_decoding(DecodeInfo *decInfo);
Status open_files_decode(DecodeInfo *decInfo);
Status skip_bmp_header(FILE *fptr);
Status decode_magic_string(FILE *fptr_stego, const char *expected_magic);
char decode_byte_from_lsb(char *image_buffer);
int decode_size_from_lsb(FILE *fptr_stego);
Status decode_data_from_image(FILE *fptr_stego, char *buffer, int size);
Status decode_secret_file(DecodeInfo *decInfo);

#endif
