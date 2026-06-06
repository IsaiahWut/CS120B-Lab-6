/*        Your Name & E-mail: Isaiah Alcayde ialca006@ucr.edu

*          Discussion Section: 022

 *         Assignment: Lab 6  Exercise 3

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

//TODO: declare variables for cross-task communication here
volatile unsigned char joystick_direction = 0; // 0 idle, 1 left, 2 right, 3 up, 4 down
volatile unsigned char joystick_button = 0;  // 0 = not pressed, 1 = pressed
volatile int steps = 0;  // keep track of the num of steps for the stepper motor limit


#define NUM_TASKS 3
int LEFT_LIMIT = -2048;
int RIGHT_LIMIT = 1024;

// Task struct for concurrent synchSMs implmentations
typedef struct _task{
	signed 	 char state; 		//Task's current state
	unsigned long period; 		//Task period
	unsigned long elapsedTime; 	//Time elapsed since last task tick
	int (*TickFct)(int); 		//Task tick function
} task;


//TODO: Define Periods for each task
const unsigned long LCD_PERIOD = 100;
const unsigned long JOYSTICK_PERIOD = 100;
const unsigned long STEPPER_PERIOD = 1;
const unsigned long GCD_PERIOD = 1;

task tasks[NUM_TASKS]; // declared task array with 5 tasks (2 in exercise 1)


enum LCD_States{LCDStart, LCD_Display};
int TickFct_LCD(int state);

enum Joystick_States{JoystickStart, Joystick_Read};
int TickFct_Joystick(int state);

enum Stepper_states{StepperStart, Stepper_Move};
int TickFct_Stepper(int state);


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
            state = LCD_Display;
            break;
        case LCD_Display:
            state = LCD_Display;
            break;
        default:
            state = LCDStart;
            break;
    }
    switch(state){ // state actions
        case LCDStart:
            break;
        case LCD_Display:
            lcd_clear(); // clear output just in case data already there
            if(joystick_direction == 1){ // if joystick pushed to the left, display "<- Left" on left side of LCD
                lcd_goto_xy(0,0);
                lcd_write_str("<-Left");
            }
            else if(joystick_direction == 2){ // right
                lcd_goto_xy(0,9);
                lcd_write_str("Right->");
            }
            else{ // if up, down, or middle
                lcd_goto_xy(0,6);
                lcd_write_str("Idle");
            }
            
            if((steps >= RIGHT_LIMIT && joystick_direction == 2) || (steps <= LEFT_LIMIT && joystick_direction == 1)){
                lcd_goto_xy(1,4);
                lcd_write_str("Halted!");
            }
            else if(joystick_button == 1){ // if joystick pressed, "pressed" appears
                lcd_goto_xy(1,5);
                lcd_write_str("Reset");
            }
            break;
        default:
            break;
    }
    return state;
}

int TickFct_Joystick(int state){
    static unsigned char i;
    switch(state){ // transitions
        case JoystickStart:
            state = Joystick_Read;
            break;
        case Joystick_Read:
            state = Joystick_Read;
            break;
        
        default:
            state = JoystickStart;
            break;
    }
    switch(state){ // state actions
        case JoystickStart:
            break;
        case Joystick_Read:{
            unsigned int vry = ADC_read(1); // left and right -------- might need to change
            unsigned int vrx = ADC_read(0); // up and down
            if((PINC >> 2) & 0x01){ // checking if joystick button is pressed
                joystick_button = 0;
            }
            else{
                joystick_button = 1;
                steps = 0;  // reset steps if button is pressed
            }
            if(vry < 300){
                joystick_direction = 1; // left
            }
            else if(vry > 700){
                joystick_direction = 2; // right
            }
            else if(vrx < 300){
                joystick_direction = 3; // up
            }
            else if(vrx > 700){
                joystick_direction = 4; // down
            }
            else{
                joystick_direction = 0; // idle
            }
            break;
        }
        default:
            break;
    }
    return state;
}

int TickFct_Stepper(int state){
    static signed char i = 0;  // controls the magnets on each tick of the motor. 8 ticks is 1 full rotation, move the stepper motor a different angle every i
    switch(state){ // transitions
        case StepperStart:
            state = Stepper_Move;
            break;
        case Stepper_Move:
            state = Stepper_Move;
            break;
        default:
            state = StepperStart;
            break;
    }
    switch(state){ // state actions
        case StepperStart:
            break;
        case Stepper_Move:
            if(joystick_direction == 1 && steps > LEFT_LIMIT){ // CCW, if steps is greater than the left limit, keep going, if it is at the limit, we must not move
                i--;
                steps--;
                if(i < 0){
                    i = 7;  // reset if i goes to negative
                }
            }
            else if(joystick_direction == 2 && steps < RIGHT_LIMIT){ // CW, limit for right side
                i++; // move motor in each step in CW motion
                steps++;
                if(i > 7){
                    i = 0;
                }
            }
            else{
                PORTB = (PORTB & 0x03);
                break;
            }

            if(joystick_direction != 1 && joystick_direction != 2){ // joy stick not moving left or right, clear the motor bits in PORTB, reset
                PORTB = (PORTB & 0x03);
                break;
            }
            
            // each angle for the motor
            // motor connected to ports 13, 12, 11, 10| IN4, IN3, IN2, IN1
            if(i == 0){
                PORTB = (PORTB & 0x3) | 0b00000100; 
                break;
            }
            if(i == 1){
                PORTB = (PORTB & 0x3) | 0b00001100;
                break;
            }
            if(i == 2){
                PORTB = (PORTB & 0x3) | 0b00001000;
                break;
            }
            if(i == 3){
                PORTB = (PORTB & 0x3) | 0b00011000;
                break;
            }
            if(i == 4){
                PORTB = (PORTB & 0x3) | 0b00010000;
                break;
            }
            if(i == 5){
                PORTB = (PORTB & 0x3) | 0b00110000;
                break;
            }
            if(i == 6){
                PORTB = (PORTB & 0x3) | 0b00100000;
                break;
            }
            if(i == 7){
                PORTB = (PORTB & 0x3) | 0b00100100;
                break;
            }
            break;
        default:
            break;
    }
    return state;
}


int main(void) {
    DDRC  = 0x00;           // A0, A1, A2 all inputs
    PORTC = 0b00000100;     // pull-up on PC2 (SW button) A0 is Vrx, A1 is Vry, A2 is the joystick button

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

    tasks[1].period      = JOYSTICK_PERIOD;
    tasks[1].state       = JoystickStart;
    tasks[1].elapsedTime = JOYSTICK_PERIOD;
    tasks[1].TickFct     = &TickFct_Joystick;

    tasks[2].period      = STEPPER_PERIOD;
    tasks[2].state       = StepperStart;
    tasks[2].elapsedTime = STEPPER_PERIOD;
    tasks[2].TickFct     = &TickFct_Stepper;

    TimerSet(GCD_PERIOD);
    TimerOn();

    while (1) {}
    return 0;
}

