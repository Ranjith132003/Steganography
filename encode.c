#include <stdio.h>
#include <string.h>
#include "encode.h"
#include "types.h"

OperationType check_operation_type(char *argv[])
{
    if (strcmp(argv[1], "-e") == 0)
        return e_encode;
    else if (strcmp(argv[1], "-d") == 0)
        return e_decode;
    else
        return e_unsupported;
}

Status read_and_validate_encode_args(char *argv[], EncodeInfo *encInfo)
{
    if (strstr(argv[2], ".bmp") == NULL)
    {
        printf("Error: Source file must be a .bmp file\n");
        return e_failure;
    }
    char *ext = strrchr(argv[3], '.');
    if (ext == NULL || strlen(ext) > MAX_FILE_SUFFIX)
    {
        printf("Error: Invalid secret file extension\n");
        return e_failure;
    }

    encInfo->src_image_fname = argv[2];
    encInfo->secret_fname = argv[3];
    strcpy(encInfo->extn_secret_file, ext);

    if (argv[4] != NULL)
    {
        if (strstr(argv[4], ".bmp") == NULL)
        {
            printf("Error: Stego image must be a .bmp file\n");
            return e_failure;
        }
        encInfo->stego_image_fname = argv[4];
    }
    else
    {
        encInfo->stego_image_fname = "stego.bmp";
    }

    return e_success;
}


Status open_files(EncodeInfo *encInfo)
{
    encInfo->fptr_src_image = fopen(encInfo->src_image_fname, "r");
    if (encInfo->fptr_src_image == NULL)
    {
        perror("fopen");
        fprintf(stderr, "ERROR: Unable to open source image %s\n", encInfo->src_image_fname);
        return e_failure;
    }

    encInfo->fptr_secret = fopen(encInfo->secret_fname, "r");
    if (encInfo->fptr_secret == NULL)
    {
        perror("fopen");
        fprintf(stderr, "ERROR: Unable to open secret file %s\n", encInfo->secret_fname);
        return e_failure;
    }

    encInfo->fptr_stego_image = fopen(encInfo->stego_image_fname, "w");
    if (encInfo->fptr_stego_image == NULL)
    {
        perror("fopen");
        fprintf(stderr, "ERROR: Unable to create stego image %s\n", encInfo->stego_image_fname);
        return e_failure;
    }

    printf("open_files: success\n");
    return e_success;
}


uint get_image_size_for_bmp(FILE *fptr_image)
{
    uint width, height;
    fseek(fptr_image, 18, SEEK_SET);

    fread(&width, sizeof(int), 1, fptr_image);
    fread(&height, sizeof(int), 1, fptr_image);

    printf("width = %u, height = %u\n", width, height);

    return width * height * 3;
}


uint get_file_size(FILE *fptr)
{
    fseek(fptr, 0, SEEK_END);
    uint size = ftell(fptr);
    rewind(fptr);
    return size;
}


Status check_capacity(EncodeInfo *encInfo)
{
    printf("Enter the magic string :\n");
    scanf(" %[^\n]", encInfo->magic_string);
    encInfo->magic_string_size = strlen(encInfo->magic_string);

    encInfo->size_secret_file = get_file_size(encInfo->fptr_secret);
    encInfo->size_extn_secret_file = strlen(encInfo->extn_secret_file);

    uint image_capacity = get_image_size_for_bmp(encInfo->fptr_src_image);
    rewind(encInfo->fptr_src_image);
    long required_size = ((encInfo->magic_string_size + 4) +
                          (encInfo->size_secret_file + 4) +
                          (encInfo->size_extn_secret_file + 4) * 8);

    printf("magic_size=%d, secret_size=%lu, extn_size=%u, image_capacity=%u, required=%ld\n",
           encInfo->magic_string_size, encInfo->size_secret_file, encInfo->size_extn_secret_file,
           image_capacity, required_size);

    if (image_capacity < required_size)
    {
        printf("Error: Image does not have enough capacity\n");
        return e_failure;
    }

    printf("check_capacity: success\n");
    return e_success;
}


