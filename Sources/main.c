
#include "MKL25Z4.h"
#include "FreeRTOS.h"
#include "semphr.h"
#include "drv_gpio.h"
#include "drv_uart.h"
#include "glcd.h"
#include <stdlib.h>
#include <stdio.h>
#include <stdbool.h>
#include <string.h>

#define SWITCH_PRESSED (1)
#define SWITCH_NOT_PRESSED (0)

#define LCD_HEIGHT 63
#define LCD_WIDTH 127

#define PADDLE_LENGTH 15

void drawField();
void drawBall();
void drawPaddle(int pos, bool right);
void delay_debounce();
int switch1_readw();
int switch2_readw();
int switch3_readw();
int switch4_readw();
bool ResetGame();

int BALL_X = 62;
int BALL_Y = 30;

int LEFT_PADDLE = 26;
int RIGHT_PADDLE = 26;

int BALL_SPEED_X = 1;
int BALL_SPEED_Y = 1;

int scoreLeft = 0;
int scoreRight = 0;

bool game = true;
bool finishedWelcome = false;

bool leftPaddleInitialized = false;
bool rightPaddleInitialized = false;

char result[5];


void TaskLeftPaddle(void *pvParameters);
void TaskRightPaddle(void *pvParameters);
void TaskBall(void *pvParameters);

TaskHandle_t TaskOneLeft = NULL;
TaskHandle_t TaskTwoRight = NULL;
TaskHandle_t TaskThreeBall = NULL;

SemaphoreHandle_t G_Mutex = NULL;

int main(void)
{
	GlcdInit();
	GPIO_Initialize();
	UART0_Initialize(BD9600);
	ClearScreen();

	G_Mutex = xSemaphoreCreateMutex();

	xSemaphoreGive(G_Mutex);

	pinMode(SW1, INPUT_PULLUP);
	pinMode(SW2, INPUT_PULLUP);
	pinMode(SW3, INPUT_PULLUP);
	pinMode(SW4, INPUT_PULLUP);

	// Kalibrace a nova inicializace
	// Pro dosazeni udavane presnosti musi byt prevodnik kalibrovan po
	// kazdem resetu.
	// Nova inicializace je potreba protoze pri kalibraci
	// je prevodnik prenastaven.

	SIM->SCGC5 |= SIM_SCGC5_PORTC_MASK;
	PORTC->PCR[2] = PORT_PCR_MUX(0);

	xTaskCreate(
			TaskLeftPaddle, /* ukazatel na task */
			"LeftPaddle Task", /* jmeno tasku pro ladeni - kernel awareness debugging */
			configMINIMAL_STACK_SIZE, /* velikost zasobniku = task stack size */
			(void*)NULL, /* pripadny parametr pro task = optional task startup argument */
			tskIDLE_PRIORITY, /* priorita tasku = initial priority */
			&TaskOneLeft); /* pripadne handle na task, pokud ma byt vytvoreno */

	xTaskCreate(
			TaskRightPaddle, /* ukazatel na task */
			"RightPaddle Task", /* jmeno tasku pro ladeni - kernel awareness debugging */
			configMINIMAL_STACK_SIZE, /* velikost zasobniku = task stack size */
			(void*)NULL, /* pripadny parametr pro task = optional task startup argument */
			tskIDLE_PRIORITY, /* priorita tasku = initial priority */
			&TaskTwoRight); /* pripadne handle na task, pokud ma byt vytvoreno */

	xTaskCreate(
			TaskBall, /* ukazatel na task */
			"Ball Task", /* jmeno tasku pro ladeni - kernel awareness debugging */
			configMINIMAL_STACK_SIZE, /* velikost zasobniku = task stack size */
			(void*)NULL, /* pripadny parametr pro task = optional task startup argument */
			tskIDLE_PRIORITY, /* priorita tasku = initial priority */
			&TaskThreeBall); /* pripadne handle na task, pokud ma byt vytvoreno */

	drawField();
	drawPaddle(LEFT_PADDLE, true);
	drawPaddle(RIGHT_PADDLE, true);

	srand((unsigned int)xTaskGetTickCount()); // Start random generator
	vTaskStartScheduler();

	/* Never leave main */
	return 0;
}

