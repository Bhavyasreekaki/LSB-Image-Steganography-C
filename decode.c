#include <stdio.h>
#include <string.h>
#include "stego.h"

static char decode_byte_from_lsb(const char *image_buffer)
{
    char data = 0;
    for (int i = 0; i < 8; i++)
    {
        data = (data << 1) | (image_buffer[i] & 0x01);
    }
    return data;
}

static int decode_int_from_lsb(const char *image_buffer)
{
    int data = 0;
    for (int i = 0; i < 32; i++)
    {
        data = (data << 1) | (image_buffer[i] & 0x01);
    }
    return data;
}

static Status decode_data_from_image(char *data, int size, FILE *fptr_stego)
{
    char image_buffer[8];
    for (int i = 0; i < size; i++)
    {
        if (fread(image_buffer, 1, 8, fptr_stego) != 8)
            return STATUS_FAILURE;
        data[i] = decode_byte_from_lsb(image_buffer);
    }
    return STATUS_SUCCESS;
}

static Status decode_size_from_image(int *size, FILE *fptr_stego)
{
    char image_buffer[32];
    if (fread(image_buffer, 1, 32, fptr_stego) != 32)
        return STATUS_FAILURE;
    *size = decode_int_from_lsb(image_buffer);
    return STATUS_SUCCESS;
}

Status do_decoding(DecodeInfo *decInfo)
{
    decInfo->fptr_stego_image = fopen(decInfo->stego_image_fname, "rb");
    if (!decInfo->fptr_stego_image)
    {
        perror("File open error");
        return STATUS_FAILURE;
    }

    /* Skip 54-byte BMP header */
    fseek(decInfo->fptr_stego_image, BMP_HEADER_SIZE, SEEK_SET);

    char magic[MAGIC_STRING_LEN + 1] = {0};
    if (decode_data_from_image(magic, MAGIC_STRING_LEN, decInfo->fptr_stego_image) != STATUS_SUCCESS ||
        strcmp(magic, MAGIC_STRING) != 0)
    {
        fprintf(stderr, "Error: Magic string mismatch. No hidden data found.\n");
        fclose(decInfo->fptr_stego_image);
        return STATUS_FAILURE;
    }

    decode_size_from_image(&decInfo->extn_size, decInfo->fptr_stego_image);
    if (decInfo->extn_size <= 0 || decInfo->extn_size >= MAX_EXTN_LEN)
    {
        fclose(decInfo->fptr_stego_image);
        return STATUS_FAILURE;
    }

    memset(decInfo->extn, 0, sizeof(decInfo->extn));
    decode_data_from_image(decInfo->extn, decInfo->extn_size, decInfo->fptr_stego_image);
    strncat(decInfo->output_fname, decInfo->extn, sizeof(decInfo->output_fname) - strlen(decInfo->output_fname) - 1);

    decInfo->fptr_output = fopen(decInfo->output_fname, "wb");
    if (!decInfo->fptr_output)
    {
        perror("Output file error");
        fclose(decInfo->fptr_stego_image);
        return STATUS_FAILURE;
    }

    decode_size_from_image(&decInfo->secret_file_size, decInfo->fptr_stego_image);

    char ch;
    for (int i = 0; i < decInfo->secret_file_size; i++)
    {
        decode_data_from_image(&ch, 1, decInfo->fptr_stego_image);
        fputc(ch, decInfo->fptr_output);
    }

    fclose(decInfo->fptr_output);
    fclose(decInfo->fptr_stego_image);
    return STATUS_SUCCESS;
}
