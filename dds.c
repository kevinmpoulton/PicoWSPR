/* This file contains all the code needed to run the ad9850 module */


#include <stdio.h>
#include "pico/stdlib.h"
#include "math.h"

#define GPIO_PIN_DDS_W_CLK 18
#define GPIO_PIN_DDS_RESET 19
#define GPIO_PIN_DDS_DATA 20
#define GPIO_PIN_DDS_FQ_UD 21
#define GPIO_PIN_LED 17
#define GPIO_PIN_BUTTON 16

const double DDS_CLOCK_FREQUENCY = 125000000.0;


int gpio_out_pins[] = {PICO_DEFAULT_LED_PIN, GPIO_PIN_DDS_W_CLK, GPIO_PIN_DDS_RESET, GPIO_PIN_DDS_DATA, GPIO_PIN_DDS_FQ_UD, GPIO_PIN_LED};
int gpio_in_pins[] = {GPIO_PIN_BUTTON};

int dds_reset() {
    /* Reset the DDS module, turning off the output  */

    gpio_put(GPIO_PIN_DDS_RESET, true); 
    gpio_put(GPIO_PIN_DDS_RESET, false);
}

int dds_init() 
{
    /* Sets all output pins appropriately, resets the DDS module, and configures it for serial  */

    /* Set all output pins to output direction and off */
    for (int i = 0; i < sizeof(gpio_out_pins)/sizeof(gpio_out_pins[0]); i++) {
        gpio_init(gpio_out_pins[i]);
        gpio_set_dir(gpio_out_pins[i], GPIO_OUT);
        gpio_put(gpio_out_pins[i], false);
    }    
    
    /* Set all input pins to input direction */
    for (int i = 0; i < sizeof(gpio_in_pins)/sizeof(gpio_in_pins[0]); i++) {
        gpio_init(gpio_in_pins[i]);
        gpio_set_dir(gpio_in_pins[i], GPIO_IN);
        gpio_pull_up(gpio_in_pins[i]);
    }    
    
    /* Reset the DDS by toggling the reset */
    dds_reset(); 
    
    /* Put into serial mode. On the ad9850 DDS module I am using the relevant pins of the parallel side
       are strapped up high so this works, if this isn't in place it won't work and your module will 
       stay stuck in parallel mode */
    gpio_put(GPIO_PIN_DDS_W_CLK, true); 
    gpio_put(GPIO_PIN_DDS_W_CLK, false);      
    gpio_put(GPIO_PIN_DDS_FQ_UD, true); 
    gpio_put(GPIO_PIN_DDS_FQ_UD, false); 

    printf("DDS init complete.\n");

    return 0;

}


int dds_tune(double frequency) 
{
    /* Tune the DDS to a particular frequency  */

    /* Calculate the tuning word */
    long tuning_word = (long)((frequency * pow(2,32)) / DDS_CLOCK_FREQUENCY);
    
    /* Send it to the DDS device - first data bits.... */
    for(int i =0; i<32; i++) {
        gpio_put(GPIO_PIN_DDS_DATA, (tuning_word >> i) & 0x1);
        gpio_put(GPIO_PIN_DDS_W_CLK, true);
        gpio_put(GPIO_PIN_DDS_W_CLK, false);
    }
    
    /* ... then control bits (all 0) */
    for(int i =0; i<8; i++) {
        gpio_put(GPIO_PIN_DDS_DATA, false);
        gpio_put(GPIO_PIN_DDS_W_CLK, true);
        gpio_put(GPIO_PIN_DDS_W_CLK, false);
    }

    /* ... and finally latch it */
    gpio_put(GPIO_PIN_DDS_FQ_UD, true);
    gpio_put(GPIO_PIN_DDS_FQ_UD, false);
    
    printf("Latched new frequency %.2f Hz.\n", frequency);
    return 0;
}