void TaskLeftPaddle(void *pvParameters) {
	(void) pvParameters; // parametr není použit

	while(1) {
		if (xSemaphoreTake(G_Mutex, portMAX_DELAY) == pdTRUE) { // èekání na semafor
			bool posChanged = false;

			// Kontrola tlaèítek pro pohyb pálky
			if (game) {
				if (switch1_readw() && LEFT_PADDLE > 0) {
					LEFT_PADDLE--; // Pohyb pálky nahoru
					posChanged = true;
				} else if (switch2_readw() && LEFT_PADDLE + PADDLE_LENGTH < LCD_HEIGHT) {
					LEFT_PADDLE++; // Pohyb pálky dolù
					posChanged = true;
				}
			}

			// Pokud se pozice zmìnila nebo pálka ještì nebyla inicializována
			if (posChanged || !leftPaddleInitialized) {
				drawPaddle(LEFT_PADDLE, false); // Pøekreslí levou pálku
				if (!leftPaddleInitialized) {
					leftPaddleInitialized = true; // Nastaví, že pálka byla inicializována
				}
			}

			xSemaphoreGive(G_Mutex); // Uvolní semafor
			vTaskDelay(100 / portTICK_RATE_MS); // Èekání 100 ms (debounce efekt)
		}
	}
}

void TaskRightPaddle(void *pvParameters){
	(void) pvParameters; // parametr není použit

	while(1) {
		if (xSemaphoreTake(G_Mutex, portMAX_DELAY) == pdTRUE) { // èekání na semafor
			bool posChanged = false;

			// Kontrola tlaèítek pro pohyb pálky
			if (game) {
				// Ujistíme se, že tlaèítka pro pravou pálku jsou správnì pøiøazena
				if (switch3_readw() && RIGHT_PADDLE > 0) {
					RIGHT_PADDLE--; // Pohyb pálky nahoru
					posChanged = true;
				} else if (switch4_readw() && RIGHT_PADDLE + PADDLE_LENGTH < LCD_HEIGHT) {
					RIGHT_PADDLE++; // Pohyb pálky dolù
					posChanged = true;
				}
			}

			// Pokud se pozice zmìnila nebo pálka ještì nebyla inicializována
			if (posChanged || !rightPaddleInitialized) {
				drawPaddle(RIGHT_PADDLE, true); // Pøekreslí pravou pálku
				if (!rightPaddleInitialized) {
					rightPaddleInitialized = true; // Nastaví, že pálka byla inicializována
				}
			}

			xSemaphoreGive(G_Mutex); // Uvolní semafor
			vTaskDelay(100 / portTICK_RATE_MS); // Èekání 100 ms (debounce efekt)
		}
	}
}

