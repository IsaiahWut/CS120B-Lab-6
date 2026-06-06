/*        Your Name & E-mail: Isaiah Alcayde ialca006@ucr.edu

*          Discussion Section: 022

 *         Assignment: Lab 6  Exercise 1

 *         Exercise Description:

 *        

 *         I acknowledge all content contained herein, excluding template or example code, is my own original work.

 *

 *         Demo Link: 
}

 */
#include <avr/interrupt.h>
#include <avr/io.h>

#include "timerISR.h"
#include "periph_lab7_sp2025-1.h"
#include "LCD-1-1.h"
#include "helper.h"
#include "serialATmega-4.h"

int phases[8] = {0b0001, 0b0011, 0b0010, 0b0110, 0b0100, 0b1100, 0b1000, 0b1001}; //8 phases of the stepper motor step
//TODO: declare variables for cross-task communication here


//TODO: copy-paste the ADC functions you've implemented in previous lab here

//TODO: declare the total number of tasks here
#define NUM_TASKS 1


// Task struct for concurrent synchSMs implmentations
typedef struct _task{
	signed 	 char state; 		//Task's current state
	unsigned long period; 		//Task period
	unsigned long elapsedTime; 	//Time elapsed since last task tick
	int (*TickFct)(int); 		//Task tick function
} task;


//TODO: Define Periods for each task
const unsigned long LCD_PERIOD = 500;
// const unsigned long /*Task 2*/
// const unsigned long /*etc*/
const unsigned long GCD_PERIOD = 500;

task tasks[NUM_TASKS]; // declared task array with 5 tasks (2 in exercise 1)

//TODO: Define, for each task:
// (1) enums and
// (2) tick functions

// Example below
//enum ABC_States {ABC_INIT, ABC_DO_STH};
//int TickFct_ABC(int state);

enum LCD_States{LCDStart, LCD_TOP_LEFT_CORNER, LCD_BOTTOM_RIGHT_CORNER, LCD_BOTTOM_LEFT_CORNER, LCD_TOP_RIGHT_CORNER};
int TickFct_LCD(int state);


void TimerISR() {
    
	for ( unsigned int i = 0; i < NUM_TASKS; i++ ) {                   // Iterate through each task in the task array
		if ( tasks[i].elapsedTime == tasks[i].period ) {           // Check if the task is ready to tick
			tasks[i].state = tasks[i].TickFct(tasks[i].state); // Tick and set the next state for this task
			tasks[i].elapsedTime = 0;                          // Reset the elapsed time for the next tick
		}
		tasks[i].elapsedTime += GCD_PERIOD;                        // Increment the elapsed time by GCD_PERIOD
	}
}

int TickFct_LCD(int state){
    static unsigned char i;
    switch(state){ // transitions
        case LCDStart:
            state = LCD_TOP_LEFT_CORNER;
            i = 0;
            break;
        case LCD_TOP_LEFT_CORNER:
            i++;
            if(i >= 2){
                state = LCD_BOTTOM_RIGHT_CORNER;
                i = 0;
            }
            break;
        case LCD_BOTTOM_RIGHT_CORNER:
            i++;
            if(i >= 2){
                state = LCD_BOTTOM_LEFT_CORNER;
                i = 0;
            }
            break;
        case LCD_BOTTOM_LEFT_CORNER:
            i++;
            if(i >= 2){
                state = LCD_TOP_RIGHT_CORNER;
                i = 0;
            }
            break;
        case LCD_TOP_RIGHT_CORNER:
            i++;
            if(i >= 2){
                state = LCD_TOP_LEFT_CORNER;
                i = 0;
            }
            break;
        default:
            state = LCDStart;
            break;
    }
    switch(state){ // state actions
        case LCD_TOP_LEFT_CORNER:
            lcd_clear();
            lcd_goto_xy(0,0);
            lcd_write_str("67");
            break;
        case LCD_BOTTOM_RIGHT_CORNER:
            lcd_clear();
            lcd_goto_xy(1,6);
            lcd_write_str("Shoutout");
            break;
        case LCD_BOTTOM_LEFT_CORNER:
            lcd_clear();
            lcd_goto_xy(1,0);
            lcd_write_str("Zay");
            break;
        case LCD_TOP_RIGHT_CORNER:
            lcd_clear();
            lcd_goto_xy(0,2);
            lcd_write_str("I Love CS/120B");
            break;
        default:
            break;
    }
    return state;
}


int main(void) {
    DDRC  = 0x00;           // A0, A1, A2 all inputs
    PORTC = 0b00000100;     // pull-up on PC2 (SW button)

    DDRB  = 0b00111111;     // PB0-PB5 outputs (RS, EN, stepper IN1-IN4)
    PORTB = 0x00;

    DDRD  = 0b11111100;     // PD2-PD7 outputs (RS, EN, D4-D7 for LCD)
    PORTD = 0x00;

    ADC_init();
    lcd_init();

    tasks[0].period      = LCD_PERIOD;
    tasks[0].state       = LCDStart;
    tasks[0].elapsedTime = LCD_PERIOD;
    tasks[0].TickFct     = &TickFct_LCD;

    TimerSet(GCD_PERIOD);
    TimerOn();

    while (1) {}
    return 0;
}

