#include "conv.h"
#include "fir.h"

/*
 Resena verzija vezbe 6
 -Obrisana funkcija signed_multiply_accumulate(), umesto toga include-ovan conv.h
 -Obrisan fir_circular_reverse (nema potrebe za njim).
 
 */

int16_t fir_circular(int16_t input, int16_t *coeffs, int16_t *history, uint16_t n_coeff, uint16_t *p_state)
{
	int state = *p_state; //mora pointer umesto statica zato sto levi i desni kanal moraju imati SVOJE pozicije. static varijabla bi bila deljena umesto njih, pa bi se mesali (zato sluzi stateL i stateR)
	int output = 0;
	int i;

	history[state] = input; // novi sample overwrite-uje najstariji slot.
	state++;
	if (state >= n_coeff)
		state = 0; // pointer ide dalje, wrappuje se od 34 do 0 => x[n-34]

	for (i = n_coeff - 1; i >= 0; i--)
	{
		output = signed_multipy_accumulate(output, coeffs[i], history[state]); // uparuje h[i] sa x[n-i] (npr x[n-34] sa h[34]) tj. najnoviji x[n] sa h[0]
		state++;
		if (state >= n_coeff)
			state = 0;
	}

	*p_state = state;
	return output >> 16;
}

