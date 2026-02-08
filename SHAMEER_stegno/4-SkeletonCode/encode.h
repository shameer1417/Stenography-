#ifndef ENCODE_H
#define ENCODE_H
#include<string.h>

#include "types.h" // Contains user defined types

/* 
 * Structure to store information required for
 * encoding secret file to source Image
 * Info about output and intermediate data is
 * also stored
 */

#define MAX_SECRET_BUF_SIZE 1
#define MAX_IMAGE_BUF_SIZE (MAX_SECRET_BUF_SIZE * 8)
#define MAX_FILE_SUFFIX 4

typedef struct _EncodeInfo
{
    /* Source Image info */
    char *src_image_fname;
    FILE *fptr_src_image;
    uint image_capacity;
    uint bits_per_pixel;
    char image_data[MAX_IMAGE_BUF_SIZE];

    /* Secret File Info */
    char *secret_fname;
    FILE *fptr_secret;
    char extn_secret_file[MAX_FILE_SUFFIX];
    char secret_data[MAX_SECRET_BUF_SIZE];
    long size_secret_file;

    /* Stego Image Info */
    char *stego_image_fname;
    FILE *fptr_stego_image;

} EncodeInfo;


/* Encoding function prototype */
OperationType check_operation_type(char *argv[]);
/* Check operation type */
//OperationType check_operation_type(char *argv[]);

/* Read and validate Encode args from argv */
Status read_and_validate_encode_args(int argc,char *argv[], EncodeInfo *encInfo);
/* Perform the encoding */
Status do_encoding(EncodeInfo *encInfo);

/* Get File pointers for i/p and o/p files */
Status open_files(EncodeInfo *encInfo);

/* check capacity */
Status check_capacity(EncodeInfo *encInfo);

/* Get image size */
uint get_image_size_for_bmp(FILE *fptr_image);

/* Get file size */
uint get_file_size(FILE *fptr);

/* Copy bmp image header */
Status copy_bmp_header(FILE *fptr_src_image, FILE *fptr_dest_image);

/* Store Magic String */
Status encode_magic_string(const char *magic_string, EncodeInfo *encInfo);

/* Encode secret file extenstion */
Status encode_secret_file_extn_size(long extn_size, EncodeInfo *encInfo);
//find size
//char buffer[32]
//

Status encode_secret_file_extn(const char *file_extn, EncodeInfo *encInfo);

/* Encode secret file size */
//encode_data to image(file_extn,strlen(fle_extn)),encinfo->fptr_src_image,encinfo->fptr_dest_image
Status encode_secret_file_size(long file_size, EncodeInfo *encInfo);

/* Encode secret file data*/
Status encode_secret_file_data(EncodeInfo *encInfo);

/* Encode function, which does the real encoding */
//char buffer[encinfo->size_secret_file];
//->read a encinfo->size_secret_file bytes of data from fptr_secret and store into the buffer.
//encode_data_to_image(buffer, encinfo->size_secret_file, src_, fptr_stego_image);
//
Status encode_data_to_image(char *data, int size, FILE *fptr_src_image, FILE *fptr_stego_image);
 //loop(size times)
 //read and write operation
 //encode bytes to lsb(data[i],buffer)
/* Encode a byte into LSB of image data array */
Status encode_byte_to_lsb(char data, char *image_buffer);
//loop(8 times)
//clear the lsb of image buffer[]
//get the bit from th data(MSB to LSB)&move the bit to lsb
//set the getted data into image buffer[]
/* Copy remaining image bytes from src to stego image after encoding */
Status copy_remaining_image_data(FILE *fptr_src, FILE *fptr_dest);
//code
Status encode_size_to_lsb(int data,char*image_buffer);
//loop (32times)
//clear the lsb bit in the image buffer[]
//get the bit from size(int)(msb to lsb) 7move the bit to lsb
//set the getted bit into imagebuffer[]

#endif
