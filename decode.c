#include "decode.h"


Status open_files_decode(DecodeInfo *decInfo)
{
    decInfo->fptr_stego_image = fopen(decInfo->stego_image_fname, "rb");
    if (decInfo->fptr_stego_image == NULL)
    {
        perror("Error: Unable to open stego image");
        return e_failure;
    }
    return e_success;
}

Status skip_bmp_header(FILE *fptr)
{
    fseek(fptr, 54, SEEK_SET);
    return e_success;
}


char decode_byte_from_lsb(char *image_buffer)
{
    unsigned char data = 0;
    for (int i = 0; i < 8; i++)
    {
        int bit = image_buffer[i] & 1;
        data = (data << 1) | bit;
    }
    return data;
}
  
int decode_size_from_lsb(FILE *fptr_stego)
{
    unsigned char buffer[32];
    fread(buffer, 1, 32, fptr_stego);
    int size = 0;
    for (int i = 0; i < 32; i++)
    {
        int bit = buffer[i] & 1;
        size = (size << 1) | bit;
    }
    return size;
}

Status decode_data_from_image(FILE *fptr_stego, char *buffer, int size)
{
    unsigned char temp[8];
    for (int i = 0; i < size; i++)
    {
        fread(temp, 1, 8, fptr_stego);
        buffer[i] = decode_byte_from_lsb(temp);
    }
    
    return e_success;
}

Status decode_magic_string(FILE *fptr_stego, const char *expected_magic)
{
    
    int magic_len = decode_size_from_lsb(fptr_stego);
    unsigned char buffer[magic_len + 1];
    decode_data_from_image(fptr_stego, buffer, magic_len);

    buffer[magic_len] = '\0'; 

    if (strcmp(buffer, expected_magic) == 0)
    {
        printf("Magic string verified: %s\n", buffer);
        return e_success;
    }
    else
    {
        printf("Magic string mismatch! Found: %s", buffer);
        return e_failure;
    }
}

Status decode_secret_file(DecodeInfo *decInfo)
{
    
    char expected_magic[100];
    printf("Enter the magic string: ");
    scanf(" %[^\n]", expected_magic);

    if (decode_magic_string(decInfo->fptr_stego_image, expected_magic) == e_failure)
    {
        return e_failure;
    }
    
    decInfo->extn_size = decode_size_from_lsb(decInfo->fptr_stego_image); 

    decode_data_from_image(decInfo->fptr_stego_image, decInfo->extn, decInfo->extn_size);

    decInfo->secret_file_size = decode_size_from_lsb(decInfo->fptr_stego_image);

    sprintf(decInfo->output_fname, decInfo->out_file, decInfo->extn);

    decInfo->fptr_output = fopen(decInfo->output_fname, "wb");
    if (decInfo->fptr_output == NULL)
    {
        perror("Error: Unable to open output file");
        return e_failure;
    }

    char temp[8];
    for (int i = 0; i < decInfo->secret_file_size; i++)
    {
        fread(temp, 1, 8, decInfo->fptr_stego_image);
        char ch = decode_byte_from_lsb(temp);
        fwrite(&ch, 1, 1, decInfo->fptr_output);
    }

    fclose(decInfo->fptr_output);
    printf("Decoding successful! Secret file written: %s\n", decInfo->output_fname);

    return e_success;
}

Status do_decoding(DecodeInfo *decInfo)
{
    if (open_files_decode(decInfo) == e_failure)
    {
        return e_failure;
    }

    skip_bmp_header(decInfo->fptr_stego_image);

    if (decode_secret_file(decInfo) == e_failure)
    {
        return e_failure;
    }
    // printf("%ld\n",decInfo->secret_file_size);
    // printf("%s",decInfo->output_fname);
    return e_success;
}
