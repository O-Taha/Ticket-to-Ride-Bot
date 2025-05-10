#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <stdint.h>
#include <limits.h>
#include "clientAPI.h"
#include "ticketToRide.h"       // Handles servers and gameplay aspects
                                // Specific to T2R

/*=============== Macros ===============*/
#define SERVERASSERT(result) assert(result == ALL_GOOD);
#define FREE(ptr) if (ptr) free(ptr);
#define UPDATEVISIBLECARD() vmoveData->drawCard = (vmatch->faceUpCards->card)[0];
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
// 2 objectives minimum when starting, 1 during the game
// ACCESSING A UNION FIELD THROUGH A MACRO WILL OBVIOUSLY F* UP YOUR VALUES
        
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
} Player;

typedef struct {
    int currPlayer;
    int player;                 // '0' = ME, '1' = OPPS
    BoardState* faceUpCards;
    GameBoard board;            // Data about the map
    Player** players;           // Holds pointers to both players 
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

/*
Initializes a symmetric 2D array of road pointers for the cities.
Unconnected cities have NULL pointers.
*/
void allocnInitRoadStruct(int size, GameBoard* gameBoard) {
    
    /*
    Road*** : 2D array of road pointers
    Road**  : a row of the array
    Road*   : an element (road pointer)
    */

    Road*** matrix = malloc(size*sizeof(Road**));  // Looks like I'm finally
                                                        // a three-star programmer... :(
                                                        // https://wiki.c2.com/?ThreeStarProgrammer

    for (int i = 0 ; i < size ; i++) {
        matrix[i] = (Road**)malloc(size*sizeof(Road*));
        for (int j = 0 ; j < size ; j++) {
            matrix[i][j] = NULL; // "calloc to make pointers set to NULL is useless because it's not 
                                // guaranteed by the standard that all-bits-zero == NULL." – Alok Singhal
                                // https://stackoverflow.com/questions/2256220/calloc-usefulness-of-zeroing-out-memory   
        }
    }

    for (int i = 0 ; i < gameBoard->roadNb ; i++) {
        matrix[((gameBoard->roadArray)[i]).city1][((gameBoard->roadArray)[i]).city2] = (gameBoard->roadArray)+i;
        matrix[((gameBoard->roadArray)[i]).city2][((gameBoard->roadArray)[i]).city1] = (gameBoard->roadArray)+i;
    }

    gameBoard->roadStruct = matrix;
}


void InitGameBoard(GameBoard* gameBoard, GameData* gameData) {
    gameBoard->cityNb = gameData->nbCities;
    gameBoard->roadNb = gameData->nbTracks;
    gameBoard->roadArray = malloc((gameData->nbTracks) * sizeof(Road));
    gameBoard->d = malloc((gameData->nbCities) * sizeof(int));
    gameBoard->prec = malloc((gameData->nbCities) * sizeof(int));
    gameBoard->path = malloc(1); // Temporary allocation to allow for later, correctly-sized, reallocations
    gameBoard->roadPath = malloc(1); // Temporary allocation to allow for later, correctly-sized, reallocations

    for (int i = 0 ; i < gameData->nbTracks ; i++) {
        int base = i * 5;
        ((gameBoard->roadArray)[i]).city1   = (gameData->trackData)[base];
        ((gameBoard->roadArray)[i]).city2   = (gameData->trackData)[base + 1];
        ((gameBoard->roadArray)[i]).len     = (gameData->trackData)[base + 2];
        ((gameBoard->roadArray)[i]).color   = (gameData->trackData)[base + 3];
        ((gameBoard->roadArray)[i]).color2  = (gameData->trackData)[base + 4];
        ((gameBoard->roadArray)[i]).takenBy = -1;
    }
    allocnInitRoadStruct(gameData->nbCities, gameBoard);
}

void InitPlayer(Player* player, int is, GameData* gameData) {
    player->is      = is;
    player->wagonNb = 45;
    player->cardNb  = 4;
    player->objNb   = 0;
    for (int i = 0 ; i < 9 ; i++) {player->cardHand[i] = 0;}
    if (is == ME) for (int i = 0 ; i < 4 ; i++) {player->cardHand[(gameData->cards[i])-1]++;} // To take into account the 4 inital cards
    for (int i = 0 ; i < MAXOBJECTIVE ; i++) {
        player->obj[i].from = -1;
        player->obj[i].to = -1;
        player->obj[i].score = -1;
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
    char* colorNames[] = {"PURPLE", "WHITE", "BLUE", "YELLOW", "ORANGE", "BLACK", "RED", "GREEN", "LOCOMOTIVE"};
    printf("Player Info:\n");
    printf("==== %s ====\n", (player->is == ME)? "Me!" : "Opponent!");
    printf("    - Wagons: %d - Cards: %d\n", player->wagonNb, player->cardNb);
    printf("- Objectives (%d):\n", player->objNb);
    if (player->is == ME && player->objNb) {
        for (int i = 0 ; i < MAXOBJECTIVE ; i++) {
            if (player->obj[i].score == -1) continue;
                printf("    - From %d to %d — Score: %d",
                    player->obj[i].from,
                    player->obj[i].to,
                    player->obj[i].score);
            }
        printf("\n- Hand:\n");
        for (int i = 1 ; i <= 9 ; i++) {  // From PURPLE to LOCOMOTIVE
            printf("    - %s (%d): %d", colorNames[i-1], i, player->cardHand[i - 1]);
        }
    }
    printf("\n\n");
}

void dispGameBoard(GameBoard* gameBoard) {
    printf("Game Board:\n");
    printf("- Cities: %d\n", gameBoard->cityNb);
    printf("- Roads (%d):\n", gameBoard->roadNb);
    char* roadOwners[] = {"Me !", "Opponent...", "--"};
    for (int i = 0; i < gameBoard->roadNb; i++) {
        Road r = gameBoard->roadArray[i];
        char* owner = (r.takenBy == ME || r.takenBy == OPPS)? roadOwners[r.takenBy] : roadOwners[2];

        printf("  - %d <-> %d | Length: %d | Color1: %d | Color2: %d | Taken by: %s\n",
               r.city1, r.city2, r.len, r.color, r.color2, owner);
    }
    printf("\n");
    printf("Road Structure:\n");
    for (int i = 0; i < gameBoard->cityNb; i++) {
        for (int j = 0; j < gameBoard->cityNb; j++) {
            if (gameBoard->roadStruct == NULL) {
                printf("Warning: roadStruct is NULL!\n");
                continue;
            }
            Road* road = gameBoard->roadStruct[i][j];
            if (road != NULL) {
                printf("[%2d -> %2d] l:%d c:%d\t", i, j, road->len, road->color);
                if (road->color2 != 0) {
                    printf("/%d", road->color2);
                }
                printf(" | ");
            } 
            else {
                printf("[   --   ] \t\t |  ");
            }
        }
        printf("\n");
    }
}

void dispMatch(Match* match) {
    printf("======= MATCH STATUS =======\n");
    printf("- Current Player: %s\n", match->currPlayer == ME ? "ME" : "OPPONENT");
    printf("- I am player: %d\n", match->player);

    dispGameBoard(&(match->board));

    dispPlayer(match->players[ME]);
    dispPlayer(match->players[OPPS]);
}

void queryUserAction(MoveData* moveData, GameBoard* gameBoard, MoveResult* moveResult) {
    // Expected behaviour :
    // Before every sendMove :
    // Print query message
    printf("Enter your next move, m'lady :\n");
    Action action; 
        // scanf the action
    do {
        printf("[Valid actions]:\n[1] CLAIM_ROUTE       \t   // Claim a route between two cities\n[2] DRAW_BLIND_CARD       \t   // Draw a card from the deck\n[3] DRAW_CARD             \t   // Draw a card from the visible cards\n[4] DRAW_OBJECTIVES       \t   // Draw 3 objectives\n[5] CHOOSE_OBJECTIVES \t   // Choose 1 to 3 objectives\n");
        SCANF(action)
    } while ((action > 5) || (action < 1));
    moveData->action = action;

    switch (action) {
        case 1:
            printf("From which city?\n");
            ClaimRouteMove claimRouteMove;
            for (int i = 0 ; i < gameBoard->cityNb ; i++) {printf("(%d) - ", i); printCity(i); printf("\n");}
            SCANF(claimRouteMove.from)
            printf("To?\n");
            SCANF(claimRouteMove.to)
            printf("Which color?\n");
            SCANF(claimRouteMove.color)
            printf("How much locomotives?\n");
            SCANF(claimRouteMove.nbLocomotives)
            moveData->claimRoute = claimRouteMove;
            break;

        case 3:
            printf("Which color?\n");
            SCANF(moveData->drawCard)
            break;

        case 5:
            printf("Which objective?\n");
            for (int i = 0 ; i < gameBoard->cityNb ; i++) {printf("(%d) - ", i); printCity(i); printf("\n\n");}
            int objectiveBool;
            for (int i = 0 ; i < 3 ; i++) {
                printf("Objective %d?\n", i+1);
                printf("from (%d) to (%d) [%d points]\n> [1] or [0]?\n", moveResult->objectives[i].from, moveResult->objectives[i].to, moveResult->objectives[i].score);
                SCANF(objectiveBool)
                moveData->chooseObjectives[i] = (objectiveBool != 0);
            }
            break;

        default:
            break;
    }
}

int shortestDistance(int* d, bool visited[], int N) {
    int min = INT_MAX;
    int indexMin = -1;

    for (int i = 0 ; i < N ; i++) {
        if (!visited[i] && d[i]<min) {
            min = d[i];
            indexMin = i;
        }
    }
    return indexMin;
}

void computeDijkstra(int src, int dest, GameBoard* gameBoard, int* d, int* prec) {
    int N = gameBoard->cityNb;
    // int* d = gameBoard->d; Function is now generalised
    Road*** g = gameBoard->roadStruct;
    bool visited[N];
    int currCity = src;
    //Init
    for (int i = 0 ; i < N ; i++) {
        d[i] = INT_MAX;
        visited[i] = false;
        prec[i] = -1;
    }
    d[src] = 0;

    while (currCity != dest) {
        currCity = shortestDistance(d, visited, N);
        if (currCity == -1) break; // every city is visited
        visited[currCity] = true;
        for (int v = 0 ; v < N ; v++) {
            if (!visited[v] && g[currCity][v] != NULL && g[currCity][v]->takenBy != OPPS) {
                int roadLen = (g[currCity][v]->takenBy == ME) ? 0 : g[currCity][v]->len;
                if (d[currCity] + roadLen < d[v]) {
                    d[v] = d[currCity] + roadLen;
                    prec[v] = currCity;
                }
            }
        }
    }
}

// Displays and updates the computed path array
void dispnUpdDijkstraPath(int src, int dest, GameBoard* gameBoard, int* prec, int** path, bool display) { // int** path to reallocate path and not its local copy
    /* Previous recursive version provoking a null roadstruct 
        Inputs <- (int src, int dest, GameBoard* gameBoard, bool display, int i)
    if (gameBoard->prec[dest] == -1 && src != dest) {
        printf("No data for city %d => city %d.\n", src, dest);
        return;
    }
    if (src == dest) {
        gameBoard->path[i] = src;
        if (display) printf("city %d", src);
        return;
    }
    else {
        i--;
        dispnUpdDijkstraPath(src, gameBoard->prec[dest], gameBoard, display, i);
        gameBoard->path[i] = dest;
        if (display) printf("=> city %d", dest);
    }*/

    if (prec[dest] == -1 && src != dest) {
        printf("No data for city %d => city %d.\n", src, dest);
        return;
    }
    
    int tempPath[gameBoard->cityNb];
    int i = 0;
    while (dest != src) {
        tempPath[i++] = dest;
        dest = prec[dest];
    }
    
    tempPath[i++] = src; // At this point, i = Number of cities in the path (!= path length !!!)
    if ((*path) == gameBoard->path) {
        gameBoard->path = (int *)realloc(gameBoard->path, sizeof(int) * (i+1));
        (*path) = gameBoard->path;
    }
    else if ((*path) == NULL) { // https://stackoverflow.com/questions/12134315/realloc-on-null-valued-or-undefined-pointer
        (*path) = (int *)realloc((*path), sizeof(int) * (i+1));
    }
    for (int j = 0; j < i; j++) {
        (*path)[j+1] = tempPath[i - j - 1];
        if (display) {
            if (j == 0) printf("city %d", (*path)[j+1]);
            else printf(" => city %d", (*path)[j+1]);
        }
    }
    (*path)[0] = i;//Len(path[])- 1 (i.e. Number of cities) is held at its start
    
    if (display) printf("\n");
}   

// Wrapper for all things Dijkstra : expects either VALID static/allocated arrays or will REALLOCATE gameBoard ones
void getDijkstraPath(int src, int dest, GameBoard* gameBoard, int* d, int* prec, int** path) {
    computeDijkstra(src, dest, gameBoard, d, prec);
    dispnUpdDijkstraPath(src, dest, gameBoard, prec, path, true);
}

// Updates the cardNb and array accordingly (true = Remove)
void addRemoveCard(Player* player, CardColor color, bool remove) {
    int incr = (remove)? -1 : 1;
    (player->cardNb) += incr;
    if (player->is == ME) (player->cardHand[color - 1]) += incr;
}

void pathToRoadPath(GameBoard* gameBoard, int* cityPath, Road** roadPath) {
    if (roadPath == gameBoard->roadPath) {
        gameBoard->roadPath = (Road**)realloc(gameBoard->roadPath, sizeof(Road*) * (cityPath[0]-1));
        roadPath = gameBoard->roadPath;
    }
    for (int i = 1 ; i < cityPath[0] ; i++) {
        int from = cityPath[i];
        int to = cityPath[i+1];
        roadPath[i-1] = gameBoard->roadStruct[from][to];
        //printf("(%d -> %d)", roadPath[i-1]->city1, roadPath[i-1]->city2);
    }
}

// Checks and removes completed objectives
void updateObjectives(Player* player, GameBoard* gameBoard) {
    if (player->is == ME) {
        for (Objective* obj = player->obj ; obj < player->obj+player->objNb ; obj++) {   // Used to only like High-level languages but figuring out I can do stuff like this in C just blew me away
            bool achieved = true;
            // Get the list of roads for the objective
            int d[gameBoard->cityNb];
            int prec[gameBoard->cityNb];
            int* path = NULL; //Size is unknown, the function will reallocate path : /!\ Don't forget to free 
            getDijkstraPath(obj->from, obj->to, gameBoard, d, prec, &path);
            Road** roadPath = (Road**)malloc(sizeof(Road*) * (path[0]-1));
            pathToRoadPath(gameBoard, path, roadPath);
            // Check if roads are taken
            for (Road** road = roadPath ; road < roadPath+path[0]-1 ; road++) {
                if ((*road)->takenBy != player->is) {
                    achieved = false;
                    break; // If the road isn't taken, or is, by the opponent, the objective isn't achieved
                }
            }
            free(path);
            free(roadPath);

            if (achieved) {
                obj->from = -1;
                obj->to = -1;
                obj->score = -1;
                player->objNb--;
            }

        }
    }
}

// /!\ Call right after send/getMove to process the right union fields
void updateMatch(Match* match, MoveData* moveData, MoveResult* moveResult) { 
    int* currPlayer = &(match->currPlayer);
    Action playedAction = moveData->action;
    Player* player = (*currPlayer == ME)? SELF : OPPONENT;

    switch(playedAction) {

        case CLAIM_ROUTE:;
            //Fetching road data
            int c1 = moveData->claimRoute.from;
            int c2 = moveData->claimRoute.to;
            int len = (match->board.roadStruct[c1][c2])->len;
            //Updating Cards & Wagons
            if (moveResult->state != LOSING_MOVE) {
                for (int i = 0 ; i < len - moveData->claimRoute.nbLocomotives ; i++) {
                    addRemoveCard(player,  moveData->claimRoute.color, true);
                    (player->wagonNb)--;
                }
                for (int i = 0 ; i < moveData->claimRoute.nbLocomotives ; i++) {
                    addRemoveCard(player, LOCOMOTIVE, true);
                    (player->wagonNb)--;
                }
            }
            //Reserve the road
            (match->board.roadStruct[c1][c2])->takenBy = player->is;
            //(match->board.roadStruct[c2][c1])->taken = true; Unecessary since it points to the same road
            updateObjectives(player, &(match->board));
        break;

        case DRAW_BLIND_CARD: 
            addRemoveCard(player, moveResult->card, false);    
        break;
            
        case DRAW_CARD: // The condition ensures the card exists
            if (moveResult->state != LOSING_MOVE) addRemoveCard(player, moveData->drawCard, false);    
        break;
            
        case DRAW_OBJECTIVES:
            if (player->objNb >= MAXOBJECTIVE) printf("Objective limit reached!\n");
        break;
        
        case CHOOSE_OBJECTIVES:;
            int initialObjNb = player->objNb;
            for (int i = 0 ; i < 3 ; i++) { 
                if (moveData->chooseObjectives[i]) { // Choosen objectives are added
                    if (player->is == ME) player->obj[player->objNb] = moveResult->objectives[i];
                    player->objNb++;
                }
            }
            if (initialObjNb == player->objNb) printf("ILLEGAL MOVE");
        break;

        default:
            printf("Invalid Action?!");
        break;
        
 
    }
}

int main() ///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
{
    DEBUG_LEVEL = MESSAGE; // Needs to be in a function 
    // (Only declarations are possible outside functions; and extern vars are already declared/initialised)
    
    /*

▄▖          ▗ ▘      ▗     ▄▖          
▌ ▛▌▛▌▛▌█▌▛▘▜▘▌▛▌▛▌  ▜▘▛▌  ▚ █▌▛▘▌▌█▌▛▘
▙▖▙▌▌▌▌▌▙▖▙▖▐▖▌▙▌▌▌  ▐▖▙▌  ▄▌▙▖▌ ▚▘▙▖▌ 
                                       

*/

    char vgameSettings[100] = "TRAINING PLAY_RANDOM timeout=1000 seed=101 map=small"; 
    GameData* vgameData = malloc(sizeof(GameData));
    
    SERVERASSERT(connectToCGS("82.29.170.160", 15001, "Tester"))//https://cgs.valentin-lelievre.com/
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
    //Action vaction;                           // Holds the action we'll send
    
    InitGameBoard(vgameBoard, vgameData);
    InitPlayer(me, ME, vgameData);
    InitPlayer(opps, OPPS, vgameData);
    initMatch(vmatch, vgameData, vgameBoard, me, opps);
    
    dispMatch(vmatch);
    CurrState vcurrState = (vmatch->currPlayer == ME)? IPLAY : OPLAY; // Tells who plays and how (a card? an objective? once or twice?)
    
    MoveData* vmoveData = malloc(sizeof(MoveData));
    MoveResult* vmoveResult = malloc(sizeof(MoveResult));

    uint8_t totalCardNb = 110;
    uint8_t nmax = 0;                                   // To avoid infinite loops and reach quitGame()
    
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
                ComputeNextPlayer(vmoveData, &vcurrState, &(vmatch->currPlayer), &totalCardNb);

                vmoveData->action = CHOOSE_OBJECTIVES; 
                vmoveData->chooseObjectives[0] = false;
                vmoveData->chooseObjectives[1] = true;
                vmoveData->chooseObjectives[2] = true;
                sendMove(vmoveData,vmoveResult);
                updateMatch(vmatch, vmoveData, vmoveResult);
                ComputeNextPlayer(vmoveData, &vcurrState, &(vmatch->currPlayer), &totalCardNb);
                break;
            case(OPPS):
                getMove(vmoveData, vmoveResult);
                updateMatch(vmatch, vmoveData, vmoveResult);
                ComputeNextPlayer(vmoveData, &vcurrState, &(vmatch->currPlayer), &totalCardNb);
                getMove(vmoveData, vmoveResult);
                updateMatch(vmatch, vmoveData, vmoveResult);
                ComputeNextPlayer(vmoveData, &vcurrState, &(vmatch->currPlayer), &totalCardNb);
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
    //TODO : fix currState when card is LOCO, change vmoveData->drawCard = (vboardState->card)[0] to vcard = (vboardState->card)[0]; vmoveData->drawCard = vcard;, free result messages
    while ((vmoveResult->state == NORMAL_MOVE) && (nmax < 100)) {
        printf("\n[Turn n°%d]============================================================================================================================================================\n\n\n", nmax);
        SERVERASSERT(printBoard())
        dispGameBoard(vgameBoard);

        getDijkstraPath(0, 7, vgameBoard, vgameBoard->d, vgameBoard->prec, &vgameBoard->path);
        for (int i = 0 ; i <= vgameBoard->path[0] ; i++) printf("\t%d", vgameBoard->path[i]);
        pathToRoadPath(vgameBoard, vgameBoard->path, vgameBoard->roadPath);

        /*

▄▖  ▗ ▘                    ▘    
▌▌▛▘▜▘▌▛▌▛▌  ▛▌▛▘▛▌▛▘█▌▛▘▛▘▌▛▌▛▌
▛▌▙▖▐▖▌▙▌▌▌  ▙▌▌ ▙▌▙▖▙▖▄▌▄▌▌▌▌▙▌
             ▌                ▄▌

*/

        // switch(totalCardNb) {
        //     case 0:
        //         vaction = DRAW_CARD;
        //         vmoveData->drawCard = ((vmatch->faceUpCards)->card)[0];
        //         break;
        //     default:
        //         vaction = DRAW_BLIND_CARD;
        //         break;
        // }
        // vmoveData->action = vaction;

        /*

▄▖  ▗ ▘            ▌       ▘    
▌▌▛▘▜▘▌▛▌▛▌  █▌▚▘▛▘▛▌▀▌▛▌▛▌▌▛▌▛▌
▛▌▙▖▐▖▌▙▌▌▌  ▙▖▞▖▙▖▌▌█▌▌▌▙▌▌▌▌▙▌
                         ▄▌   ▄▌

*/
        switch(vmatch->currPlayer) {
            case(ME):
                getBoardState((vmatch->faceUpCards));
                queryUserAction(vmoveData, vgameBoard, vmoveResult);
                sendMove(vmoveData,vmoveResult);
                updateMatch(vmatch, vmoveData, vmoveResult);
                dispPlayer(me);
                ComputeNextPlayer(vmoveData, &vcurrState, &(vmatch->currPlayer), &totalCardNb);
                //UPDATEVISIBLECARD()
                if ((vcurrState == 2) || (vcurrState == 4)) {
                    queryUserAction(vmoveData, vgameBoard, vmoveResult);
                    sendMove(vmoveData,vmoveResult);
                    updateMatch(vmatch, vmoveData, vmoveResult);
                    dispPlayer(me);
                    ComputeNextPlayer(vmoveData, &vcurrState, &(vmatch->currPlayer), &totalCardNb);
                    getBoardState( (vmatch->faceUpCards));
                    //UPDATEVISIBLECARD()
                }
                break;

            case(OPPS):
                getMove(vmoveData,vmoveResult);
                updateMatch(vmatch, vmoveData, vmoveResult);
                ComputeNextPlayer(vmoveData, &vcurrState, &(vmatch->currPlayer), &totalCardNb);
                dispPlayer(opps);
                //UPDATEVISIBLECARD()
                getBoardState((vmatch->faceUpCards));
                if ((vcurrState == 3) || (vcurrState == 5)) {
                    getMove(vmoveData,vmoveResult);
                    updateMatch(vmatch, vmoveData, vmoveResult);
                    ComputeNextPlayer(vmoveData, &vcurrState, &(vmatch->currPlayer), &totalCardNb);
                    dispPlayer(opps);
                    //UPDATEVISIBLECARD()
                    getBoardState((vmatch->faceUpCards));
                }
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