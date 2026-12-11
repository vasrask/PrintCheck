#include <stdio.h>
#include "printcheck/error_codes.h"

void print_error_message(int error_code)
{
    if (error_code == INVALID_FILE_EXTENSION){
        printf("Invalid input file format. Use .stl\n");
    } else if (error_code == FILE_ACCESS_ERROR){
        printf("Could not open input file.\n");
    } else if (error_code == MEMORY_ALLOCATION_ERROR) {
        printf("Memory allocation failed.\n");
    } else if (error_code == FILE_CREATION_ERROR) {
        printf("Could not create report file.\n");
    } else if (error_code == CONVERSION_ERROR) {
        printf("Conversion failed.\n");
    } else if (error_code == UNKNOWN_ERROR) {
        printf("An unknown error has occured.\n");
    }
} /* print_error_message */

