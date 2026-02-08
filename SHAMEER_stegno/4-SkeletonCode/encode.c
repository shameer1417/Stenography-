#include <stdio.h>
#include "encode.h"
#include "types.h"
#include "common.h"

/* Function Definitions */

/* Get image size
 * Input: Image file ptr
 * Output: width * height * bytes per pixel (3 in our case)
 * Description: In BMP Image, width is stored in offset 18,
 * and height after that. size is 4 bytes
 */
uint get_image_size_for_bmp(FILE *fptr_image) //function prototype for get image size for bmp
{
    uint width, height; //declaring the variables width and height
    fseek(fptr_image, 18, SEEK_SET); // Seek to 18th byte

    fread(&width, sizeof(int), 1, fptr_image); // Read the width (an int)
    printf("width = %u\n", width); //print width of image

    fread(&height, sizeof(int), 1, fptr_image);  // Read the height (an int)
    printf("height = %u\n", height); //print height of image 

    return width * height * 3; // Return image capacity in the form of pixels
}

/* 
 * Get File pointers for i/p and o/p files
 * Inputs: Src Image file, Secret file and
 * Stego Image file
 * Output: FILE pointer for above files
 * Return Value: e_success or e_failure, on file errors
 */
Status open_files(EncodeInfo *encInfo) //function prototype for opeing the file
{
    encInfo->fptr_src_image = fopen(encInfo->src_image_fname, "rb"); // Open source image file using read binary mode
    if (encInfo->fptr_src_image == NULL) //if the src image is null 
    {
        perror("fopen"); //error in opening the source image 
        fprintf(stderr, "ERROR: Unable to open source image file %s\n", encInfo->src_image_fname);//prints the message
        return e_failure; //returns as failure
    }

    encInfo->fptr_secret = fopen(encInfo->secret_fname, "rb"); // Open secret file using a read binary mode
    if (encInfo->fptr_secret == NULL) //if the secret file is null
    {
        perror("fopen"); //error in opening the secret file of image 
        fprintf(stderr, "ERROR: Unable to open secret file %s\n", encInfo->secret_fname); //prints the message
        fclose(encInfo->fptr_src_image); //close previously opened src image file to avaoid resource leak
        return e_failure; //return as failure
    }

    encInfo->fptr_stego_image = fopen(encInfo->stego_image_fname, "wb"); // Open output stego image file using write binary mode
    if (encInfo->fptr_stego_image == NULL) //check if output file is opened successfully
    {
        perror("fopen"); //print error message for opening  the file 
        fprintf(stderr, "ERROR: Unable to open output file %s\n", encInfo->stego_image_fname); //prints the message
        fclose(encInfo->fptr_src_image); //close previously opened src image to avoid leaks
        fclose(encInfo->fptr_secret); //close previously opened secret file to avoid leaks
        return e_failure; //return as failure
    }

    printf("INFO: All files opened successfully.\n"); //print success message when all files opened properly 
    return e_success; //return as success
}

Status read_and_validate_encode_args(int argc, char *argv[], EncodeInfo *encInfo) //function prototype for read and validation
{
    if (argc < 4 || argc > 5) //checking for number of command line arguments
    {
        fprintf(stderr, "ERROR: Usage -> ./a.out -e <source.bmp> <secret.txt> [output.bmp]\n"); //prints the message
        return e_failure; //return as failure
    }

    if (strcmp(argv[1], "-e") != 0) //check first args is '-e' encode flag
    {
        fprintf(stderr, "ERROR: Missing or invalid -e flag\n"); //prints the error message
        return e_failure; //return as failure
    }

    if (strstr(argv[2], ".bmp") == NULL) //check if src image file end with '.bmp'
    {
        fprintf(stderr, "ERROR: Source image must be a .bmp file\n"); //prints the message of error
        return e_failure; //return as failure
    }
    encInfo->src_image_fname = argv[2]; //assigning src image filename to structure

    if (strchr(argv[3], '.') == NULL) //check if secret file has a extension '.'
    {
        fprintf(stderr, "ERROR: Secret file must have a valid name with extension\n"); //prints the erroe message
        return e_failure; //return as failure
    }
    encInfo->secret_fname = argv[3]; //assign secret filename to structure

    if (argc == 5) //check if optional file name is provided
        encInfo->stego_image_fname = argv[4]; //assign user_provided file name 
    else
        encInfo->stego_image_fname = "stego.bmp"; //default output file name if not provided

    return e_success; //after successful validation return as success
}

