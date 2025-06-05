#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <stdint.h>
#include <limits.h>
#include "headers/clientAPI.h"
#include "headers/ticketToRide.h"       // Handles servers and gameplay aspects
                                        // Specific to T2R
#include "headers/macros.h"
#include "headers/match.h"


/*=============== Coding conventions ===============*/
// v<varName> : Used to distinguish variables from types of the same name

/*=============== To-Do ===============*/
// Fix memory errors ; Adjacence Matrix ; Djikstra ; Arbre recouvrant minimum
// Compare point to numberOfRounds ratio
// Use MAX_INT from limits.h

/*=============== Trial & Error ===============*/
// sendMessage() BLOCKS CODE
// To deallocate : check if not NULL first
// To access a union field : access it just like any other fields (pretend union isn't there)
// The only case we can draw 2 cards with one Locomotive is when it's drawn blind
// 50 card max
// 20 objective max
// 2 objectives minimum when starting, 1 during the game
// ACCESSING A UNION FIELD THROUGH A MACRO WILL OBVIOUSLY F* UP YOUR VALUES
        
extern DebugLevel DEBUG_LEVEL; // Tells the compiler a variable was defined elsewhere (DO NOT REDECLARE IT, WHICH HAPPENS OUTSIDE OF FUNCTIONS
                                // SINCE ONLY DECLARATIONS/INITIALISATIONS ARE POSSIBLE OUTSIDE)



