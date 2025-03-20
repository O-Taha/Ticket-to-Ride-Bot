#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include "ticketToRide.h"       // Handles servers and gameplay aspects
                                // Specific to T2R

/* Macros */
#define ASSERT(result) assert(result == ALL_GOOD); //

/* To-Do */
// Fix memory errors ; Adjacence Matrix ; Djikstra ; Arbre recouvrant minimum
// Compare point to numberOfRounds ratio

/* Trial & Error */
// sendMessage() BLOCKS CODE
// To deallocate : check if not NULL first
// To access a union field : access it just like any other fields (pretend union isn't there)

/* Gameplay */ 
// ResultCode getMove(MoveData* moveData, MoveResult* moveResult)   Waits for the opponent
// ResultCode sendMove(MoveData* moveData, MoveResult* moveResult)
    // MoveData filled with intended move 
    // MoveResult filled with move consequences
// Turn-based: Game resumes when the player sends the move
        

int main()
{
    GameSettings settings = GameSettingsDefaults;
    GameData * data = malloc(sizeof(GameData));
    
    /*Connection to server*/
    ASSERT(connectToCGS("82.64.1.174", 15001))//https://cgs.valentin-lelievre.com/
    ASSERT(sendName("Tests")) //Tactical All-Aboard Handling Algorithm (TAHA)
    ASSERT(sendGameSettings(settings, data))
    
    ASSERT(printBoard())
    ASSERT(quitGame()) //Censé libérer le username

    /*Freeing memory*/
    free((char*)data->gameName);
    free(data);
    return EXIT_SUCCESS;
}