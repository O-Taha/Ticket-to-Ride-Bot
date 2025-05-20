
#ifndef MACROS
#define MACROS

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <stdint.h>
#include <limits.h>
#include "ticketToRide.h"       // Handles servers and gameplay aspects
                                        // Specific to T2R


/*=============== Macros ===============*/
#define SERVERASSERT(result) assert(result == ALL_GOOD);
#define FREE(ptr) do { if (ptr) { free(ptr); ptr = NULL; } } while(0); // The do-while ensures we encapulate the instruction and execute it
//https://stackoverflow.com/questions/7271939/warning-ignoring-return-value-of-scanf-declared-with-attribute-warn-unused-r
#define SCANF(t) if (scanf("%d", (int*)&t) == 1) {\
                    printf(" [>> %d]\n", t);\
                } else {\
                    printf("Failed to read.\n");\
                }\

#define ME 0
// Pointer to self
#define SELF match->players[ME]
#define OPPS 1
// Pointer to opponent
#define OPPONENT match->players[OPPS]

#define MAXCARDS 50
#define MAXOBJECTIVE 20

#endif