int main() ///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
{
    DEBUG_LEVEL = DEBUG; // Needs to be in a function 
    // (Only declarations are possible outside functions; and extern vars are already declared/initialised)
    
    /*

▄▖          ▗ ▘      ▗     ▄▖          
▌ ▛▌▛▌▛▌█▌▛▘▜▘▌▛▌▛▌  ▜▘▛▌  ▚ █▌▛▘▌▌█▌▛▘
▙▖▙▌▌▌▌▌▙▖▙▖▐▖▌▙▌▌▌  ▐▖▙▌  ▄▌▙▖▌ ▚▘▙▖▌ 
                                       

*/

    char vgameSettings[100] = "TRAINING NICE_BOT timeout=1000 map=USA"; 
    GameData* vgameData = malloc(sizeof(GameData));
    
    SERVERASSERT(connectToCGS("82.29.170.160", 15001, "TAHAlgorithm"))//https://cgs.valentin-lelievre.com/
    //Tactical All-Aboard Handling Algorithm (TAHA)
    SERVERASSERT(sendGameSettings(vgameSettings, vgameData))
    printf("\nSeed : %d\n\n", vgameData->gameSeed);
    
    /*

▖       ▜         ▘  ▌ ▜     
▌ ▛▌▛▘▀▌▐   ▌▌▀▌▛▘▌▀▌▛▌▐ █▌▛▘
▙▖▙▌▙▖█▌▐▖  ▚▘█▌▌ ▌█▌▙▌▐▖▙▖▄▌
                             

*/

    GameBoard* vgameBoard = malloc(sizeof(GameBoard));
    Player* me = malloc(sizeof(Player));
    Player* opps = malloc(sizeof(Player));
    Match* vmatch = malloc(sizeof(Match));
    ActionProc vactionProc = -1;
    
    
    MoveData* vmoveData = malloc(sizeof(MoveData));
    MoveResult* vmoveResult = malloc(sizeof(MoveResult));
    
    uint8_t totalCardNb = 110;
    uint8_t turn = 0; // To avoid infinite loops and reach quitGame()

    InitGameBoard(vgameBoard, vgameData);
    InitPlayer(me, ME, vgameData);
    InitPlayer(opps, OPPS, vgameData);
    initMatch(vmatch, vgameData, vgameBoard, me, opps);
    
    dispMatch(vmatch);
    
    printf("\nDID YOU RECOMPILE BEFORE DEBUG? (1/0)\n\n");
    int recompiled;
    SCANF(recompiled);
    if (recompiled) {
    /*

▄▖         ▄▖▗     ▗ 
▌ ▀▌▛▛▌█▌  ▚ ▜▘▀▌▛▘▜▘
▙▌█▌▌▌▌▙▖  ▄▌▐▖█▌▌ ▐▖
                     

*/

    for (int i = 0 ; i < 2 ; i++) {
        switch(vmatch->currPlayer) {
            case(ME):
                vmoveData->action = DRAW_OBJECTIVES; 
                sendMove(vmoveData,vmoveResult);
                updateMatch(vmatch, vmoveData, vmoveResult);
                computeNextPlayer(vmatch, vmoveData, &(vmatch->currState), &(vmatch->currPlayer), &totalCardNb);

                vmoveData->action = CHOOSE_OBJECTIVES; 
                vmoveData->chooseObjectives[0] = true;
                vmoveData->chooseObjectives[1] = true;
                vmoveData->chooseObjectives[2] = false;
                sendMove(vmoveData,vmoveResult);
                updateMatch(vmatch, vmoveData, vmoveResult);
                computeNextPlayer(vmatch, vmoveData, &(vmatch->currState), &(vmatch->currPlayer), &totalCardNb);
                break;
            case(OPPS):
                getMove(vmoveData, vmoveResult);
                updateMatch(vmatch, vmoveData, vmoveResult);
                computeNextPlayer(vmatch, vmoveData, &(vmatch->currState), &(vmatch->currPlayer), &totalCardNb);
                getMove(vmoveData, vmoveResult);
                updateMatch(vmatch, vmoveData, vmoveResult);
                computeNextPlayer(vmatch, vmoveData, &(vmatch->currState), &(vmatch->currPlayer), &totalCardNb);
                break;
            default:
                printf("Invalid current player!");
                break;
        }
    }

    /*

▄▖         ▖       
▌ ▀▌▛▛▌█▌  ▌ ▛▌▛▌▛▌
▙▌█▌▌▌▌▙▖  ▙▖▙▌▙▌▙▌
                 ▌ 

*/
    //for (int matchNb = 0 ; matchNb < 3 ; matchNb++){
    computeNextMove(vmatch, vmoveData, &vactionProc, vgameBoard);

    
        while ((vmoveResult->state == NORMAL_MOVE) && (turn < 200)) {
            printf("\n[Turn n°%d]============================================================================================================================================================\n\n\n", turn);
            SERVERASSERT(printBoard())
            //dispGameBoard(vgameBoard);
            dispPlayer(me);
            dispPlayer(opps);


            /*

    ▄▖  ▗ ▘            ▌       ▘    
    ▌▌▛▘▜▘▌▛▌▛▌  █▌▚▘▛▘▛▌▀▌▛▌▛▌▌▛▌▛▌
    ▛▌▙▖▐▖▌▙▌▌▌  ▙▖▞▖▙▖▌▌█▌▌▌▙▌▌▌▌▙▌
                            ▄▌   ▄▌

    */
            switch(vmatch->currPlayer) {
                case(ME):
                    computeNextMove(vmatch, vmoveData, &vactionProc, vgameBoard);
                    
                    sendMove(vmoveData,vmoveResult);
                    FREE(vmoveResult->message)
                    FREE(vmoveResult->opponentMessage)

                    updateMatch(vmatch, vmoveData, vmoveResult);

                    computeNextPlayer(vmatch, vmoveData, &(vmatch->currState), &(vmatch->currPlayer), &totalCardNb);
                    
                    if (((vmatch->currState) == 2) || ((vmatch->currState) == 4)) {
                        computeNextMove(vmatch, vmoveData, &vactionProc, vgameBoard);
                        
                        sendMove(vmoveData,vmoveResult);
                        FREE(vmoveResult->message)
                        FREE(vmoveResult->opponentMessage)

                        updateMatch(vmatch, vmoveData, vmoveResult);

                        computeNextPlayer(vmatch, vmoveData, &(vmatch->currState), &(vmatch->currPlayer), &totalCardNb);
                    }
                    break;

                case(OPPS):
                    getMove(vmoveData,vmoveResult);
                    FREE(vmoveResult->message)
                    FREE(vmoveResult->opponentMessage)

                    updateMatch(vmatch, vmoveData, vmoveResult);

                    computeNextPlayer(vmatch, vmoveData, &(vmatch->currState), &(vmatch->currPlayer), &totalCardNb);
                    if (((vmatch->currState) == 3) || ((vmatch->currState) == 5)) {
                        getMove(vmoveData,vmoveResult);
                        FREE(vmoveResult->message)
                        FREE(vmoveResult->opponentMessage)

                        updateMatch(vmatch, vmoveData, vmoveResult);

                        computeNextPlayer(vmatch, vmoveData, &(vmatch->currState), &(vmatch->currPlayer), &totalCardNb);
                    }
                    break;
                default:
                    printf("Invalid current player!");
                    break;
            }
            turn++;
        }
/*        SERVERASSERT(quitGame())
        SERVERASSERT(connectToCGS("82.29.170.160", 15001, "TAHAlgorithm"))//https://cgs.valentin-lelievre.com/
        //Tactical All-Aboard Handling Algorithm (TAHA)
        SERVERASSERT(sendGameSettings(vgameSettings, vgameData))
        InitGameBoard(vgameBoard, vgameData);
        InitPlayer(me, ME, vgameData);
        InitPlayer(opps, OPPS, vgameData);
        initMatch(vmatch, vgameData, vgameBoard, me, opps);
        
        dispMatch(vmatch);
        vmoveResult->state = NORMAL_MOVE;
    }*/
    //if (vmoveResult->state == WINNING_MOVE) system("sensible-browser https://www.youtube.com/watch?v=blpOQ8SiUQU"); Doesn't work...
} // <-- if (recompiled) bracket



    /*=============== Freeing memory ===============*/
    
    FREE(vmatch->faceUpCards)
    FREE(vmatch->players)
    FREE(vmatch)
    
    freeGameBoard(vgameBoard);
    
    FREE(vgameData->gameName)
    FREE(vgameData->trackData)
    FREE(vgameData)
    
    FREE(me)
    FREE(opps)
    
    FREE(vmoveData)

    FREE(vmoveResult->message)
    FREE(vmoveResult->opponentMessage)
    FREE(vmoveResult)
    return EXIT_SUCCESS;
}