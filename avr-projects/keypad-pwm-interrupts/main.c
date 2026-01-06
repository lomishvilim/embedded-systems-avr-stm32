// CODE: Lab 07 – Interrupts and PWM (LED moved to PB5)
//
// Board assumptions:
// - 4x4 keypad: rows on PD4..PD7, columns on PB0..PB3
// - On-board pushbutton on PB7 (pin-change interrupt group 0)
// - LED on PB5 (brightness control via PWM)
// - Extra debug pin on PC4 (toggled each keypad-scan interrupt)

#define F_CPU 16000000UL

#include <avr/io.h>
#include <avr/interrupt.h>
#include <stdint.h>
#include <stdbool.h>

// ----- CONFIG: put your own digits here -----
#define REDID_X_DIGIT   3   // example: if XYZ = 345, X_DIGIT = 3
#define REDID_Z_DIGIT   5   // example: if XYZ = 345, Z_DIGIT = 5

#define SCAN_PERIOD_MS  (REDID_X_DIGIT + 1)
#define PWM_FREQ_HZ     ((REDID_Z_DIGIT + 1) * 100U)

// ----- Keypad layout -----
static const char KEYS[4][4] = {
	{ '1','2','3','A' },
	{ '4','5','6','B' },
	{ '7','8','9','C' },
	{ '*','0','#','D' }
};

// ----- Pin aliases -----
#define LED_DDR     DDRB
#define LED_PORT    PORTB
#define LED_PIN     PB5

#define DBG_DDR     DDRC
#define DBG_PORT    PORTC
#define DBG_TOGGLE()   (PINC = (1<<PINC4))   // toggle PC4 in ISR

#define ROW_DDR     DDRD
#define ROW_PORT    PORTD                  // rows: PD4..PD7
#define COL_DDR     DDRB
#define COL_PORT    PORTB                  // columns: PB0..PB3
#define COL_PIN     PINB

#define BTN_DDR     DDRB
#define BTN_PORT    PORTB
#define BTN_PINREG  PINB
#define BTN_BIT     PB7

// ----- Global shared state -----
static volatile int16_t g_key_digit = 0;      // 0-9 from keypad (Timer0 ISR)
static volatile uint8_t g_pwm_duty = 0;       // 0-100 % (main + PWM helpers)
static volatile bool    g_led_enabled = true; // toggled by pushbutton ISR
static uint8_t          g_pwm_top = 0;        // cached OCR2A

// =====================================================
//                    KEYPAD HELPERS
// =====================================================

static void keypad_init(void)
{
	// Rows PD4..PD7 as outputs, idle HIGH
	ROW_DDR  |= (1<<DDD4)|(1<<DDD5)|(1<<DDD6)|(1<<DDD7);
	ROW_PORT |= (1<<PORTD4)|(1<<PORTD5)|(1<<PORTD6)|(1<<PORTD7);

	// Columns PB0..PB3 as inputs with pull-ups
	COL_DDR  &= ~((1<<DDB0)|(1<<DDB1)|(1<<DDB2)|(1<<DDB3));
	COL_PORT |=  (1<<PORTB0)|(1<<PORTB1)|(1<<PORTB2)|(1<<PORTB3);
}

// Quick keypad scan: returns '0'..'9','A'..'D','*','#' or 0 if none
static char keypad_scan_once(void)
{
	for (uint8_t r = 0; r < 4; r++)
	{
		// set all rows HIGH
		ROW_PORT |= (1<<PORTD4)|(1<<PORTD5)|(1<<PORTD6)|(1<<PORTD7);

		// drive the current row LOW (active)
		uint8_t row_bit = PORTD4 + r;
		ROW_PORT &= ~(1<<row_bit);

		// small settling time (few cycles, no library delay)
		__asm__ __volatile__("nop\n\t""nop\n\t");

		// read columns: if a column goes LOW, key is pressed
		for (uint8_t c = 0; c < 4; c++)
		{
			uint8_t col_bit = PORTB0 + c;
			if ((COL_PIN & (1<<col_bit)) == 0)
			{
				return KEYS[r][c];
			}
		}
	}
	return 0;
}

// =====================================================
//             PWM (Timer2, software PWM via ISRs)
// =====================================================

static void pwm_timer2_init(void)
{
	// Compute top for desired PWM frequency using prescaler = 1024.
	// f_timer = F_CPU / 1024
	// f_pwm   = f_timer / (OCR2A + 1)
	// OCR2A   = (F_CPU / (1024 * f_pwm)) - 1
	uint32_t ticks = F_CPU / (1024UL * (uint32_t)PWM_FREQ_HZ);
	if (ticks < 1) ticks = 1;  // safety
	g_pwm_top = (uint8_t)(ticks - 1);

	OCR2A = g_pwm_top;

	// CTC mode (OCR2A as top)
	TCCR2A = (1<<WGM21);   // WGM22:0 = 010 -> CTC
	TCCR2B = 0;            // stopped for now

	// Enable both compare match interrupts (A -> turn LED on, B -> off)
	TIMSK2 = (1<<OCIE2A) | (1<<OCIE2B);
}

