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


int phases[8] = {0b0001, 0b0011, 0b0010, 0b0110, 0b0100, 0b1100, 0b1000, 0b1001}; //8 phases of the stepper motor step
//TODO: declare variables for cross-task communication here


//TODO: copy-paste the ADC functions you've implemented in previous lab here

//TODO: declare the total number of tasks here
#define NUM_TASKS /*number of task here*/


// Task struct for concurrent synchSMs implmentations
typedef struct _task{
	signed 	 char state; 		//Task's current state
	unsigned long period; 		//Task period
	unsigned long elapsedTime; 	//Time elapsed since last task tick
	int (*TickFct)(int); 		//Task tick function
} task;


//TODO: Define Periods for each task
// example: const unsined long ABC_PERIOD = 123;
const unsigned long /*Task 1*/
const unsigned long /*Task 2*/
const unsigned long /*etc*/
const unsigned long GCD_PERIOD = /* Calulate GCD of tasks */;

task tasks[NUM_TASKS]; // declared task array with 5 tasks (2 in exercise 1)

//TODO: Define, for each task:
// (1) enums and
// (2) tick functions

// Example below
//enum ABC_States {ABC_INIT, ABC_DO_STH};
//int TickFct_ABC(int state);

enum /*Task 1 state enums*/ {/*Task 1 states*/};
int /*Task 1 Tick functions*/(int state);


void TimerISR() {
    
	for ( unsigned int i = 0; i < NUM_TASKS; i++ ) {                   // Iterate through each task in the task array
		if ( tasks[i].elapsedTime == tasks[i].period ) {           // Check if the task is ready to tick
			tasks[i].state = tasks[i].TickFct(tasks[i].state); // Tick and set the next state for this task
			tasks[i].elapsedTime = 0;                          // Reset the elapsed time for the next tick
		}
		tasks[i].elapsedTime += GCD_PERIOD;                        // Increment the elapsed time by GCD_PERIOD
	}
}

//TODO: Implement your task functions here
// example given
// int TickFct_ABC(int state) {
//   static unsigned char some_static_local_variable
//
//   switch(state) {"""state transition implementation"""}
//
//   switch(state) {"""state action implementation"""}
//
//   return state
// }


int main(void) {
  //TODO: initialize all your inputs and ouputs
  DDRC    = ;
  PORTC   = ;

  DDRB     = ;
  PORTB    = ;

  DDRD   = ;
  PORTD  = ;
  

  ADC_init();   // initializes ADC

  //TODO: Initialize tasks here
  // Example given below
  // tasks[0].period = TASK1_PERIOD
  // tasks[0].state = ABC_INIT
  // tasks[0].elapsedTime = TASK1_PERIOD
  // tasks[0].TickFct = &TickFct_ABC;


  TimerSet(GCD_PERIOD);
  TimerOn();

  while (1) {}

  return 0;
}


