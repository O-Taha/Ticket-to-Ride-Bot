#ifndef MATCH
#define MATCH

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <stdint.h>
#include <limits.h>
#include "clientAPI.h"
#include "ticketToRide.h"       // Handles servers and gameplay aspects
                                        // Specific to T2R
#include "macros.h"

typedef enum {
    IPLAY,
    OPLAY,
    IREPLAYC,
    OREPLAYC,
    IREPLAYO,
    OREPLAYO
} CurrState;

typedef enum {
    START,
    DRAW_OBJ,
    CHECK_PATHS,
    CLAIM_ROAD,
    DRAW,
    DRAW_BLIND
} ActionProc;

typedef struct{
    int city1;
    int city2;
    int len;
    CardColor color;
    CardColor color2;
    int takenBy;
} Road;

typedef struct {
    int cityNb;
    int roadNb;
    Road* roadArray;
    /*
    Road*** : 2D array of road pointers
    Road**  : a row of the array
    Road*   : an element (road pointer)
    */
    Road*** roadStruct; 
    int* d;    // Dijkstra array : shortest distance btwn src and other cities
    int* prec; // Dijkstra array : prec[i] gives the predecessor to city i
    int* path; // Dijkstra array : holds the computed path
    Road** roadPath; // Dijkstra array : list of roads
} GameBoard;

typedef struct {
    int is;
    int wagonNb;
    int cardNb;
    int objNb;
    // Can't be filled for OPPS (Garbage data) ; index = color
    CardColor cardHand[9];
    // Can't be filled for OPPS (Garbage data)
    Objective obj[MAXOBJECTIVE];     
    int remainingCards; // Remaining cards to draw
    int remainingObj;   // Remaining objectives to draw
} Player;

typedef struct {
    int currPlayer;
    int player;                 // '0' = ME, '1' = OPPS
    BoardState* faceUpCards;
    GameBoard board;            // Data about the map
    Player** players;           // Holds pointers to both players
    CurrState currState;
} Match;


// Updates the current state and computes the next player
void computeNextPlayer(Match* match, MoveData* moveData, CurrState* currState, int* currPlayer, uint8_t* totalCardNb);
/* Outputs the processed action and ensures moveData is filled accordingly 
(e.g. Both actionProc will be CLAIM_ROAD and moveData CLAIM_ROUTE at the end of the func i.e. Mealy machine) */
CardColor getMaxColor(CardColor hand[9]);
bool claimRoad(Road* road, Player* player, MoveData* moveData, ActionProc* actionProc);
bool claimAnyRoad(Match* match, GameBoard* gameBoard, MoveData* moveData, ActionProc* actionProc);
void computeNextMove(Match* match, MoveData* moveData, ActionProc* actionProc, GameBoard* gameBoard);
void queryUserAction(MoveData* moveData, GameBoard* gameBoard, MoveResult* moveResult);

/*
Initializes a symmetric 2D array of road pointers for the cities.
Unconnected cities have NULL pointers.
*/
void allocnInitRoadStruct(int size, GameBoard* gameBoard);
void freeRoadStruct(int size, GameBoard* gameBoard);
void freeGameBoard(GameBoard* gameBoard);
void InitGameBoard(GameBoard* gameBoard, GameData* gameData);
void InitPlayer(Player* player, int is, GameData* gameData);
void initMatch(Match* match, GameData* gameData,GameBoard* gameBoard, Player* self, Player* opponent);
void dispPlayer(Player* player);
void dispGameBoard(GameBoard* gameBoard);
void dispMatch(Match* match);
// Updates the cardNb and array accordingly (true = Remove)
void addRemoveCard(Player* player, CardColor color, bool remove);
void removeEmptyObjectives(Player* player, int initialObjNb);
// Checks and removes completed objectives
void updateObjectives(Player* player, GameBoard* gameBoard);
// /!\ Call right after send/getMove to process the right union fields
void updateMatch(Match* match, MoveData* moveData, MoveResult* moveResult);

#endif