Status copy_bmp_header(FILE *fptr_src_image, FILE *fptr_dest_image)
{
    unsigned char buffer[54];

    if (fread(buffer, 1, 54, fptr_src_image) != 54)
    {
        printf("copy_bmp_header: failed while reading\n");
        return e_failure;
    }

    if (fwrite(buffer, 1, 54, fptr_dest_image) != 54)
    {
        printf("copy_bmp_header: failed while writing\n");
        return e_failure;
    }

    printf("copy_bmp_header: success\n");
    return e_success;
}


Status encode_byte_to_lsb(char data, char *image_buffer)
{
    if (!image_buffer)
    {
        printf("encode_byte_to_lsb: NULL buffer\n");
        return e_failure;
    }

    for (int i = 0, n = 7; i < 8; i++, n--)
    {
        unsigned int mask = 1 << n;
        unsigned int get = (data & mask) >> n;
        image_buffer[i] = image_buffer[i] & 0xFE;
        image_buffer[i] = image_buffer[i] | get;
    }

    return e_success;
}


Status encode_size_to_lsb(uint data, char *image_buffer)
{
    if (!image_buffer) return e_failure;

    for (int i = 0, n = 31; i < 32; i++, n--)
    {
        unsigned int mask = 1 << n; 
        unsigned int get = (data & mask) >> n;
        image_buffer[i] = image_buffer[i] & 0xFE;
        image_buffer[i] = image_buffer[i] | get;
    }

    return e_success;
}


Status encode_string_len(const char *magic_string, EncodeInfo *encInfo)
{
    unsigned char buffer[32];
    if (fread(buffer, 1, 32, encInfo->fptr_src_image) != 32)
    {
        printf("encode_string_len: failed while reading\n");
        return e_failure;
    }

    if (encode_size_to_lsb(encInfo->magic_string_size, buffer) != e_success)
    {
        printf("encode_string_len: failed inside encode_size_to_lsb\n");
        return e_failure;
    }

    if (fwrite(buffer, 1, 32, encInfo->fptr_stego_image) != 32)
    {
        printf("encode_string_len: failed while writing\n");
        return e_failure;
    }

    printf("encode_string_len: success\n");
    return e_success;
}


Status encode_magic_string(const char *magic_string, EncodeInfo *encInfo)
{
    char buf1[8];
    for (int i = 0; i < encInfo->magic_string_size; i++)
    {
        if (fread(buf1, 8, 1, encInfo->fptr_src_image) != 1)
        {
            printf("encode_magic_string: failed while reading char %d\n", i);
            return e_failure;
        }

        if (encode_byte_to_lsb(magic_string[i], buf1) != e_success)
        {
            printf("encode_magic_string: failed at char %d\n", i);
            return e_failure;
        }

        if (fwrite(buf1, 8, 1, encInfo->fptr_stego_image) != 1)
        {
            printf("encode_magic_string: failed while writing char %d\n", i);
            return e_failure;
        }
    }

    printf("encode_magic_string: success\n");
    return e_success;
}


Status encode_secret_file_extn(const char *file_extn, EncodeInfo *encInfo)
{
    char buf1[8];
    for (int i = 0; i < encInfo->size_extn_secret_file; i++)
    {
        if (fread(buf1, 8, 1, encInfo->fptr_src_image) != 1)
        {
            printf("encode_secret_file_extn: failed reading char %d\n", i);
            return e_failure;
        }

        if (encode_byte_to_lsb(file_extn[i], buf1) != e_success)
        {
            printf("encode_secret_file_extn: failed at char %d\n", i);
            return e_failure;
        }

        if (fwrite(buf1, 8, 1, encInfo->fptr_stego_image) != 1)
        {
            printf("encode_secret_file_extn: failed writing char %d\n", i);
            return e_failure;
        }
    }

    printf("encode_secret_file_extn: success\n");
    return e_success;
}