Status check_capacity(EncodeInfo *encInfo) //function prototype for checking capacity image
{
     encInfo->image_capacity = get_image_size_for_bmp(encInfo->fptr_src_image); //get total capacity of image in bits for embedded data

    encInfo->size_secret_file = get_file_size(encInfo->fptr_secret); //get size of secret file in bytes

    char *ext = strchr(encInfo->secret_fname, '.'); //extract file extension from secret filename

    uint ext_len = (ext != NULL) ? strlen(ext) : 0; //caluculate the length of extension include '.'

    uint required_bits = (strlen(MAGIC_STRING) * 8) + 32 + (strlen(ext) * 8) + 32 + (encInfo->size_secret_file * 8); //calculate total required bits for encoding

     if (encInfo->image_capacity >= required_bits) //check if image capacity is sufficient for all data
       {
           printf("Sufficient capacity available in source image.\n"); //print success message for capacity
           return e_success; //return as success
       } 
    else
    {
        printf("Insufficient image capacity for encoding.\n"); //print msg for insufficient capacity
        return e_failure; //return as failure
    }      

    printf("Image capacity: %u bytes\n", encInfo->image_capacity); //prints the image capacity
    printf("Required size:  %d bytes\n", required_bits); //prints the required size
 
}

uint get_file_size(FILE *fptr) //function prototype for getting file size
{
    {
    uint size; //declaring the size

    fseek(fptr, 0, SEEK_END); // Move file pointer to end of file

    size = ftell(fptr); // Get the current file position (this equals file size)

    rewind(fptr); // Reset file pointer back to start

    return size; //return the size of file
   }
}

Status copy_bmp_header(FILE *fptr_src_image, FILE *fptr_dest_image) //function prototype for cpy bmp header
{
    rewind(fptr_src_image); //reset file pointer at start of src image

    char header[54]; //buffer of 54 bytes to hold header

    fread(header, 54, 1, fptr_src_image); //read bmp header from src image

    fwrite(header, 54, 1, fptr_dest_image); //write bmp header to output stego image

    return e_success; //return as success
}

Status encode_byte_to_lsb(char data, char *image_buffer) //function prototype for encode byte to lsb
{
    for (int i = 0; i < 8; i++) //run the loop 8 times [0-7]
    {
        image_buffer[i] &= 0xFE;  // clear LSB of current image byte

        image_buffer[i] |= ((data >> (7 - i)) & 1); //set LSB to current bit of data byte 
    }
    return e_success; //return as success
}

Status encode_size_to_lsb(int data, char *image_buffer) //function prototype for encode size to lsb
{
    for (int i = 0; i < 32; i++) //run the loop 32 times [0-31]
    {
        image_buffer[i] &= 0xFE; //clear LSB of current image byte

        image_buffer[i] |= ((data >> (31 - i)) & 1); //set LSB to current bit of data size
    }
    return e_success; //return as success
}

Status encode_data_to_image(char *data, int size, FILE *fptr_src_image, FILE *fptr_stego_image) //function prototype for encode data to image
{
    char image_buffer[8]; //buffer to read 8 bytes from image[1 byte = 8 bits]

    for (int i = 0; i < size; i++) //run the loop upto size times
    {
        fread(image_buffer, 8, 1, fptr_src_image); //read 8 bytes from src image to modify LSBs

        encode_byte_to_lsb(data[i], image_buffer); //encode one byte of data into LSBs of 8 bytes from image

        fwrite(image_buffer, 8, 1, fptr_stego_image); //write modified 8 bytes to stego image
    }
    return e_success; //return as success
}

Status encode_magic_string(const char *magic_string, EncodeInfo *encInfo) //function prototype for encode magic string
{
    encode_data_to_image((char *)magic_string, strlen(magic_string),
                         encInfo->fptr_src_image, encInfo->fptr_stego_image); //encode predefined magic string into image LSBs
    return e_success; //return as success
}
Status encode_secret_file_extn_size(long extn_size, EncodeInfo *encInfo) //function prototype for secret file extn size
{
    char buffer[32]; //buffer to read 32 bytes from src image

    fread(buffer, 32, 1, encInfo->fptr_src_image); //read 32 bytes from src image

    encode_size_to_lsb(extn_size, buffer); //encode the extension size as 32 bits into buffer LSBs

    fwrite(buffer, 32, 1, encInfo->fptr_stego_image); //write modified buffer to stego image

    return e_success; //return as success
}
Status encode_secret_file_extn(const char *file_extn, EncodeInfo *encInfo) //function prototype for secret file extn 
{
    encode_data_to_image((char *)file_extn, strlen(file_extn),
                         encInfo->fptr_src_image, encInfo->fptr_stego_image); //encode secret file extension string into image LSBs
    return e_success; //return as success
}

