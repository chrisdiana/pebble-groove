/* Exercise the actual private control helper against the original wide formula. */
#include "../src/c/synthesis.c"
#include <assert.h>
#include <stdio.h>
int main(void){unsigned cases=0;for(int pulse=5;pulse<=95;++pulse)for(int offset=-65534;offset<=65534;++offset){int64_t expected=(int64_t)((uint64_t)pulse*4294967296ull/100)+(int64_t)offset*1717986918/32767;if(expected<214748364)expected=214748364;if(expected>4080218931ll)expected=4080218931ll;assert(pulse_width(pulse,offset)==expected);++cases;}printf("PASS: %u exact PWM width comparisons across every valid base width and summed LFO value\n",cases);}
