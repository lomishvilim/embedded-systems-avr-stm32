#define F_CPU 16000000UL

#include <avr/io.h>
#include <avr/interrupt.h>
#include <avr/eeprom.h>
#include <stdint.h>

#define EEPROM_ADDR_DUTY  0x00   // EEPROM location to store duty step (0..10)
#define PWM_STEPS         11     // 0..10 => 0%..100%
#define PWM_TICK_MS       5      // Timer0 interrupt period (approx 5 ms)

// Global: number of "on" slots in one PWM cycle (0..10)
static volatile uint8_t g_duty_slots = 0;

// Timer0 Compare Match A ISR -> 5 ms tick, does software PWM on PB5
ISR(TIMER0_COMPA_vect)
{
	static uint8_t slot = 0;   // 0..9

	slot++;
	if (slot >= 10) {
		slot = 0;
	}

	if (slot < g_duty_slots) {
		// LED ON
		PORTB |= (1 << PORTB5);
		} else {
		// LED OFF
		PORTB &= ~(1 << PORTB5);
	}
}

// Initialize Timer0 to generate ~5ms interrupts
static void timer0_init(void)
{
	// For F_CPU = 16 MHz, prescaler = 1024:
	// ticks per ms ? 16,000,000 / (1024 * 1000) ? 15.625
	// For 5 ms: 15.625 * 5 ? 78 counts -> OCR0A = 77
	TCCR0A = (1 << WGM01);                 // CTC mode
	TCCR0B = (1 << CS02) | (1 << CS00);    // prescaler 1024
	OCR0A   = 77;                          // ~5 ms interval
	TIMSK0  = (1 << OCIE0A);               // enable compare A interrupt
}

// Decide new duty step based on EEPROM value and update EEPROM
static void duty_from_eeprom(void)
{
	uint8_t stored = eeprom_read_byte((uint8_t *)EEPROM_ADDR_DUTY);

	uint8_t new_step;

	// First run: EEPROM is 0xFF (erased) or garbage > 10
	if (stored == 0xFF || stored >= PWM_STEPS) {
		new_step = 0;   // 0% on first run
		} else {
		// Next runs: increase by 1 (10%), wrap after 10 (100%)
		if (stored >= (PWM_STEPS - 1)) {
			new_step = 0;   // go back to 0 after 100%
			} else {
			new_step = stored + 1;
		}
	}

	// Save new step back to EEPROM (0..10)
	eeprom_update_byte((uint8_t *)EEPROM_ADDR_DUTY, new_step);

	// Use this as current duty
	g_duty_slots = new_step;
}

int main(void)
{
	// LED on PB5 as output
	DDRB |= (1 << DDB5);
	PORTB &= ~(1 << PORTB5);

	// Decide PWM duty level from EEPROM
	duty_from_eeprom();

	// Init Timer0 for 5 ms ticks
	timer0_init();

	sei();  // enable global interrupts

	// Main loop does nothing; PWM handled in ISR
	while (1) {
		// you can add debug / UART here if desired
	}
}
