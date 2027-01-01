#include <stdint.h>
void __aeabi_memclr4(void *d,unsigned n){
    uint8_t *p=d;while(n--)*p++=0;
}
void __aeabi_memcpy4(void *d,const void *s,unsigned n) {
    uint8_t *p=d;const uint8_t *q=s;
    while(n--)*p++=*q++;
}
void __aeabi_memclr8(void*,unsigned) __attribute__((alias("__aeabi_memclr4")));
void __aeabi_memclr(void*,unsigned) __attribute__((alias("__aeabi_memclr4")));
void __aeabi_memcpy8(void*,const void*,unsigned) __attribute__((alias("__aeabi_memcpy4")));
void __aeabi_memcpy(void*,const void*,unsigned) __attribute__((alias("__aeabi_memcpy4")));
void __aeabi_memmove4(void *d,const void *s,unsigned n){
    if((uintptr_t)d<=(uintptr_t)s)__aeabi_memcpy4(d,s,n);
    else while(n){n--;((uint8_t*)d)[n]=((const uint8_t*)s)[n];}
}
void __aeabi_memmove(void*,const void*,unsigned) __attribute__((alias("__aeabi_memmove4")));
void __aeabi_memmove8(void*,const void*,unsigned) __attribute__((alias("__aeabi_memmove4")));
