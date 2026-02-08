#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "decode.h"
#include "common.h"
#include "types.h"

Status skip_bmp_header(FILE *fptr) //function prototype for skipping the bmp header
{
    fseek(fptr, 54, SEEK_SET); //Skip BMP header (first 54 bytes) 
    return e_success; //return as success
}

Status read_and_validate_decode_args(int argc, char *argv[], DecodeInfo *decInfo) //function prototype for read CLA
{

    if (strstr(argv[2], ".bmp") == NULL) //check if stego image filename contains ".bmp"
    {
        printf("ERROR: Stego image must be a .bmp file\n"); //printf error if not bmp file
        return e_failure; //return as failure
    }

    decInfo->stego_image_fname = argv[2]; //assign stego image filename from CLA

    if (argc == 4) //check if output filename provided in args
        decInfo->output_fname = argv[3]; //assign output filename from args
    else
        decInfo->output_fname = "decoded_secret.txt"; //default output filename if none provided 

    return e_success; //return as success
}

int decode_byte_from_lsb(char *image_buffer) //function prototype for decoding byte from lsb
{
    int data = 0; //intilizing the data variable as 0
    for (int i = 0; i < 8; i++) //run the loop for 8 times [0-7]
    {
        data = (data << 1) | (image_buffer[i] & 1); //shift data left by 1 and add LSB of current  byte
    }
    return data; //return the reconstructed byte of data
}

int decode_size_from_lsb(char *image_buffer) //function prototype for decode size from lsb
{
    int size = 0; //intilizes the size variable as 0
    for (int i = 0; i < 32; i++) //run the loop upto 32 times [0-31]
    {
        size = (size << 1) | (image_buffer[i] & 1); //shift size left by 1 and add LSB of current byte
    }
    return size; //return the size of 32-bit value
}

Status decode_magic_string(DecodeInfo *decInfo) //function prototype for decoding a magic string
{
    char image_buffer[8]; //buffer to read 8 bytes per character

    char decoded_magic[3] = {0}; //buffer to store decoded magic string ,intilizes with null chars

    for (int i = 0; i < strlen(MAGIC_STRING); i++) //loop over each character in predefined magic string
    {
        fread(image_buffer, 8, 1, decInfo->fptr_stego_image); //read 8 bytes of data from stego to decode one char

        decoded_magic[i] = decode_byte_from_lsb(image_buffer); //decode one byte from image LSBs and store in decode_magic
    }

    decoded_magic[strlen(MAGIC_STRING)] = '\0'; //Null-termination decoded string explicitly

    if (strcmp(decoded_magic, MAGIC_STRING) == 0) //compare decoded string with expected magic string
    {
        printf("INFO: Magic string matched (%s)\n", decoded_magic); //print the message if magic string matches
        return e_success; //return as success
    }
    else
    {
        printf("ERROR: Magic string mismatch (%s != %s)\n", decoded_magic, MAGIC_STRING); //print the message magic string mismatch
        return e_failure; //return as failure
    }
}

Status decode_secret_file_extn_size(DecodeInfo *decInfo) //function prototype for decode secret file extn size
{
    char buffer[32]; //buffer to read 32 bytes from stego image

    fread(buffer, 32, 1, decInfo->fptr_stego_image); //read 32 bytes representing extension size from image

    decInfo->extn_size = decode_size_from_lsb(buffer); //decode 32 bit extension size from buffer LSBs

    printf("INFO: Extension size = %d\n", decInfo->extn_size); //print decoded extension size info
    return e_success; //return as success
}

Status decode_secret_file_extn(DecodeInfo *decInfo) //function prototype for decode secret file extn
{
    char image_buffer[8]; //buffer to hold 8 bytes for decoding each character of extension

    for (int i = 0; i < decInfo->extn_size; i++) //run the loop upto extn size times
    {
        fread(image_buffer, 8, 1, decInfo->fptr_stego_image); //read 8 bytes data from stego image for each extension char

        decInfo->file_extn[i] = decode_byte_from_lsb(image_buffer); //decode one byte from image LSBs and store in the extension buffer
    }
    decInfo->file_extn[decInfo->extn_size] = '\0'; //Null-termination the decode file extension string
    printf("INFO: File extension: %s\n", decInfo->file_extn); //print the message for decoded file extension info
    return e_success; //return as success
}

Status decode_secret_file_size(DecodeInfo *decInfo) //function prototype for decode secret file size
{
    char buffer[32]; //buffer to read 32 bytes for secret file size

    fread(buffer, 32, 1, decInfo->fptr_stego_image); //read 32 bytes reperesenting secret file size from image

    decInfo->secret_file_size = decode_size_from_lsb(buffer);//decode 32 bit secret file size from buffer LSBs

    printf("INFO: Secret file size = %ld bytes\n", decInfo->secret_file_size); //print decoded secret file size info
    return e_success; //return as success
}

Status decode_secret_file_data(DecodeInfo *decInfo) //function prototype for decode secret file data 
{
    char image_buffer[8]; //buffer to hold 8 bytes for decoding each byte data

    for (long i = 0; i < decInfo->secret_file_size; i++) //run the loop upto secret file size times
    {
        fread(image_buffer, 8, 1, decInfo->fptr_stego_image); //read 8 bytes from stego image for each data byte 

        char ch = decode_byte_from_lsb(image_buffer); //decode one byte from image LSBs

        fwrite(&ch, 1, 1, decInfo->fptr_output); //write decoded byte to output file
    }
    return e_success; //return as success after decoding all secret data
}

Status do_decoding(DecodeInfo *decInfo) //function prototype for doing decoding process
{
    decInfo->fptr_stego_image = fopen(decInfo->stego_image_fname, "rb"); //open stego image file in binary read mode
    if (decInfo->fptr_stego_image == NULL) //check if file opened successfully
    {
        perror("fopen"); //print system error for fopen failure
        fprintf(stderr, "ERROR: Unable to open file %s\n", decInfo->stego_image_fname); //print the error message
        return e_failure; //return as failure
    }

    printf("INFO: Decoding started...\n"); //inform user that decoding has started

    skip_bmp_header(decInfo->fptr_stego_image); //skip bmp header bytes to get to encoded data

    if (decode_magic_string(decInfo) == e_failure) //Decode Magic String from LSBs
    {
        printf("ERROR: Magic string mismatch. Not a stegged image!\n"); //print error if magic string from image LSBs
        fclose(decInfo->fptr_stego_image); //close stego image file
        return e_failure; //return as failure
    }

    decode_secret_file_extn_size(decInfo); // Decode secret file extension

    decode_secret_file_extn(decInfo); //decode secret file extension string '.txt'

    decode_secret_file_size(decInfo); //Decode secret file size in bytes

    decInfo->fptr_output = fopen(decInfo->output_fname, "wb"); // Decode secret file data using write binary mode
    if (decInfo->fptr_output == NULL) //check if uotput file opened successfully 
    {
        perror("fopen"); //print system error for fopen failure
        return e_failure; //return as failure
    }

    decode_secret_file_data(decInfo); //decode actual secret file data from stego image and write to output

    fclose(decInfo->fptr_stego_image); //close stego image file after decoding complete
    fclose(decInfo->fptr_output); //close output file after writing decoded data

    printf("INFO: Decoding successful. Secret file extracted as: %s\n", decInfo->output_fname); //printing message successfully extracted
    return e_success; //return as success
}