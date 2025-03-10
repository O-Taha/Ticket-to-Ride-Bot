#include <stdio.h>
#include <stdlib.h>
#include "../tickettorideapi/ticketToRide.h"        // No need to look into it, 
                                                    // handles aspects of the server 
#include "../tickettorideapi/ticketToRide.h"        // Handles servers and gameplay aspects
                                                    // Specific to T2R





/*Gameplay : - int getMove(MoveData *moveData)
- int sendMove(unsigned int move, int* moveType)*/
int main()
{
    GameSettings settings = GameSettingsDefaults;
    GameData * data = malloc(sizeof(GameData));
    
    /*Connection to server*/
    connectToCGS("cgs.valentin-lelievre.com", 15001);
    sendName("Taha");
    sendGameSettings(settings, data);
    
    sendMessage("Am I connected?");
    printBoard();
    quitGame();

    /*Freeing memory*/
    free((char*)data->gameName);
    free(data);
    return 0;
}