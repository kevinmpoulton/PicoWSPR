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

int dds_init() 
{
    // Set all output pins to output and low
    for (int i = 0; i < sizeof(gpio_out_pins)/sizeof(gpio_out_pins[0]); i++) {
        gpio_init(gpio_out_pins[i]);
        gpio_set_dir(gpio_out_pins[i], GPIO_OUT);
        gpio_put(gpio_out_pins[i], false);
    }    
    
    // Set all input pins to input
    for (int i = 0; i < sizeof(gpio_in_pins)/sizeof(gpio_in_pins[0]); i++) {
        gpio_init(gpio_in_pins[i]);
        gpio_set_dir(gpio_in_pins[i], GPIO_IN);
        gpio_pull_up(gpio_in_pins[i]);
    }    
    
    gpio_put(GPIO_PIN_DDS_RESET, true); // Take DDS out of reset   
    gpio_put(GPIO_PIN_DDS_RESET, false); // Take DDS out of reset     
    
    //Put into serial mode
    gpio_put(GPIO_PIN_DDS_W_CLK, true); 
    gpio_put(GPIO_PIN_DDS_W_CLK, false); 

     
    gpio_put(GPIO_PIN_DDS_FQ_UD, true); 
    gpio_put(GPIO_PIN_DDS_FQ_UD, false); 

    printf("DDS init complete.\n");

    return 0;

}

int dds_reset() {
    gpio_put(GPIO_PIN_DDS_RESET, true); // Take DDS out of reset   
    gpio_put(GPIO_PIN_DDS_RESET, false); // Take DDS out of reset   
}

int dds_tune(double frequency) 
{
    long tuning_word = (long)((frequency * pow(2,32)) / DDS_CLOCK_FREQUENCY);

    for(int i =0; i<32; i++) {
        gpio_put(GPIO_PIN_DDS_DATA, (tuning_word >> i) & 0x1);
        gpio_put(GPIO_PIN_DDS_W_CLK, true);
        gpio_put(GPIO_PIN_DDS_W_CLK, false);
    }
    
    for(int i =0; i<8; i++) {
        gpio_put(GPIO_PIN_DDS_DATA, false);
        gpio_put(GPIO_PIN_DDS_W_CLK, true);
        gpio_put(GPIO_PIN_DDS_W_CLK, false);
    }

    gpio_put(GPIO_PIN_DDS_FQ_UD, true);
    gpio_put(GPIO_PIN_DDS_FQ_UD, false);
    
    printf("Latched new frequency %.2f Hz.\n", frequency);
    return 0;
}

/*
int main()
{             
    stdio_init_all();
    sleep_ms(3000);

    dds_init();

    bool led_on = false;
    bool button = true;

    double frequency = 7100000.00;
    dds_tune(frequency);
    
    while(true) {
        bool current_button = gpio_get(GPIO_PIN_BUTTON);
        if(!current_button) {
            button = current_button;
            led_on = !led_on;
            gpio_put(GPIO_PIN_LED, led_on);
            frequency = frequency + 100;
            dds_tune(frequency);    
            sleep_ms(1000);
        }
    }

   
}
    */
