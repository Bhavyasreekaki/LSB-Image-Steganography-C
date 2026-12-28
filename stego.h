#ifndef STEGO_H
#define STEGO_H

#include <stdio.h>
#include <stdint.h>

#define MAGIC_STRING        "#*"
#define MAGIC_STRING_LEN    2
#define BMP_HEADER_SIZE     54
#define MAX_EXTN_LEN        8

typedef enum {
    STATUS_SUCCESS = 0,
    STATUS_FAILURE = 1
} Status;

typedef enum {
    OP_ENCODE,
    OP_DECODE,
    OP_UNSUPPORTED
} OperationType;

typedef struct {
    char *src_image_fname;
    FILE *fptr_src_image;

    char *secret_fname;
    FILE *fptr_secret;
    char secret_extn[MAX_EXTN_LEN];
    long secret_file_size;

    char *stego_image_fname;
    FILE *fptr_stego_image;
} EncodeInfo;

typedef struct {
    char *stego_image_fname;
    FILE *fptr_stego_image;

    char output_fname[64];
    FILE *fptr_output;
    int extn_size;
    char extn[MAX_EXTN_LEN];
    int secret_file_size;
} DecodeInfo;

OperationType check_operation_type(char *argv[]);
Status do_encoding(EncodeInfo *encInfo);
Status do_decoding(DecodeInfo *decInfo);

#endif