void TaskBall(void *pvParameters) {
	(void)pvParameters; // parameter isn't used

	if (game){
		while (1) {
			// Wait for mutual exclusion to access the LCD
			if (xSemaphoreTake(G_Mutex, portMAX_DELAY) == pdTRUE) {

				if(BALL_SPEED_X == 0 && BALL_SPEED_Y == 0){
					if(rand() & 1){
						BALL_SPEED_X = 1;
					}else{
						BALL_SPEED_X = -1;
					}
				}
				// Calculate next ball position
				int next_x = BALL_X + BALL_SPEED_X;
				int next_y = BALL_Y + BALL_SPEED_Y;

				// Clear previous ball position
				drawBall(next_x, next_y);


				// Check for collision with the top or bottom walls
				if (BALL_Y <= 1 || BALL_Y >= 59) {
					BALL_SPEED_Y = -BALL_SPEED_Y; // Reverse Y direction
				}

				// Check for collision with the left paddle
				if (BALL_X == 1 && BALL_Y >= LEFT_PADDLE && BALL_Y <= (LEFT_PADDLE + PADDLE_LENGTH)) {
					if (BALL_Y <= LEFT_PADDLE + (PADDLE_LENGTH / 3)) {
						BALL_SPEED_Y = -1;
						BALL_SPEED_X = 1; // Ball goes to the right
					} else if (BALL_Y >= LEFT_PADDLE + 1 * (PADDLE_LENGTH / 3)) {
						BALL_SPEED_Y = 1;
						BALL_SPEED_X = 1;
					} else {
						BALL_SPEED_Y = 0;
						BALL_SPEED_X = 1;
					}
				}

				// Check for collision with the right paddle
				if (BALL_X == 123 && BALL_Y >= RIGHT_PADDLE && BALL_Y <= (RIGHT_PADDLE + PADDLE_LENGTH)) {
					if (BALL_Y <= RIGHT_PADDLE + (PADDLE_LENGTH / 3)) {
						BALL_SPEED_Y = -1;
						BALL_SPEED_X = -1; // Ball goes to the left
					} else if (BALL_Y >= RIGHT_PADDLE + 1 * (PADDLE_LENGTH / 3)) {
						BALL_SPEED_Y = 1;
						BALL_SPEED_X = -1;
					} else {
						BALL_SPEED_Y = 0;
						BALL_SPEED_X = -1;
					}
				}


				// Check for score (ball reaches the left or right edge)
				if (BALL_X <= 0) { // Left edge
				    scoreRight++;
				    sprintf(result, "Score: %d : %d\n", scoreLeft, scoreRight);  // Format score as string
				    UART0_puts(result);  // Send score over UART

				    if (scoreRight == 3) {
				        UART0_puts("Hrac napravo vyhral!\n");  // Print message if player on the right wins
				    }

				    ResetGame();
				} else if (BALL_X >= LCD_WIDTH - 1) { // Right edge
				    scoreLeft++;
				    sprintf(result, "Score: %d : %d\n", scoreLeft, scoreRight);  // Format score as string
				    UART0_puts(result);  // Send score over UART

				    if (scoreLeft == 3) {
				        UART0_puts("Hrac nalevo vyhral!\n");  // Print message if player on the left wins
				    }

				    ResetGame();
				}

				drawField();

				xSemaphoreGive(G_Mutex); // Release the mutex for the LCD

				// Delay to control the speed of the game
				vTaskDelay(100 / portTICK_RATE_MS); // Adjust delay for appropriate speed
			}
		}
	}
}

bool ResetGame(){
	if(scoreLeft == 3 || scoreRight == 3){ // Pokud ma hrac 3 body, vypiseme skore
		//game = false; // Pozastaveni hry
		ClearScreen();
		SetPosition(50, 27);
		sprintf(result, "%d : %d", scoreLeft, scoreRight);
		WriteString(result);
		Flush();


		// Èekat na zmacknuti tlacitka
		while(!switch1_readw() && !switch2_readw() && !switch3_readw() && !switch4_readw());
		ClearScreen();
		scoreLeft = 0;
		scoreRight = 0;
		BALL_X = 62;
		BALL_Y = 30;
		LEFT_PADDLE = 26;
		RIGHT_PADDLE = 26;
		drawPaddle(LEFT_PADDLE, false);
		drawPaddle(RIGHT_PADDLE, true);
		return true;
	}else{

		// Nastaveni souradnic mice na stred obrazovky
		BALL_X = 62;
		BALL_Y = 30;
		// Reset rychlosti mice
		BALL_SPEED_X = 0;
		BALL_SPEED_Y = 0;
		// Reset polohy palek
		LEFT_PADDLE = 26;
		RIGHT_PADDLE = 26;

		// Vymazani obrazovky a znova vykresleni palek
		ClearScreen();
		drawField();
		drawPaddle(LEFT_PADDLE, false);
		drawPaddle(RIGHT_PADDLE, true);
		return false;
	}
}

