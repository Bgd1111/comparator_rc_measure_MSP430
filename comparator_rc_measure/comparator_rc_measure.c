#include <msp430.h>

void delay(unsigned int b) {
	
	volatile unsigned int i;

	for (i = 0; i < b; i++) {

	}
}

void stab(void) {
	
	do {
		IFG1 &= ~OFIFG;
		delay(100);
	} while (IFG1 & OFIFG);

}

void OUT_ss(unsigned int P) {

	unsigned int i;
	unsigned int b = 0x0001;
	
	for (i = 0; i < 16; i++) {
		if (b & P) {
			P1OUT |= BIT6;
		}
		else {
			P1OUT &= ~BIT6;
		}

		delay(10000);
		b <<= 1;
	}

}

#define CH2 40000
#define CH1 30
#define DELAY 100
#define DCOSET 0x0F

void main(void) {

	WDTCTL = WDTHOLD | WDTPW;

	P1DIR |= BIT4 | BIT6;
	P1OUT |= BIT4;

	unsigned int one = 0;
	unsigned int two = 0;
	unsigned int one2 = 0;
	unsigned int two2 = 0;
	unsigned int res1 = 0;
	unsigned int res2 = 0;
	unsigned int out = 0;

	BCSCTL1 &= ~DCOSET;
	BCSCTL3 |= LFXT1S_2;
	stab();

	P1DIR |= BIT2;
	P1SEL |= BIT2;

	TA0CCR1 = CH1;
	TA0CCTL1 = OUTMOD_1 | CCIE;
	TA0CTL = TASSEL_2 | MC_2 | ID_3 | TACLR;
	
	
	__bis_SR_register(GIE);

	__bis_SR_register(LPM0_bits);

	TA0CCR1 += CH2;
	TA0CCTL1 = OUTMOD_5 | CCIE;
	__bis_SR_register(LPM0_bits);

	P1SEL |= BIT0;
	P1SEL2 |= BIT0;

	CACTL1 = CAON | CAREF_2 | CARSEL | CAIE;
	CACTL2 = P2CA0;
		
	one = TAR;
	__bis_SR_register(LPM0_bits);
	two = TAR;
	res1 = two - one;

	CACTL1 &= ~CAON; //turn comparator off to prevent glitches
	
	P1OUT ^= BIT4;

	P2DIR &= ~BIT2;
	P2REN |= BIT2;
	P2OUT |= BIT2;
	
	P2IFG &= ~BIT2;
	P2IE |= BIT2;

	for (;;) {
	__bis_SR_register(LPM0_bits);

	P2IE &= ~BIT2;

	delay(DELAY);
	if (!(P2IN & BIT2)) {
		TA0CCR1 = TAR + CH1;
		TA0CCTL1 = OUTMOD_1 | CCIE;

		__bis_SR_register(LPM0_bits);

		TA0CCR1 += CH2;
		TA0CCTL1 = OUTMOD_5 | CCIE;
		__bis_SR_register(LPM0_bits);

		CACTL1 |= CAON;

		one2 = TAR;
		__bis_SR_register(LPM0_bits);

		two2 = TAR;
		res2 = two2 - one2;

		//out = res1/res2*4700;
		P1OUT ^= BIT4;
		}

	P2IE |= BIT2;
	}
}


void __attribute__((interrupt(TIMER0_A1_VECTOR))) isr1(void) {
	switch(TAIV) {
		case 2:
			__bic_SR_register_on_exit(LPM0_bits);
			break;
	}
}

void __attribute__((interrupt(COMPARATORA_VECTOR))) isr2(void) {
	CACTL1 &= ~CAIFG;

	__bic_SR_register_on_exit(LPM0_bits);
}

void __attribute__((interrupt(PORT2_VECTOR))) isr3(void){
	P2IFG &= ~BIT2;
	__bic_SR_register_on_exit(LPM0_bits);
}