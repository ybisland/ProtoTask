#ifndef CO_PORT_H
#define CO_PORT_H

#if defined(__C51__) || defined(__CX51__)
#define CO_KEIL_C51
#else
#define CO_SDCC
#endif

#if defined(CO_KEIL_C51)

#ifndef CO_DATA
#define CO_DATA idata
#endif

#ifndef CO_CODE
#define CO_CODE code
#endif

#ifndef CO_WEAK
#define CO_WEAK
#endif

#define CO_CRITICAL_DECLARE() bit co_ea_save
#define CO_CRITICAL_ENTER()   do { co_ea_save = EA; EA = 0; } while (0)
#define CO_CRITICAL_EXIT()    do { EA = co_ea_save; } while (0)

#elif defined(CO_SDCC)

#ifndef CO_DATA
#define CO_DATA
#endif

#ifndef CO_CODE
#define CO_CODE
#endif

#ifndef CO_WEAK
#define CO_WEAK __attribute__((weak))
#endif

#define CO_CRITICAL_DECLARE() unsigned char co_ea_save
#define CO_CRITICAL_ENTER()   do { co_ea_save = 0u; } while (0)
#define CO_CRITICAL_EXIT()    do { (void)co_ea_save; } while (0)

#endif

#endif
