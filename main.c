#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <stdint.h>
#include "ticketToRide.h"       // Handles servers and gameplay aspects
                                // Specific to T2R

/*=============== Macros ===============*/
#define SERVERASSERT(result) assert(result == ALL_GOOD);
#define FREE(ptr) if (ptr) free(ptr);
#define UPDATEVISIBLECARD() vmoveData->drawCard = (vmatch->faceUpCards->card)[0];

#define ME 0
#define OPPS 1

#define MAXCARDS 50
#define MAXOBJECTIVE 20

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
// 50 card max
// 20 objective max
        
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

typedef struct{
    int city1;
    int city2;
    int len;
    CardColor color;
    CardColor color2;
} Road;

typedef struct {
    int cityNb;
    int roadNb;
    Road* roadArray;
} GameBoard;

typedef struct {
    int wagonNb;
    int cardNb;
    int objNb;
    // Can't be filled for OPPS
    CardColor cardHand[9];  // Number of cards per color
    // Can't be filled for OPPS
    Objective obj[3];       
} Player;

typedef struct {
    int currPlayer;
    int player;             // '0' = ME, '1' = OPPS
    BoardState* faceUpCards;
    GameBoard board;
    Player** players;        // Holds pointers to both players 
} Match;

// Updates the current state and computes the next player
void ComputeNextPlayer(MoveData* moveData, CurrState* currState, int* currPlayer, uint8_t* totalCardNb) {
    Action playedAction = moveData->action;
    switch(playedAction) {

        case CLAIM_ROUTE: 
            if (*currState == IPLAY) *currState = OPLAY;
            else *currState = IPLAY;
        break;

        case DRAW_BLIND_CARD:
            if (*totalCardNb != 0) {
                totalCardNb--;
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
        
        case DRAW_CARD:
            if (totalCardNb) totalCardNb--;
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

void InitGameBoard(GameBoard* gameBoard, GameData* gameData) {
    gameBoard->cityNb = gameData->nbCities;
    gameBoard->roadNb = gameData->nbTracks;
    gameBoard->roadArray = malloc((gameData->nbTracks) * sizeof(Road));

    for (int i = 0 ; i < gameData->nbTracks ; i++) {
        ((gameBoard->roadArray)[i]).city1   = (gameData->trackData)[i];
        ((gameBoard->roadArray)[i]).city2   = (gameData->trackData)[i + 1];
        ((gameBoard->roadArray)[i]).len     = (gameData->trackData)[i + 2];
        ((gameBoard->roadArray)[i]).color   = (gameData->trackData)[i + 3];
        ((gameBoard->roadArray)[i]).color2  = (gameData->trackData)[i + 4];
    }
}

void InitPlayer(Player* player) {
    player->wagonNb = 45;
    player->cardNb  = 0;
    player->objNb   = 0;
    for (int i = 0 ; i < 9 ; i++) {player->cardHand[i] = 0;}
    for (int i = 0 ; i < 3 ; i++) {
        player->obj[i].from = 0;
        player->obj[i].to = 0;
        player->obj[i].score = 0;
    }
}

void initMatch(Match* match, GameData* gameData,GameBoard* gameBoard, Player* self, Player* opponent) {
    match->currPlayer = gameData->starter;                    // Tells us who starts
    match->player = ME;
    match->faceUpCards = malloc(sizeof(BoardState));
    getBoardState(match->faceUpCards);
    match->board = *gameBoard;
    match->players = malloc(sizeof(Player*) * 2);
    match->players[ME] = self;
    match->players[OPPS] = opponent;
}

void dispPlayer(Player* player) {
    printf("Player Info:\n");
    printf("- Wagons: %d\n", player->wagonNb);
    printf("- Cards: %d\n", player->cardNb);
    printf("- Objectives (%d):\n", player->objNb);
    for (int i = 0 ; i < player->objNb ; i++) {
        printf("  - From %d to %d — Score: %d\n",
               player->obj[i].from,
               player->obj[i].to,
               player->obj[i].score);
    }
    printf("- Hand:\n");
    for (int i = 1 ; i <= 9 ; i++) {  // From PURPLE to LOCOMOTIVE
        printf("  - Color %d: %d\n", i, player->cardHand[i - 1]);
    }
    printf("\n");
}

void dispGameBoard(GameBoard* board) {
    printf("Game Board:\n");
    printf("- Cities: %d\n", board->cityNb);
    printf("- Roads (%d):\n", board->roadNb);
    for (int i = 0; i < board->roadNb; i++) {
        Road r = board->roadArray[i];
        printf("  - %d <-> %d | Length: %d | Color1: %d | Color2: %d\n",
               r.city1, r.city2, r.len, r.color, r.color2);
    }
    printf("\n");
}

void dispMatch(Match* match) {
    printf("======= MATCH STATUS =======\n");
    printf("- Current Player: %s\n", match->currPlayer == ME ? "ME" : "OPPONENT");
    printf("- I am player: %d\n", match->player);

    dispGameBoard(&(match->board));

    printf("\n== Me ==\n");
    dispPlayer(match->players[ME]);

    printf("-- Opponent Player --\n");
    dispPlayer(match->players[OPPS]);
}


int main() ///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
{
    DEBUG_LEVEL = INTERN_DEBUG; // Needs to be in a function 
    // (Only declarations are possible outside functions; and extern vars are already initialised)
    
    /*====================================================*/
    /*=============== Connection to Server ===============*/
    /*====================================================*/
    char vgameSettings[100] = "TRAINING PLAY_RANDOM timeout=1000 seed=101 map=small"; 
    GameData* vgameData = malloc(sizeof(GameData));
    
    SERVERASSERT(connectToCGS("82.29.170.160", 15001, "Testing"))//https://cgs.valentin-lelievre.com/
    //Tactical All-Aboard Handling Algorithm (TAHA)
    SERVERASSERT(sendGameSettings(vgameSettings, vgameData))
    printf("\nSeed : %d\n", vgameData->gameSeed);
    
    /*===============================================*/
    /*=============== Local variables ===============*/
    /*===============================================*/
    GameBoard* vgameBoard = malloc(sizeof(GameBoard));
    Player* me = malloc(sizeof(Player));
    Player* opps = malloc(sizeof(Player));
    Match* vmatch = malloc(sizeof(Match));
    CurrState vcurrState = (vmatch->currPlayer == ME)? IPLAY : OPLAY;// Tells who plays and how (a card? an objective? once or twice?)
    Action vaction;                                                  // Holds the action we'll send
    
    InitGameBoard(vgameBoard, vgameData);
    InitPlayer(me);
    InitPlayer(opps);
    initMatch(vmatch, vgameData, vgameBoard, me, opps);

    dispMatch(vmatch);
    
    MoveData* vmoveData = malloc(sizeof(MoveData));
    MoveResult* vmoveResult = malloc(sizeof(MoveResult));
    
    uint8_t totalCardNb = 110;
    uint8_t nmax = 0;                                   // To avoid infinite loops and reach quitGame()
    
    printf("\nDID YOU RECOMPILE BEFORE DEBUG? (1/0)\n\n");
    int recompiled;
    scanf("%d", &recompiled);
    if (recompiled) {
    /*==========================================*/
    /*=============== Game Start ===============*/
    /*==========================================*/
    for (int i = 0 ; i < 2 ; i++) {
        switch(vmatch->currPlayer) {
            case(ME):
                vmoveData->action = DRAW_OBJECTIVES; 
                sendMove(vmoveData,vmoveResult);
                ComputeNextPlayer(vmoveData, &vcurrState, &(vmatch->currPlayer), &totalCardNb);

                vmoveData->action = CHOOSE_OBJECTIVES; 
                vmoveData->chooseObjectives[0] = false;
                vmoveData->chooseObjectives[1] = true;
                vmoveData->chooseObjectives[2] = true;
                sendMove(vmoveData,vmoveResult);
                ComputeNextPlayer(vmoveData, &vcurrState, &(vmatch->currPlayer), &totalCardNb);
                break;
            case(OPPS):
                getMove(vmoveData, vmoveResult);
                ComputeNextPlayer(vmoveData, &vcurrState, &(vmatch->currPlayer), &totalCardNb);
                getMove(vmoveData, vmoveResult);
                ComputeNextPlayer(vmoveData, &vcurrState, &(vmatch->currPlayer), &totalCardNb);
                break;
            default:
                printf("Invalid current player!");
                break;
        }
    }

    /*=========================================*/
    /*=============== Game Loop ===============*/
    /*=========================================*/
    //todo : update totalCardNb in computenextplayer (and change func name), fix currState when card is LOCO, change vmoveData->drawCard = (vboardState->card)[0] to vcard = (vboardState->card)[0]; vmoveData->drawCard = vcard;, free result messages
    while ((vmoveResult->state == NORMAL_MOVE) && (nmax < 100)) {
        SERVERASSERT(printBoard())

        /*=================================================*/
        /*=============== Action processing ===============*/
        /*=================================================*/
        switch(totalCardNb) {
            case 0:
                vaction = DRAW_CARD;
                vmoveData->drawCard = ((vmatch->faceUpCards)->card)[0];
                break;
            default:
                vaction = DRAW_BLIND_CARD;
                break;
        }
        vmoveData->action = vaction;

        /*=================================================*/
        /*=============== Action exchanging ===============*/
        /*=================================================*/
        switch(vmatch->currPlayer) {
            case(ME):
                sendMove(vmoveData,vmoveResult);
                ComputeNextPlayer(vmoveData, &vcurrState, &(vmatch->currPlayer), &totalCardNb);
                UPDATEVISIBLECARD()
                getBoardState((vmatch->faceUpCards));
                
                sendMove(vmoveData,vmoveResult);
                UPDATEVISIBLECARD()
                ComputeNextPlayer(vmoveData, &vcurrState, &(vmatch->currPlayer), &totalCardNb);
                getBoardState( (vmatch->faceUpCards));
                break;
            case(OPPS):
                getMove(vmoveData,vmoveResult);
                //UPDATEVISIBLECARD()
                getBoardState((vmatch->faceUpCards));
                ComputeNextPlayer(vmoveData, &vcurrState, &(vmatch->currPlayer), &totalCardNb);
                if ((vcurrState == 3) || (vcurrState == 5)) {
                    getMove(vmoveData,vmoveResult);
                    //UPDATEVISIBLECARD()
                    getBoardState((vmatch->faceUpCards));
                    ComputeNextPlayer(vmoveData, &vcurrState, &(vmatch->currPlayer), &totalCardNb);
                }
                //getBoardState( vboardState);
                break;
            default:
                printf("Invalid current player!");
                break;
        }
        nmax++;
    }
    }
    SERVERASSERT(quitGame())


    /*=============== Freeing memory ===============*/
    FREE(vmoveResult);
    FREE(vmoveData);
    FREE(vmatch->faceUpCards);
    FREE((char*)vgameData->gameName);
    FREE((int*)vgameData->trackData);
    FREE(vgameData);
    return EXIT_SUCCESS;
}