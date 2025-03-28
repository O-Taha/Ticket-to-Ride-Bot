#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include "ticketToRide.h"       // Handles servers and gameplay aspects
                                // Specific to T2R

/*=============== Macros ===============*/
#define SERVERASSERT(result) assert(result == ALL_GOOD);
#define FREE(ptr) if (ptr) free(ptr);
#define ME 2
#define OPPS 1

/*=============== Coding conventions ===============*/
// v<varName> : Used to distinguish variables from types of the same name
// <FuncName>()

/*=============== To-Do ===============*/
// Fix memory errors ; Adjacence Matrix ; Djikstra ; Arbre recouvrant minimum
// Compare point to numberOfRounds ratio
// Use MAX_INT from limits.h

/*=============== Trial & Error ===============*/
// sendMessage() BLOCKS CODE
// To deallocate : check if not NULL first
// To access a union field : access it just like any other fields (pretend union isn't there)
// The only case we can draw 2 cards with one Locomotive is when it's drawn blind

/*=============== Gameplay ===============*/ 
// ResultCode getMove(MoveData* moveData, MoveResult* moveResult)   Waits for the opponent
// ResultCode sendMove(MoveData* moveData, MoveResult* moveResult)
    // MoveData filled with intended move 
    // MoveResult filled with move consequences
// Turn-based: Game resumes when the player sends the move
        
extern DebugLevel DEBUG_LEVEL; // Tells the compiler a variable was defined elsewhere (DO NOT REDECLARE IT, WHICH HAPPENS OUTSIDE OF FUNCTIONS
                                // SINCE ONLY DECLARATIONS/INITIALISATIONS ARE POSSIBLE OUTSIDE)

typedef enum {
    IPLAY,
    OPLAY,
    IREPLAYC,
    OREPLAYC,
    IREPLAYO,
    OREPLAYO
} CurrState;


// Updates the current state and computes the next player
void ComputeNextPlayer(MoveData* moveData, CurrState* currState, int* currPlayer) {
    Action playedAction = moveData->action;
    switch(playedAction) {

        case CLAIM_ROUTE: 
            if (*currState == IPLAY) *currState = OPLAY;
            else *currState = IPLAY;
        break;

        case DRAW_BLIND_CARD:
            switch (*currState) {
                case IPLAY:
                    *currState = IREPLAYC;
                    break;
                case OPLAY:
                    *currState = OREPLAYC;
                    break;
                case IREPLAYC:
                    *currState = OPLAY;
                    break;
                case OREPLAYC:
                    *currState = IPLAY;
                    break;
                default:
                    printf("ILLEGAL_MOVE");
                    break;
            }
            break;
        
        case DRAW_CARD:
            if (moveData->drawCard != LOCOMOTIVE) {
                switch (*currState) {
                    case IPLAY:
                        *currState = IREPLAYC;
                        break;
                    case OPLAY:
                        *currState = OREPLAYC;
                        break;
                    case IREPLAYC:
                        *currState = OPLAY;
                        break;
                    case OREPLAYC:
                        *currState = IPLAY;
                        break;
                    default:
                        printf("ILLEGAL_MOVE");
                        break;
                }
            }
            else {
                if (*currState == IPLAY) *currState = OPLAY;
                else *currState = IPLAY;
            }
        break;

        case DRAW_OBJECTIVES:
            if (*currState == IPLAY) *currState = IREPLAYO;
            else *currState = OREPLAYO;
        break;

        case CHOOSE_OBJECTIVES:
            if (*currState == IREPLAYO) *currState = OPLAY;
            else *currState = IPLAY;
        break;
    }
    if (!(*currState%2)) *currPlayer = ME;
    else *currPlayer = OPPS;
}

