#include <stdio.h>
#include <stdlib.h>
#include <assert.h>

#include "ticketToRide.h"        // Handles servers and gameplay aspects
                                                    // Specific to T2R

#define ASSERT(result) assert(result == ALL_GOOD);

// TODO: Pull ; Fix memory errors ; Adjacence Matrix ; Djikstra ; Arbre recouvrant minimum
// Compare point to numberOfRounds ratio

/*Experiences*/
// sendMessage() BLOCKS CODE

/*Gameplay)*/ 
//- int getMove(MoveData *moveData)
//- int sendMove(unsigned int move, int* moveType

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