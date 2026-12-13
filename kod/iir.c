#include "iir.h"
#include "conv.h"
/**************************************
 * IIR filtar drugog reda
 *
 * input - ulazni odbirak
 * coefficients - koeficijenti [b0 b1/2 b2 a0 a1/2 a2]
 * x_history - memorija za ulazne odbirke (niz duzine 2)
 * y_history - memorija za izlazne odbirke (niz duzine 2)
 *
 * povratna vrednost - izlazni odbirak
 *
 * y[n] = b0*x[n] + b1*x[n-1] + b2*x[n-2] - a1*y[n-1] - a2*y[n-2]
 *
 * NAPOMENA: Koeficijenti b1 i a1 se nalaze u opsegu [-2, 2),
 * stoga se prosledjuje polovina njihove vrednosti kako bi
 * mogli biti prezentovani u 1.15 prezentaciji brojeva u
 * nepokretnom zarezu
 *************************************/

int16_t second_order_IIR(int16_t input, int16_t* coefficients, int16_t* x_history, int16_t* y_history) {
    
	/* calculate iir values for each coefficient, be aware of limits */
	int acc = 0;

	/* NOTE: numerator is accumulated, denominator is subtracted */
	acc = signed_multipy_accumulate(acc, input, coefficients[0]);
	acc = signed_multipy_accumulate(acc, x_history[0], coefficients[1]);
	acc = signed_multipy_accumulate(acc, x_history[0], coefficients[1]);
	acc = signed_multipy_accumulate(acc, x_history[1], coefficients[2]);
	acc = signed_multipy_subtract(acc, y_history[0], coefficients[4]);
	acc = signed_multipy_subtract(acc, y_history[0], coefficients[4]);
	acc = signed_multipy_subtract(acc, y_history[1], coefficients[5]);

	/* NOTE: MAC for b1/2 and a1/2 is called twice */

	/* NOTE: a0 is 32767 (~1.0) and is not used */

	/* convert accumulator from Q1.31 to Q1.15 (add 0x8000, then shift right by 16) */
	int16_t output = (acc + 0x8000L) >> 16;

	/* move values in history buffers and store input value and calculated iir value */
	x_history[1] = x_history[0];
	x_history[0] = input;
	y_history[1] = y_history[0];
	y_history[0] = output;

	/* return calculated value */
	return output;
}



int16_t fourth_order_IIR(int16_t input, int16_t coefficients[][6], int16_t x_history[][2], int16_t y_history[][2]) {
	
	/* steps are the same as in second order iir but are done in two stages */

	int16_t stage1 = second_order_IIR(input, coefficients[0], x_history[0], y_history[0]);

	/* output of the first stage is the input of the second stage */
	int16_t stage2 = second_order_IIR(stage1, coefficients[1], x_history[1], y_history[1]);

	/* NOTE: each stage has its own coefficients and its own history buffers */
	return stage2;
}


int16_t Nth_order_IIR(int16_t input, int16_t coefficients[][6], int16_t x_history[][2], int16_t y_history[][2], int16_t order) {
	
	/* steps are the same as in second order iir but are done in N stages */
	int16_t output = input;
	for (int i = 0; i < order; i++)
	{
		output = second_order_IIR(output, coefficients[i], x_history[i], y_history[i]);
	}

	/* NOTE: order is the number of sections, not the filter order */
	return output;
}