void drawField(){
	// Nastavení barvy pro vykreslení høištì (obvykle tmavá nebo svìtle šedá)
	SetColor(0); // Barva pro pozadí (napø. tmavá barva pro høištì)

	// Vykreslení obdélníku pro celé høištì
	//Rectangle(0, 0, 128, 64); // 128x64 je rozlišení GLCD

	// Nastavení barvy pro vykreslení èar høištì (napø. bílá)
	SetColor(1); // Barva pro èáry (napø. bílá)


	// Vykreslení spodní a horní èáry (hranice høištì)
	Line(0, 0, 127, 0);       // Horní èára
	Line(0, 63, 127, 63);     // Spodní èára

	// Vykreslení støedové èáry
	Line(64, 0, 64, 63);      // Vertikální støedová èára

	// Vykreslení støedového bodu (pro lepší orientaci)
	SetColor(1);
	Circle(64,32,10);
}

void drawBall(int x, int y) {
	SetColor(0);  // Barva pozadí pro vymazání míèe
	FullRectangle(BALL_X, BALL_Y, 4, 4);  // Mazání staré pozice míèe

	SetColor(1);  // Barva míèe
	FullRectangle(x, y, 4, 4);  // Kreslení nového míèe

	BALL_X = x;
	BALL_Y = y;
}

void drawPaddle(int pos, bool right){
	int xPos = 0;
	if(right){
		xPos = LCD_WIDTH;
	}
	SetColor(0); // Nastaveni barvy na svetlou
	Vline(xPos,0, 64); // Kompletni prekresleni okraje

	SetColor(1); // Nastaveni barvy na tmavou
	Vline(xPos, pos, pos + PADDLE_LENGTH); // Znova vykresleni palky
}

int switch1_readw(void){
	int switch_state = SWITCH_NOT_PRESSED;
	if ( pinRead(SW1) == LOW )
	{
		// tlacitko je stisknuto
		// debounce = wait
		delay_debounce();
		// znovu zkontrolovat stav tlacitka
		if ( pinRead(SW1) == LOW )
		{
			// cekame na uvolneni tlacitka
			return SWITCH_PRESSED;
		}
	}

	// vratime stav tlacitka
	return switch_state;
}

int switch2_readw(void){
	int switch_state = SWITCH_NOT_PRESSED;
	if ( pinRead(SW2) == LOW )
	{
		// tlacitko je stisknuto
		// debounce = wait
		delay_debounce();
		// znovu zkontrolovat stav tlacitka
		if ( pinRead(SW2) == LOW )
		{
			return SWITCH_PRESSED;
		}
	}
	// vratime stav tlacitka
	return switch_state;
}

int switch3_readw(void){
	int switch_state = SWITCH_NOT_PRESSED;
	if ( pinRead(SW3) == LOW )
	{
		// tlacitko je stisknuto
		// debounce = wait
		delay_debounce();
		// znovu zkontrolovat stav tlacitka
		if ( pinRead(SW3) == LOW )
		{
			// cekame na uvolneni tlacitka
			return SWITCH_PRESSED;
		}
	}
	// vratime stav tlacitka
	return switch_state;
}

int switch4_readw(void){
	int switch_state = SWITCH_NOT_PRESSED;
	if ( pinRead(SW4) == LOW )
	{
		// tlacitko je stisknuto
		// debounce = wait
		delay_debounce();
		// znovu zkontrolovat stav tlacitka
		if ( pinRead(SW4) == LOW )
		{
			// cekame na uvolneni tlacitka
			return SWITCH_PRESSED;
		}
	}
	// vratime stav tlacitka
	return switch_state;
}

void delay_debounce(void)
{
	unsigned long n = 200000L;
	while (n--)
		;
}



////////////////////////////////////////////////////////////////////////////////
// EOF
////////////////////////////////////////////////////////////////////////////////