// Set duty cycle in percent (0..100)
static void pwm_set_duty(uint8_t duty_percent)
{
	if (duty_percent > 100) duty_percent = 100;
	g_pwm_duty = duty_percent;

	if (!g_led_enabled || duty_percent == 0)
	{
		// LED off, timer stopped
		TCCR2B = 0;
		LED_PORT &= ~(1<<LED_PIN);
		return;
	}

	if (duty_percent >= 100)
	{
		// LED fully on, timer not needed
		TCCR2B = 0;
		LED_PORT |= (1<<LED_PIN);
		return;
	}

	// For 0 < duty < 100: software PWM with two interrupts
	// Timer counts 0..g_pwm_top (inclusive). We turn ON at period start
	// (COMPA ISR) and OFF when TCNT2 == OCR2B (COMPB ISR).
	uint16_t period_counts = (uint16_t)g_pwm_top + 1;
	uint16_t cmp = (period_counts * duty_percent) / 100;
	if (cmp > g_pwm_top) cmp = g_pwm_top;
	OCR2B = (uint8_t)cmp;

	// Reset counter and flags then start timer2 with prescaler 1024
	TCNT2 = 0;
	TIFR2 = (1<<OCF2A) | (1<<OCF2B);
	TCCR2B = (1<<CS22) | (1<<CS21) | (1<<CS20); // clk/1024
}

// Timer2 Compare A: start of PWM period -> LED ON
ISR(TIMER2_COMPA_vect)
{
	if (g_led_enabled && g_pwm_duty > 0)
	{
		LED_PORT |= (1<<LED_PIN);
	}
}

// Timer2 Compare B: duty threshold -> LED OFF
ISR(TIMER2_COMPB_vect)
{
	LED_PORT &= ~(1<<LED_PIN);
}

// =====================================================
//              TIMER0: keypad scan + debug GPIO
// =====================================================

static void timer0_scan_init(void)
{
	// We want an interrupt every (SCAN_PERIOD_MS) ms.
	// Use Timer0 CTC, prescaler = 1024.
	//
	// f_timer   = F_CPU / 1024
	// ticks     = f_timer * period_s
	// period_s  = SCAN_PERIOD_MS / 1000
	// OCR0A     = ticks - 1
	//
	// Integer math: ticks ? (F_CPU / (1024 * 1000)) * SCAN_PERIOD_MS
	uint32_t ticks_per_ms = F_CPU / (1024UL * 1000UL); // ~15 for 16 MHz
	uint32_t ticks        = ticks_per_ms * (uint32_t)SCAN_PERIOD_MS;
	if (ticks < 1) ticks = 1;
	uint8_t top = (uint8_t)(ticks - 1);

	OCR0A = top;

	// CTC mode: WGM01 = 1
	TCCR0A = (1<<WGM01);
	TCCR0B = 0;                       // stopped while we set up

	// Enable Compare Match A interrupt
	TIMSK0 = (1<<OCIE0A);

	TCNT0 = 0;
	TIFR0 = (1<<OCF0A);
	TCCR0B = (1<<CS02) | (1<<CS00);   // prescaler = 1024
}

// Timer0 Compare A ISR: periodic keypad scan + debug pin toggle
ISR(TIMER0_COMPA_vect)
{
	DBG_TOGGLE();     // scope/logic analyzer debug pin

	static char last_key_raw = 0;
	char k = keypad_scan_once();

	if (k != 0 && k != last_key_raw)
	{
		if (k >= '0' && k <= '9')
		{
			g_key_digit = (int16_t)(k - '0');   // 0..9
		}
	}
	last_key_raw = k;
}

// =====================================================
//          Pin change interrupt: PB7 pushbutton
// =====================================================

static void pin_change_init(void)
{
	// PB7 as input with pull-up
	BTN_DDR  &= ~(1<<BTN_BIT);
	BTN_PORT |=  (1<<BTN_BIT);

	// Enable pin change interrupt group 0, and PCINT7
	PCICR  |= (1<<PCIE0);
	PCMSK0 |= (1<<PCINT7);
}

// Toggle LED enable on button falling edge
ISR(PCINT0_vect)
{
	static uint8_t last = 1;  // 1 = released (pulled up)

	uint8_t now = (BTN_PINREG & (1<<BTN_BIT)) ? 1 : 0;

	if (last == 1 && now == 0)
	{
		// falling edge: button press
		g_led_enabled = !g_led_enabled;
		pwm_set_duty(g_pwm_duty);  // re-apply current duty with new enable
	}
	last = now;
}

// =====================================================
//                       MAIN
// =====================================================

int main(void)
{
	// LED + debug pins
	LED_DDR |= (1<<LED_PIN);
	DBG_DDR |= (1<<DDC4);
	LED_PORT &= ~(1<<LED_PIN);
	DBG_PORT &= ~(1<<PORTC4);

	keypad_init();
	pin_change_init();
	timer0_scan_init();
	pwm_timer2_init();

	sei();  // enable global interrupts

	int16_t last_digit = -1;

	while (1)
	{
		// Use the latest keypad digit from Timer0 ISR
		int16_t d = g_key_digit;

		if (d != last_digit && d >= 0 && d <= 9)
		{
			last_digit = d;

			// Map 0..9 to duty = 0..90 %
			uint8_t duty = (d == 0) ? 0 : (uint8_t)(d * 10);
			pwm_set_duty(duty);
		}

		// main loop can be extended; all real-time work is in ISRs
	}
}
