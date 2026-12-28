#include <stdio.h>
#include <string.h>
#include "stego.h"

static uint32_t get_image_size_for_bmp(FILE *fptr_image)
{
    uint32_t width, height;
    fseek(fptr_image, 18, SEEK_SET);
    fread(&width, sizeof(uint32_t), 1, fptr_image);
    fread(&height, sizeof(uint32_t), 1, fptr_image);
    rewind(fptr_image);
    return width * height * 3;
}

static long get_file_size(FILE *fptr)
{
    fseek(fptr, 0, SEEK_END);
    long size = ftell(fptr);
    rewind(fptr);
    return size;
}

static void encode_byte_to_lsb(char data, char *image_buffer)
{
    for (int i = 0; i < 8; i++)
    {
        unsigned char bit = (data >> (7 - i)) & 0x01;
        image_buffer[i] = (image_buffer[i] & 0xFE) | bit;
    }
}

static void encode_int_to_lsb(int data, char *image_buffer)
{
    for (int i = 0; i < 32; i++)
    {
        unsigned char bit = (data >> (31 - i)) & 0x01;
        image_buffer[i] = (image_buffer[i] & 0xFE) | bit;
    }
}

static Status encode_data_to_image(const char *data, int size, FILE *fptr_src, FILE *fptr_stego)
{
    char image_buffer[8];
    for (int i = 0; i < size; i++)
    {
        if (fread(image_buffer, 1, 8, fptr_src) != 8)
            return STATUS_FAILURE;
        encode_byte_to_lsb(data[i], image_buffer);
        fwrite(image_buffer, 1, 8, fptr_stego);
    }
    return STATUS_SUCCESS;
}

static Status encode_size_to_image(int size, FILE *fptr_src, FILE *fptr_stego)
{
    char image_buffer[32];
    if (fread(image_buffer, 1, 32, fptr_src) != 32)
        return STATUS_FAILURE;
    encode_int_to_lsb(size, image_buffer);
    fwrite(image_buffer, 1, 32, fptr_stego);
    return STATUS_SUCCESS;
}

Status do_encoding(EncodeInfo *encInfo)
{
    encInfo->fptr_src_image = fopen(encInfo->src_image_fname, "rb");
    encInfo->fptr_secret = fopen(encInfo->secret_fname, "rb");
    encInfo->fptr_stego_image = fopen(encInfo->stego_image_fname, "wb");

    if (!encInfo->fptr_src_image || !encInfo->fptr_secret || !encInfo->fptr_stego_image)
    {
        perror("File open error");
        return STATUS_FAILURE;
    }

    char *dot = strrchr(encInfo->secret_fname, '.');
    strncpy(encInfo->secret_extn, dot ? dot : ".txt", MAX_EXTN_LEN - 1);
    encInfo->secret_extn[MAX_EXTN_LEN - 1] = '\0';

    uint32_t image_capacity = get_image_size_for_bmp(encInfo->fptr_src_image);
    encInfo->secret_file_size = get_file_size(encInfo->fptr_secret);
    int extn_len = (int)strlen(encInfo->secret_extn);

    uint32_t required_bytes = (MAGIC_STRING_LEN + 4 + extn_len + 4 + encInfo->secret_file_size) * 8;
    if (image_capacity < required_bytes)
    {
        fprintf(stderr, "Error: Source BMP image does not have enough capacity.\n");
        return STATUS_FAILURE;
    }

    /* Copy 54-byte BMP header intact */
    char header[BMP_HEADER_SIZE];
    fread(header, 1, BMP_HEADER_SIZE, encInfo->fptr_src_image);
    fwrite(header, 1, BMP_HEADER_SIZE, encInfo->fptr_stego_image);

    /* Encode magic string, extension size, extension, secret size, and payload */
    encode_data_to_image(MAGIC_STRING, MAGIC_STRING_LEN, encInfo->fptr_src_image, encInfo->fptr_stego_image);
    encode_size_to_image(extn_len, encInfo->fptr_src_image, encInfo->fptr_stego_image);
    encode_data_to_image(encInfo->secret_extn, extn_len, encInfo->fptr_src_image, encInfo->fptr_stego_image);
    encode_size_to_image((int)encInfo->secret_file_size, encInfo->fptr_src_image, encInfo->fptr_stego_image);

    int ch;
    char c;
    while ((ch = fgetc(encInfo->fptr_secret)) != EOF)
    {
        c = (char)ch;
        encode_data_to_image(&c, 1, encInfo->fptr_src_image, encInfo->fptr_stego_image);
    }

    /* Copy remaining pixel bytes unmodified */
    while ((ch = fgetc(encInfo->fptr_src_image)) != EOF)
    {
        fputc(ch, encInfo->fptr_stego_image);
    }

    fclose(encInfo->fptr_src_image);
    fclose(encInfo->fptr_secret);
    fclose(encInfo->fptr_stego_image);
    return STATUS_SUCCESS;
}
