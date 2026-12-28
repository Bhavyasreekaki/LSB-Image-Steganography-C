#include <stdio.h>
#include <string.h>
#include "stego.h"

OperationType check_operation_type(char *argv[])
{
    if (strcmp(argv[1], "-e") == 0)
        return OP_ENCODE;
    if (strcmp(argv[1], "-d") == 0)
        return OP_DECODE;
    return OP_UNSUPPORTED;
}

int main(int argc, char *argv[])
{
    if (argc < 3)
    {
        printf("Usage:\n");
        printf("  Encode: %s -e <source.bmp> <secret.txt> [stego.bmp]\n", argv[0]);
        printf("  Decode: %s -d <stego.bmp> [output_base_name]\n", argv[0]);
        return 1;
    }

    OperationType op = check_operation_type(argv);

    if (op == OP_ENCODE && argc >= 4)
    {
        EncodeInfo encInfo = {0};
        encInfo.src_image_fname = argv[2];
        encInfo.secret_fname = argv[3];
        encInfo.stego_image_fname = (argc >= 5) ? argv[4] : "stego.bmp";

        if (do_encoding(&encInfo) == STATUS_SUCCESS)
            printf("Encoding completed successfully -> %s\n", encInfo.stego_image_fname);
        else
            return 1;
    }
    else if (op == OP_DECODE)
    {
        DecodeInfo decInfo = {0};
        decInfo.stego_image_fname = argv[2];
        strncpy(decInfo.output_fname, (argc >= 4) ? argv[3] : "decoded_secret", sizeof(decInfo.output_fname) - 1);

        if (do_decoding(&decInfo) == STATUS_SUCCESS)
            printf("Decoding completed successfully -> %s\n", decInfo.output_fname);
        else
            return 1;
    }
    else
    {
        fprintf(stderr, "Invalid arguments.\n");
        return 1;
    }

    return 0;
}
