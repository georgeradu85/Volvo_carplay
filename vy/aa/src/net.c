/* VY-AA USB only */
#include "unit.h"
int net_find(char *p,int n){if(n>0)p[0]=0;return 0;}
int net_open(void){return 0;}
int net_read(u8*p,int n,u32 ms){(void)p;(void)n;(void)ms;return -1;}
int net_write(const u8*p,int n){(void)p;(void)n;return -1;}
void net_close(void){}
