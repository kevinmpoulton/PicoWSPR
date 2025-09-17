## PicoWSPR

### Introduction

PicoWSPR is a quick hardware and software project I put together to generate and transmit WSPR symbols using a Raspberry Pi Pico microcontroller, a generic ad9850 dds module, and an amplifier/low pass filter module reused from this project (https://wiki.oarc.uk/waoarc25:kit-build-guide?s[]=wspr). The intent was to let me learn more about WSPR. 

## Hardware

The hardware is pretty simple. A Raspberry Pi Pico (I used a version 1, but any version should work) is connected to the serial interface of a generic ad9850 dds module which is used to create the FSK carrier wave that forms the basis of the transmitted signal. This is then pushed thorugh the amplifier/low pass filter to amplify the signal. Further Pico pins are connected to the LED and button on the amplifier/low pass filter module. 

All is relatively easy. The only adjustment needed was that on the woarc25 module, the variable resistor that correctly biases the output transistor had to be turned right to the maximum to allow the 1v peak to peak output from the dds module to correctly switch the transistor. 

## Software 

The code for the Pico is written in C and can be installed on the board using the normal methods (I used VS Code with the dedicated Raspberry Pi Pico Extension installed). Important for me was to create the WSPR symbols from scratch so I reverse engineered the generation process from the description given at https://swharden.com/software/FSKview/wspr/ which itself replicates Andy Tolbot (G4JNT)'s document  https://swharden.com/software/FSKview/wspr/wspr_coding_process.pdf. 

The users callsign, locator and power level, as well as the operating frequency, are coded into main.c as variables and can be adjusted as needed before compilation and upload to the board. 

## Running the unit

When plugged into an antenna and power source, it will wait for the button to be pressed on the WOARC board. This should be done at exactly 1 second past an even minute (based on a trusted time source such as time.is). The unit will then run on a two minute cycle continuously transmitting. 
