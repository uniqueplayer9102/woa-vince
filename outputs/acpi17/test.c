#include <string.h>
#include <stdio.h>
#include <stdint.h>
typedef uint8_t u8;
typedef uint64_t u64;
static void put_unaligned_le64(u64 v,u8 *p){memcpy(p,&v,8);}
#include "vince-acpi.h"
int main(void){u8 p[4096]={0}; vince_relocate(p,0x70123000);fwrite(p,1,sizeof p,stdout);}