Status encode_secret_file_size(long file_size, EncodeInfo *encInfo) //function prototype for secret file size
{
    char buffer[32]; //buffer to read 32 bytes from src image 

    fread(buffer, 32, 1, encInfo->fptr_src_image); //read 32 bytes from src image

    encode_size_to_lsb(file_size, buffer); //encode secret file size as 32 bit into buffer LSBs

    fwrite(buffer, 32, 1, encInfo->fptr_stego_image); //write modified buffer to stego image

    return e_success; //return as success
}

Status encode_secret_file_data(EncodeInfo *encInfo) //function prototype for secret file data encoding
{
    char ch; //declaring the character

    while (fread(&ch, 1, 1, encInfo->fptr_secret)) //loop over each byte of secret file data EOF
    {
        char image_buffer[8]; //buffer to hold 8 bytes from src image to modify LSBs

        fread(image_buffer, 8, 1, encInfo->fptr_src_image); //read 8 bytes of data from src image

        encode_byte_to_lsb(ch, image_buffer); //encode one byte of secret file data in 8  bytes of image LSBs

        fwrite(image_buffer, 8, 1, encInfo->fptr_stego_image); //write modified bytes to stego image
    }
    return e_success; //return as success
}

Status copy_remaining_image_data(FILE *fptr_src, FILE *fptr_dest) //function prototype for copy ramaining image data
{
    char ch; //declaring the character

    while (fread(&ch, 1, 1, fptr_src)) //copy remaining bytes from src image to stego image
    {
        fwrite(&ch, 1, 1, fptr_dest); //write byte to destination image
    }
    return e_success; //return as success
}

Status do_encoding(EncodeInfo *encInfo) //function prototype for doing encoding 
{
    
    if(open_files(encInfo) == e_success) //open all required files and check success
    {
        //open file success
    }
    else
    {
      //open file failed

      return e_failure;
    }

    if(check_capacity(encInfo) == e_success) //check if src image has enough capacity
    {
        //check capacity success
    }
    else
    {
      //check capacity failed

      return e_failure; //return as failure
    }

    if (copy_bmp_header(encInfo->fptr_src_image, encInfo->fptr_stego_image) == e_success) //copy bmp header from src to stego
    {
        printf("INFO: Copy BMP header success\n"); //prints the message as success
    }
    else
    {
        printf("ERROR: Copy BMP header failed\n"); //prints the message as error
        return e_failure; //return as failure
    }

    if (encode_magic_string(MAGIC_STRING, encInfo) == e_success) //encode magic string into image to identify stego data
    {
        printf("INFO: Encode magic string success\n"); //prints the success message
    }
    else
    {
        printf("ERROR: Encode magic string failed\n"); //prints the error message
        return e_failure; //return as failure
    }

    if (encode_secret_file_extn_size(strlen(encInfo->extn_secret_file), encInfo) == e_success)  // Encode secret file extension string size
    {
        printf("INFO: Encode secret file extension size success\n"); //prints the success message
    }
    else
    {
        printf("ERROR: Encode secret file extension size failed\n"); //prints the error message 
        return e_failure; //return as failure
    }

    if (encode_secret_file_extn(encInfo->extn_secret_file, encInfo) == e_success)  // Encode secret file extension string data itself
    {
        printf("INFO: Encode secret file extension success\n"); //print the success message
    }
    else
    {
        printf("ERROR: Encode secret file extension failed\n"); //prints the error message
        return e_failure; //return as failure
    }

    if (encode_secret_file_size(encInfo->size_secret_file, encInfo) == e_success) // Encode secret file size in bytes
    {
        printf("INFO: Encode secret file size success\n"); //prints the success message
    }
    else
    {
        printf("ERROR: Encode secret file size failed\n"); //prints the error message
        return e_failure; //return as failure
    }

    if (encode_secret_file_data(encInfo) == e_success)  // Encode secret file data into image
    {
        printf("INFO: Encode secret file data success\n"); //print the successful image
    }
    else
    {
        printf("ERROR: Encode secret file data failed\n"); //prints the error message
        return e_failure; //return as failure
    }

     //copy any remaining image data after secret data embedding
    if (copy_remaining_image_data(encInfo->fptr_src_image, encInfo->fptr_stego_image) == e_success) //
    {
        printf("INFO: Copy remaining image data success\n"); //prints the success message
    }
    else
    {
        printf("ERROR: Copy remaining image data failed\n"); //prints the error message
        return e_failure; //return as failure
    }

    printf("INFO: ## Encoding done successfully ##\n"); //prints the message encoding done successfully
    return e_success; //return as success after all successful encoding data
}