Status encode_secret_file_data(EncodeInfo *encInfo)
{
    char buff[8];
    char ch;

    rewind(encInfo->fptr_secret);

    for (int i = 0; i < encInfo->size_secret_file; i++)
    {
        if (fread(&ch, 1, 1, encInfo->fptr_secret) != 1)
        {
            printf("encode_secret_file_data: failed reading secret byte %d\n", i);
            return e_failure;
        }

        if (fread(buff, 8, 1, encInfo->fptr_src_image) != 1)
        {
            printf("encode_secret_file_data: failed reading image bytes for secret byte %d\n", i);
            return e_failure;
        }

        if (encode_byte_to_lsb(ch, buff) != e_success)
        {
            printf("encode_secret_file_data: failed at secret byte %d\n", i);
            return e_failure;
        }

        if (fwrite(buff, 8, 1, encInfo->fptr_stego_image) != 1)
        {
            printf("encode_secret_file_data: failed writing secret byte %d\n", i);
            return e_failure;
        }
    }

    printf("encode_secret_file_data: success\n");
    return e_success;
}


Status copy_remaining_img_data(FILE *fptr_src, FILE *fptr_dest)
{
    char ch;
    while (fread(&ch, 1, 1, fptr_src) > 0)
    {
        if (fwrite(&ch, 1, 1, fptr_dest) != 1)
        {
            printf("copy_remaining_img_data: failed while writing\n");
            return e_failure;
        }
    }
    printf("copy_remaining_img_data: success\n");
    return e_success;
}

Status do_encoding(EncodeInfo *encInfo)
{
   
    if (open_files(encInfo) == e_failure)
    {
        printf("do_encoding: failed at open_files\n");
        return e_failure;
    }

    
    if (check_capacity(encInfo) == e_failure)
    {
        printf("do_encoding: failed at check_capacity\n");
        return e_failure;
    }

    
    if (copy_bmp_header(encInfo->fptr_src_image, encInfo->fptr_stego_image) == e_failure)
    {
        printf("do_encoding: failed at copy_bmp_header\n");
        return e_failure;
    }

    
    if (encode_string_len(encInfo->magic_string, encInfo) == e_failure)
    {
        printf("do_encoding: failed at encode_string_len\n");
        return e_failure;
    }

    
    if (encode_magic_string(encInfo->magic_string, encInfo) == e_failure)
    {
        printf("do_encoding: failed at encode_magic_string\n");
        return e_failure;
    }

    
    char buffer[32];
    if (fread(buffer, 1, 32, encInfo->fptr_src_image) != 32)
    {
        printf("do_encoding: failed reading for extension length\n");
        return e_failure;
    }
    if (encode_size_to_lsb(encInfo->size_extn_secret_file, buffer) != e_success)
    {
        printf("do_encoding: failed at encode_size_to_lsb (extn length)\n");
        return e_failure;
    }
    if (fwrite(buffer, 1, 32, encInfo->fptr_stego_image) != 32)
    {
        printf("do_encoding: failed writing extension length\n");
        return e_failure;
    }

    
    if (encode_secret_file_extn(encInfo->extn_secret_file, encInfo) == e_failure)
    {
        printf("do_encoding: failed at encode_secret_file_extn\n");
        return e_failure;
    }

    
    if (fread(buffer, 1, 32, encInfo->fptr_src_image) != 32)
    {
        printf("do_encoding: failed reading for secret file size\n");
        return e_failure;
    }
    if (encode_size_to_lsb(encInfo->size_secret_file, buffer) != e_success)
    {
        printf("do_encoding: failed at encode_size_to_lsb (file size)\n");
        return e_failure;
    }
    if (fwrite(buffer, 1, 32, encInfo->fptr_stego_image) != 32)
    {
        printf("do_encoding: failed writing secret file size\n");
        return e_failure;
    }

    
    if (encode_secret_file_data(encInfo) == e_failure)
    {
        printf("do_encoding: failed at encode_secret_file_data\n");
        return e_failure;
    }

    
    if (copy_remaining_img_data(encInfo->fptr_src_image, encInfo->fptr_stego_image) == e_failure)
    {
        printf("do_encoding: failed at copy_remaining_img_data\n");
        return e_failure;
    }

    // printf("%d\n",encInfo->magic_string_size);
    // printf("%s\n",encInfo->magic_string);
    // printf("%ld\n",encInfo->size_secret_file);
    printf("do_encoding: success ✅\n");
    return e_success;
}
