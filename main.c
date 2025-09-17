#include <stdio.h>
#include "pico/stdlib.h"

#include "wspr.c"
#include "dds.c"

int main()
{
    stdio_init_all();

    /* A 3s delay just to allow the serial console to come up and start working */
    sleep_ms(3000);

    /* WSPR messaging - populate me! */
    char* CALLSIGN = "2e0ldn";
    char* LOCATOR = "io91";
    int POWER = 20;
    
    /* The base frequency for transmission */
    double base_frequency = 7040150;

    /* Generate the necessary symbols for transmission */
    printf("Generating symbols for %s @ %s using power %ddBm\n", CALLSIGN, LOCATOR, POWER);
    int* symbols = wspr_generate_symbols(CALLSIGN, LOCATOR, POWER);


    /* Print the symbols */
    for(int n=0; n<162; ++n) {
        int s = symbols[n];
        if(n % 20 == 0) {
            printf("\n");
        }
        printf("%d ",s);
    } 
    printf("\n\n");
    
    /* Configure the dds unit */
    dds_init();

    bool led_on = false;
    bool button = true;


    /* Calculate and store the frequency additions */
    double symbol_offset = 12000.0 / 8192.0;
    double symbol_offsets[4] = {symbol_offset * 0, symbol_offset * 1.0, symbol_offset * 2.0, symbol_offset * 3.0};
    
    /* Calculate and store the time per symbol */
    double time_per_symbol = 8192.0 / 12000.0; 

    /* Now wait for the button to be pressed, this should be done at 1 second past an even minute (e.g. 10:02:01)*/
    printf("Now waiting for button to be pressed...\n");
    while(gpio_get(GPIO_PIN_BUTTON)) {
        continue;
    }
    
    /* Button is pressed, let's start */
    printf("Button pressed, starting sending sequence...\n");
    
    /* We'll go round every 2 minutes */
    while(true) {
        printf("Start of symbol sending...\n");
        gpio_put(GPIO_PIN_LED, true);

        for(int n = 0; n < 162; ++n) {
            double frequency = base_frequency + symbol_offsets[symbols[n]];
            printf("%3d:   %.3fHz\n",n,frequency);
            dds_tune(frequency);
            sleep_ms(time_per_symbol * 1000);
        }
    
        printf("End of symbol sending...\n");
        gpio_put(GPIO_PIN_LED, false);
        dds_reset();
        
        /* Magic number to ensure the whole loop (send + pause) takes exactly 2 minutes */
        sleep_ms(9408);
    }


    


    printf("Finished.");
}
