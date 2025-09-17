/* This is the code needed to generate the WSPR symbols (sequence of data) for transmission
   it was reverse engineered from the description given at https://swharden.com/software/FSKview/wspr/ 
   which itself depends on Andy Tolbot (G4JNT)'s document  https://swharden.com/software/FSKview/wspr/wspr_coding_process.pdf */

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>

char* process_string(char* source_string,  int target_length) {
    /* Takes a string (specifically a callsign or locator) checks it for illegal characters
       and if necessary pads it out to the appropriate legnth */

    
    int source_string_l = strlen(source_string);
    
    /* If the string is longer than the target length return error. */
    if(source_string_l > target_length) {
        return 0;
    }
    
    /* Check string for illegal characters and return error if so. */
    for(int i = 0; i < source_string_l; ++i) {                     
        if(!((source_string[i] >= 48 && source_string[i] <= 57) || (source_string[i] >= 65 && source_string[i] <= 90) || (source_string[i] >= 97 && source_string[i] <= 122))) {
            return 0;
        }
    }

    /* Pad with spaces if less than target length, first one at the  front then rest in the back */
    char * output_string = malloc(sizeof(char) * (target_length + 1));
    strcpy(output_string, source_string);
    if(source_string_l < target_length) {
        strcpy((output_string + 1), source_string);
        output_string[0] = ' ';

        for(int i = source_string_l + 1; i < target_length; ++i) {
            output_string[i] = ' ';
        }
    } 

    /* Make the new string uppercase */
    for(int i = 0; i < strlen(output_string); ++i) {
        if(output_string[i] >= 97 && output_string[i] <= 122) {
            output_string[i] -= 32;
        }
    }

    return output_string;

}


int quantify_callsign_char(char character) {
    /* Converts a callsign character to the decimal representation needed for later processing */
    if(character == 32) {
        return 36;
    }

    if(character >= 48 && character <= 57) {
        return character - 48;
    }

    if(character >= 65 && character <= 90) {
        return character-55;
    }

    /* If we get here there is an illegal character present */
    return 0;

}
int quantify_locator_char(char character) {
    /* Converts a locator character to the decimal representation needed for later processing */

    if(character >= 65 && character <= 82) {
        return character-65;
    }

    if(character >= 48 && character <= 57) {
        return character - 48;
    }

    /* If we get here there is an illegal character present */
    return 0;
}


unsigned int bitwise_reverse(unsigned int num) {
    /* Part of the interleaving step requires us to bitwise reverse numbers 
        this code does this */
    unsigned int NO_OF_BITS = 8;
    unsigned int reverse_num = 0;
    int i;
    for (i = 0; i < NO_OF_BITS; i++) {
        if ((num & (1 << i)))
            reverse_num |= 1 << ((NO_OF_BITS - 1) - i);
    }
    return reverse_num;
}


int* wspr_generate_symbols(char* callsign, char* locator, int power) {
    /* Main function to generate the symbols */

    /* Prepare the callsign string, and pad to maximum of 6 */
    char* callsign_processed = process_string(callsign, 6);
    
    /* Calculate N, an integer coding of the call sign */
    int N = quantify_callsign_char(callsign_processed[0]);
    N = N * 36 + quantify_callsign_char(callsign_processed[1]);
    N = N * 10 + quantify_callsign_char(callsign_processed[2]);
    N = 27 * N + quantify_callsign_char(callsign_processed[3]) - 10;
    N = 27 * N + quantify_callsign_char(callsign_processed[4]) - 10;
    N = 27 * N + quantify_callsign_char(callsign_processed[5]) - 10;

    /* Prepare the locator string */
    char* locator_processed = process_string(locator, 4); 

    /* Calculate M, an integer coding of the locator */
    int M = (179 - 10 * quantify_locator_char(locator_processed[0]) - quantify_locator_char(locator_processed[2])) * 180 + 10 * quantify_locator_char(locator_processed[1]) + quantify_locator_char(locator_processed[3]);
   
    /* Encode the power */
    M = M * 128 + power + 64;
    
    
    /*  "The total source data has now been reduced to 50 bits of data: 28 for the callsign in N, and 15 for the locator 
        and 7 for the power in M. The two integers N and M are truncated and combined so the 50 bits sit end-to-end as
        callsign-locator-power. These are placed into an array of eleven 8-bit bytes c[0] to c[10], 
        so the first element c[0] contains the most significant 8 bits part of the callsign, c[1] the next 8 bits and so on.""*/

    int c[] = {0,0,0,0,0,0,0,0,0,0,0};
    
    c[0] = (N >> 20) & 255;
    c[1] = (N >> 12) & 255;
    c[2] = (N >> 4) & 255;
    c[3] = ((N >> 0) & 15) << 4;
    c[3] = c[3] + (M >> 18);
    c[4] = (M >> 10) & 255;
    c[5] = (M >> 2) & 255;
    c[6] = (M & 3) << 6;

    /* Now for convolutional encoding - scary and confusing */
    int output_stream[162] = {0};
    int registers[2] = {0};

    int z = 0;

    for(int i = 0; i < 11; ++i) {
        for (int j = 7; j >= 0; --j) {
            
            /* Generate the bit stream 
            Only  the first 81 bits are used of these values, which corresponds to z = 162 */
            if(i == 10 && j == 6) {
                break;
            }
            
            /* Get the relevant source bit from the c arrays */
            int bit = (c[i] >> j) & 1;
            
            /* Repeat process sequentially for Reg 0 and Reg 1 */
            for(int r = 0; r <= 1; ++r) {

                int register_result = 0;
                int single_bit_parity = 0;
                
                /* Shift the next source bit into the LSB of register, existing bits shift left  */
                registers[r] = (registers[r] << 1) | bit;

                /* AND it with the relevant constant  */
                register_result = registers[r] & (r==0 ? 0xF2D05351 : 0xE4613C47);

                /* Calculate the single bit parity of that result */
                for(int s = 0; s < 32 ; ++s) {
                    single_bit_parity = single_bit_parity ^ ((register_result >> s) & 1);
                }

                /* Append into to the output bitstream */
                output_stream[z] = single_bit_parity & 1;
                ++z;

            }
        }
    }
    
    /* Now do the interleaving of the bitstream */
    int a = 0;
    int p = 0;

    int destination[162] = {0};
    
    for(int i = 0; i<=255; ++i) {
        
        int j = bitwise_reverse(i);
        if(j < 162) {
            destination[j] = output_stream[p];
            ++p;
        }

        if(p == 162) {
            break;
        }
    }

    /* Now merge with sync vector - a fixed constant vector */
    int sync_vector[] = {
            1,1,0,0,0,0,0,0,1,0,0,0,1,1,1,0,0,0,1,0,0,1,0,1,1,1,1,0,0,0,0,0,0,0,1,0,0,1,0,1,0,0,
            0,0,0,0,1,0,1,1,0,0,1,1,0,1,0,0,0,1,1,0,1,0,0,0,0,1,1,0,1,0,1,0,1,0,1,0,0,1,0,0,1,0,
            1,1,0,0,0,1,1,0,1,0,1,0,0,0,1,0,0,0,0,0,1,0,0,1,0,0,1,1,1,0,1,1,0,0,1,1,0,1,0,0,0,1,
            1,1,0,0,0,0,0,1,0,1,0,0,1,1,0,0,0,0,0,0,0,1,1,0,1,0,1,1,0,0,0,1,1,0,0,0 };
    
    int *symbols = malloc(162 * sizeof(int));
    for(int n = 0; n < 162; ++n) {
        symbols[n] = sync_vector[n] + 2 * destination[n];
    }

    return symbols;
}


