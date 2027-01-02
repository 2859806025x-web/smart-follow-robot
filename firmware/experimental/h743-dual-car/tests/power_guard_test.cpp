#include <assert.h>
#include <stdio.h>
#include "power_guard.h"
int main(){
 uint32_t a[4]={1000,1000,1000,1000},b[4]={850,850,850,850};
 assert(pg_check(a,b,0.117f)==0);
 b[3]=1000;assert(pg_check(a,b,0.117f)==1);
 b[3]=1060;assert(pg_check(a,b,0.117f)==2);
 b[3]=965;assert(pg_check(a,b,0.117f)==3);
 b[3]=300;assert(pg_check(a,b,0.117f)==3);
 assert(pg_forward(10,0xfffffff0u)==26);
 assert(pg_forward(0xfffffff0u,10)==-26);
 puts("PASS: four wheel forward, M4 stall, reverse, mismatch, overspeed, counter wrap");
 return 0;
}
