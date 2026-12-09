#include "groove.h"
#include "tables.h"
#include "wavetables.h"
#include <assert.h>
#include <stdio.h>
int main(void){FILE *f=fopen("tests/fixtures/sine-table.bin","rb");assert(f);for(int i=0;i<256;++i){int16_t x;assert(fread(&x,2,1,f)==1);assert(sine_sample(i)==x);}fclose(f);f=fopen("tests/fixtures/wavetables.bin","rb");assert(f);for(int l=0;l<2;++l)for(int b=0;b<4;++b)for(int n=0;n<5;++n)for(int i=0;i<32;++i){int8_t x;assert(fread(&x,1,1,f)==1);assert(wavetable_point(l,b,n,i)==x);}fclose(f);puts("PASS: every sine and wavetable sample reconstructed exactly from compressed tables");}
