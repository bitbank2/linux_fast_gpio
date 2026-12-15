//
// linux_fast_gpio
// Written by Larry Bank (bitbank@pobox.com)
// Project started 8/25/2026
//
// SPDX-FileCopyrightText: 2026 BitBank Software, Inc.
// SPDX-License-Identifier: Apache-2.0
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//     http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.
//
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <fcntl.h>
#include <sys/sysinfo.h>
#include <sys/ioctl.h>
#include <sys/mman.h>

volatile uint8_t *pGPIOBase;
static int mem_fd;
// Qualcomm MSM8916 (Snapdragon 410) GPIO register base addresse
const uint32_t u32Base = 0x01000000;
#define GPIO_BLOCK_SIZE 0x200100

typedef struct tag_gpio_reg
{
uint32_t GPIO_CONFIG;       //0x0000 configuration register
uint32_t GPIO_IN_OUT;       //0x0004 direction
} PORT_REG;
#define GPIO_OUT_SET_OFF 0x200040
#define GPIO_OUT_CLR_OFF 0x200020
#define GPIO_OUT_OE_OFF  0x2000c0
/* GPIO TLMM: Direction */
#define INPUT 0
#define OUTPUT 1

/* GPIO TLMM: Pullup/Pulldown */
#define GPIO_NO_PULL    0
#define GPIO_PULL_DOWN  1
#define GPIO_KEEPER     2
#define GPIO_PULL_UP    3

/* GPIO TLMM: Drive Strength */
#define GPIO_2MA        0
#define GPIO_4MA        1
#define GPIO_6MA        2
#define GPIO_8MA        3
#define GPIO_10MA       4
#define GPIO_12MA       5
#define GPIO_14MA       6
#define GPIO_16MA       7

/* GPIO TLMM: Status */
#define GPIO_ENABLE     0
#define GPIO_DISABLE    1

/* GPIO_IN_OUT register shifts. */
#define GPIO_IN         0
#define GPIO_OUT        1


//
// Prepare direct GPIO port access by mapping
// the hardware address into user space
//
void initGPIO(void)
{
void *gpio_map;

    if ((mem_fd = open("/dev/mem", O_RDWR | O_SYNC)) < 0) {
        perror("Failed to open /dev/mem, try running as root");
        exit(EXIT_FAILURE);
    }
    gpio_map = mmap(NULL, GPIO_BLOCK_SIZE, PROT_READ | PROT_WRITE, MAP_SHARED, mem_fd, u32Bases[iChip]);
    close(mem_fd);
    if (gpio_map == MAP_FAILED) {
        perror("mmap error");
        exit(EXIT_FAILURE);
    }
    pGPIOBase = gpio_map;
} /* initGPIO() */
//
// Sets the pin mode to input or output
//
void pinMode(uint8_t pin, int mode) {
volatile PORT_REG *port;
uint32_t val = 0;
uint32_t pull, func, drvstr, enable, dir;

    if (pin > 122) return; // invalid
    port = (PORT_REG *)&pGPIOBase[pin * 0x1000];
    func = 0; // generic GPIO
    if (mode == OUTPUT) {
        pull = GPIO_NO_PULL;
        drvstr = GPIO_4MA;
        enable = GPIO_ENABLE;
        dir = GPIO_OUT;
    } else if (mode == INPUT) {
        pull = GPIO_NO_PULL;
        drvstr = GPIO_10MA;
        enable = GPIO_ENABLE;
        dir = GPIO_IN;
    } else if (mode == INPUT_PULLUP) {
        pull = GPIO_PULL_UP;
        drvstr = GPIO_10MA;
        enable = GPIO_ENABLE;
        dir = GPIO_IN;
    }
    val = pull;
    val |= (func << 2);
    val |= (drvstr << 6);
    val |= (enable << 9);
    port->GPIO_CONFIG = val;
} /* pinMode() */
//
// Set a GPIO output pin to the given state
//
void digitalWrite(uint8_t pin, uint8_t data) {
volatile PORT_REG *port;

    port = (PORT_REG *)pPorts[pin>>5];
    pin &= 31;
    if(data) {
        port->SWPORTA_DR |= (1 << pin);
    } else {
        port->SWPORTA_DR &= ~(1 << pin);
    }
} /* digitalWrite() */
//
// Read the current value from a GPIO pin
//
uint8_t digitalRead(uint8_t pin)
{
volatile PORT_REG *port;
uint8_t data;

    port = (PORT_REG *)pPorts[pin>>5];
    pin &= 31;
    data = (port->SWPORTA_DR >> pin) & 1;
    return data;
} /* digitalRead() */

int main(int argc, char *argv[])
{
const uint8_t pin = 131; // pin 12 on the 40-pin header of the Rock Pi 4B+

	initGPIO();
	pinMode(pin, OUTPUT);
	for(int i=0; i<10; i++) {
		digitalWrite(pin, 0);
		sleep(1);
		digitalWrite(pin, 1);
		sleep(1);
	}
	return 0;
} /* main() */
