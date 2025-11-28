#include <stdio.h>
#include <string.h>
#include "encode.h"
#include "decode.h"
#include "types.h"


int main(int argc, char *argv[])
{
    if (argc < 2)
    {
        printf("For Encoding : ./a.out -e <original.bmp_file> <secret_file> <newfile.bmp>\n");
        printf("For Decoding : ./a.out -d <encoded.bmp_file>\n");
        return 0;
    }

    if (check_operation_type(argv) == e_encode)
    {
        EncodeInfo encInfo;  

        if (read_and_validate_encode_args(argv, &encInfo) == e_failure)
        {
            printf("Error: Invalid encoding arguments\n");
            return e_failure;
        }

        if (do_encoding(&encInfo) == e_success)
        {
            printf("INFO: Encoding is completed successfully!\n");
            return e_success;
        }
        else
        {
            printf("Error: Encoding failed!\n");
            return e_failure;
        }
    }
    else if (check_operation_type(argv) == e_decode)
    {
        if (argc < 3)
        {
            printf("Error: Missing stego image filename\n");
            printf("Usage: ./a.out -d <encoded.bmp_file>\n");
            return e_failure;
        }

        DecodeInfo decInfo;
        strcpy(decInfo.stego_image_fname, argv[2]);
        char *ext = strrchr(argv[3], '.');
        *ext='\0';
        if (argv[3] != NULL)
        {
            strcpy(decInfo.out_file ,argv[3]);
        }
        else
        {
            strcpy(decInfo.out_file ,"decode_output");
        }
        if (do_decoding(&decInfo) == e_success)
        {
            printf("INFO: Decoding is completed successfully!\n");
            return e_success;
        }
        else
        {
            printf("Error: Decoding failed!\n");
            return e_failure;
        }
    }
    else
    {
        printf("For Encoding : ./a.out -e <original.bmp_file> <secret_file> <newfile.bmp>\n");
        printf("For Decoding : ./a.out -d <encoded.bmp_file>\n");
        return e_failure;
    }
}
