#include <stdio.h>
#include "encode.h"
#include "decode.h"
#include <string.h>
#include "types.h"

int main(int argc,char *argv[])
{
    EncodeInfo encInfo;
    DecodeInfo decInfo;
   // uint img_size;

    // Fill with sample filenames
    encInfo.src_image_fname = "beautiful.bmp";
    encInfo.secret_fname = "secret.txt";
    encInfo.stego_image_fname = "stego_img.bmp";

    // Test open_files
    /*if (open_files(&encInfo) == e_failure)
    {
    	printf("ERROR: %s function failed\n", "open_files" );
    	return 1;
    }
    else
    {
    	printf("SUCCESS: %s function completed\n", "open_files" );
    }

    // Test get_image_size_for_bmp
   uint img_size;  // declare img_size before using
    img_size = get_image_size_for_bmp(encInfo.fptr_src_image);
    printf("INFO: Image size = %u\n", img_size);*/
    uint res=check_operation_type(argv);
     if(res==e_encode)
    {
         printf("operation encoding started");
        if(read_and_validate_encode_args(argc,argv, &encInfo)==e_success)
        {
            if (do_encoding(&encInfo) == e_success)
           
            return e_success;
        }

         return 0;
    }
     if(res==e_decode)
    {
        printf("operation decoding started");
        if(read_and_validate_decode_args(argc,argv, &decInfo)==e_success)
        {
            if (do_decoding(&decInfo) == e_success)
             
            return e_success;
        }

         return 0;
    }

}
    OperationType check_operation_type(char *argv[])
    {
        if(strcmp(argv[1],"-e")==0)
        {
            return e_encode;
        }
        if(strcmp(argv[1],"-d")==0)
        {
            return  e_decode;
        }
        else
        {
            return e_unsupported;
        }
    }