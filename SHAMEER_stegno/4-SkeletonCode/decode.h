#ifndef DECODE_H
#define DECODE_H

#include <stdio.h>
#include "types.h"

typedef struct _DecodeInfo
{
    /* Source stego image */
    char *stego_image_fname;
    FILE *fptr_stego_image;

    /* Output file info */
    char *output_fname;
    FILE *fptr_output;

    /* Extracted info */
    int extn_size;
    char file_extn[8];
    long secret_file_size;
} DecodeInfo;

/* Function prototypes */

OperationType check_operation_type(char *argv[]);

Status read_and_validate_decode_args(int argc, char *argv[], DecodeInfo *decInfo);

Status do_decoding(DecodeInfo *decInfo);

Status decode_magic_string(DecodeInfo *decInfo);

Status decode_secret_file_extn_size(DecodeInfo *decInfo);

Status decode_secret_file_extn(DecodeInfo *decInfo);

Status decode_secret_file_size(DecodeInfo *decInfo);

Status decode_secret_file_data(DecodeInfo *decInfo);

int decode_byte_from_lsb(char *image_buffer);

int decode_size_from_lsb(char *image_buffer);

#endif