int main()
{
    DEBUG_LEVEL = INTERN_DEBUG; // Needs to be in a function 
    // (Only declarations are possible outside functions; and extern vars are already initialised)
    
    /*=============== Connection to Server ===============*/
    GameSettings vgameSettings = { TRAINING, RANDOM_PLAYER, 10, 0, 0, 0 }; 
    //Sends the opposite starter :
    // if 1 : 2 in gameData
    GameData* vgameData = malloc(sizeof(GameData));
    
    SERVERASSERT(connectToCGS("82.64.1.174", 15001))//https://cgs.valentin-lelievre.com/
    SERVERASSERT(sendName("Testing")) //Tactical All-Aboard Handling Algorithm (TAHA)
    SERVERASSERT(sendGameSettings(vgameSettings, vgameData))
    
    /*=============== Local variables ===============*/
    int currPlayer = vgameData->starter;                      // Tells us who starts
    CurrState vcurrState = (currPlayer == ME)? IPLAY : OPLAY; // Tells who plays and how (a card? an objective? once or twice?)
    Action vaction;                                           // Holds the action we'll send
    
    MoveData* vmoveData = malloc(sizeof(MoveData));
    MoveResult* vmoveResult = malloc(sizeof(MoveResult));
    
    //char gameStart = 1;                                       // Tells us if its the start of the game
    unsigned char nmax = 0;                                   // To avoid infinite loops and reach quitGame()
    
    /*=============== Game Start ===============*/
    for (int i = 0 ; i < 2 ; i++) {
        switch(currPlayer) {
            case(ME):
                //switch(i) { 
                    //case 0:
                        vmoveData->action = DRAW_OBJECTIVES; 
                        sendMove(vmoveData,vmoveResult);
                        ComputeNextPlayer(vmoveData, &vcurrState, &currPlayer);
                        //break;
                    //case 1:
                        vmoveData->action = CHOOSE_OBJECTIVES; 
                        vmoveData->chooseObjectives[0] = false;
                        vmoveData->chooseObjectives[1] = true;
                        vmoveData->chooseObjectives[2] = true;
                        sendMove(vmoveData,vmoveResult);
                        ComputeNextPlayer(vmoveData, &vcurrState, &currPlayer);
                        //break;
                //}
                break;
            case(OPPS):
                getMove(vmoveData, vmoveResult);
                ComputeNextPlayer(vmoveData, &vcurrState, &currPlayer);
                getMove(vmoveData, vmoveResult);
                ComputeNextPlayer(vmoveData, &vcurrState, &currPlayer);
                break;
            default:
                printf("Invalid current player!");
                break;
        }
    }
    /*=============== Game Loop ===============*/
    //todo : test computenextplayer, count cards, random starter, free result messages
    while ((vmoveResult->state == NORMAL_MOVE) && (nmax < 100)) {
        SERVERASSERT(printBoard())

        /*=============== Action processing ===============*/
        vaction = DRAW_BLIND_CARD;
        vmoveData->action = vaction;

        switch(currPlayer) {
            case(ME):
                sendMove(vmoveData,vmoveResult);
                ComputeNextPlayer(vmoveData, &vcurrState, &currPlayer);
                sendMove(vmoveData,vmoveResult);
                ComputeNextPlayer(vmoveData, &vcurrState, &currPlayer);
                break;
            case(OPPS):
                getMove(vmoveData,vmoveResult);
                ComputeNextPlayer(vmoveData, &vcurrState, &currPlayer);
                if ((vcurrState == 3) || (vcurrState == 5)) {
                    getMove(vmoveData,vmoveResult);
                    ComputeNextPlayer(vmoveData, &vcurrState, &currPlayer);
                }
                break;
            default:
                printf("Invalid current player!");
                break;
        }
        nmax++;
    }

    SERVERASSERT(quitGame())


    /*=============== Freeing memory ===============*/
    FREE(vmoveResult);
    FREE(vmoveData);
    FREE((char*)vgameData->gameName);
    FREE((int*)vgameData->trackData);
    FREE(vgameData);
    return EXIT_SUCCESS;
}