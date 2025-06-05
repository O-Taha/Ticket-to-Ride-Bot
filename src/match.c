#include "headers/match.h"
#include "headers/dijkstra.h"
#include "headers/macros.h"
#include "headers/ticketToRide.h"


// Updates the current state and computes the next player
void computeNextPlayer(Match* match, MoveData* moveData, CurrState* currState, int* currPlayer, uint8_t* totalCardNb) {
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
            getBoardState((match->faceUpCards));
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

CardColor getMaxColor(CardColor hand[9]) {
    int maxColorNb = hand[0];
    CardColor maxColor = 0;
    for (unsigned char i = 0 ; i < 8 ; i++) { // We exclude locomotives
        if (hand[i] >= maxColorNb) { // The = ensures we enter the condition and increment i at least one time
            maxColorNb = hand[i];
            maxColor = i+1;
        }
    }
    return maxColor;
}

bool claimRoad(Road* road, Player* player, MoveData* moveData, ActionProc* actionProc) {
    if (road->takenBy == -1) {
        CardColor color = (road->color == LOCOMOTIVE)? getMaxColor(player->cardHand) : road->color; // All these local variables could've
                                                                                                        // been passed as parameters to avoid
                                                                                                        // recalculating them
        int len = road->len;
        int availableCards = player->cardHand[color-1];
        int locoNb = player->cardHand[LOCOMOTIVE-1];

        int deficit = len - availableCards;
        int neededLocos = (deficit > 0) ? deficit : 0;

        if (locoNb >= neededLocos && player->wagonNb >= len){
            moveData->action = CLAIM_ROUTE;
            moveData->claimRoute.from          = road->city1;
            moveData->claimRoute.to            = road->city2;
            moveData->claimRoute.color         = color;
            moveData->claimRoute.nbLocomotives = neededLocos;
            *actionProc = CLAIM_ROAD;
            return true;
        }
    }
    return false;
}

// A.K.A lastResort()
bool claimAnyRoad(Match* match, GameBoard* gameBoard, MoveData* moveData, ActionProc* actionProc) {
    Player* player = SELF;
    for (Road* road = gameBoard->roadArray ;  road < gameBoard->roadArray + gameBoard->roadNb ; road++) {
        if (road->len >= 3){
            if (claimRoad(road, player, moveData, actionProc)) return true;
        }
    }
    for (Road* road = gameBoard->roadArray ;  road < gameBoard->roadArray + gameBoard->roadNb ; road++) {
        if (claimRoad(road, player, moveData, actionProc)) return true;

    }
    return false;
}

/* Outputs the processed action and ensures moveData is filled accordingly 
(e.g. Both actionProc will be CLAIM_ROAD and moveData CLAIM_ROUTE at the end of the func i.e. Mealy machine) */
void computeNextMove(Match* match, MoveData* moveData, ActionProc* actionProc, GameBoard* gameBoard) {
    // POV: https://youtube.com/shorts/HBmJeqltW8U?si=G2uiKtzYx37yU6ag
    Player* player = SELF;
    int d[gameBoard->cityNb];
    int prec[gameBoard->cityNb];
    moveData->action = -1; // Ensures we get a bug if never reaffected
    ActionProc initialActionProc = *actionProc;
    if (*actionProc == CLAIM_ROAD || *actionProc == DRAW || *actionProc == DRAW_BLIND || *actionProc == START) *actionProc = CHECK_PATHS;
    
    switch(*actionProc) {
        /*case START:
            if (player->objNb == 0) { // Serves no purpose since we have to pick an objective before starting
                *actionProc = DRAW_OBJ;
                moveData->action = DRAW_OBJECTIVES;
            }
            else *actionProc = CHECK_PATHS;
        break;*/
        
        case CHECK_PATHS:
            // "a `draw card` or `draw blind card` must be followed by a `draw card` or `draw blind card`"
            if ((initialActionProc == DRAW || initialActionProc == DRAW_BLIND) && (((match->currState) == 2) || ((match->currState) == 4))) {
                moveData->action = DRAW_BLIND_CARD;
                *actionProc = DRAW_BLIND;
                break;
            }
            if (player->objNb == 0) {
                *actionProc = DRAW_OBJ;
                moveData->action = DRAW_OBJECTIVES;
                break;
            }
            // We check all our objectives
            // if we have enough for a road, we stop checking and claim it
            bool claimable = false;
            for (Objective* obj = player->obj ; obj < player->obj+player->objNb ; obj++) {

                int* path = NULL; //Size is unknown, the function will reallocate path : /!\ Don't forget to free 
                getDijkstraPath(obj->from, obj->to, gameBoard, d, prec, &path);
                Road** roadPath = (Road**)malloc(sizeof(Road*) * (path[0]-1));
                pathToRoadPath(gameBoard, path, roadPath);

                // Checks and claims any road if possible
                for (Road** road = roadPath ; (road < roadPath+path[0]-1) && (!(claimable = claimRoad(*road, player, moveData, actionProc))) ; road++) {} // Went from 2 loops and a dozen if statements to a single (unreadable) for loop :)
                free(path);
                free(roadPath);
                if (claimable) break;
            }

            if (!claimable) {
                if (!claimAnyRoad(match, gameBoard, moveData, actionProc)){// As a last resort...

                    int locoNb = player->cardHand[LOCOMOTIVE-1];
                    bool available = false; // Tells us if a desired face-up card is available 

                    // Get the list of roads for the objective
                    for (Objective* obj = player->obj ; obj < player->obj+player->objNb ; obj++) {

                        int* path = NULL; //Size is unknown, the function will reallocate path : /!\ Don't forget to free 
                        getDijkstraPath(obj->from, obj->to, gameBoard, d, prec, &path);
                        Road** roadPath = (Road**)malloc(sizeof(Road*) * (path[0]-1));
                        pathToRoadPath(gameBoard, path, roadPath);

                        // Check if any road has available face-up cards
                        for (Road** road = roadPath ; road < roadPath+path[0]-1 ; road++) {
                            if ((*road)->takenBy == -1) {
                                CardColor color = ((*road)->color == LOCOMOTIVE)? getMaxColor(player->cardHand) : (*road)->color;
                                int availableCards = player->cardHand[color-1];
                                if ((*road)->len > (availableCards + locoNb)) {    
                                    for (CardColor* card = match->faceUpCards->card ; card < match->faceUpCards->card + 5 ; card++) {  
                                        // Scans for face-up cards                
                                        if ((*card) == color) {
                                            available = true;
                                            moveData->action = DRAW_CARD;
                                            moveData->drawCard = color;
                                            *actionProc = DRAW;
                                            break;
                                        }
                                    }
                                    if (available) break;
                                }
                                
                            }
                        }
                        free(path);
                        free(roadPath);
                        if (available) break;
                    }
                    
                    if (!available) {
                        moveData->action = DRAW_BLIND_CARD;
                        *actionProc = DRAW_BLIND;
                    }
            }
            }
        break;

        case DRAW_OBJ:
            if (player->remainingObj > 0) {
                moveData->action = CHOOSE_OBJECTIVES;
                moveData->chooseObjectives[0] = true;
                moveData->chooseObjectives[1] = true;
                moveData->chooseObjectives[2] = false;
                printf("Action Data = [%d %d %d]\n", (moveData->chooseObjectives[0])? 1: 0,(moveData->chooseObjectives[1])? 1: 0,(moveData->chooseObjectives[2])? 1: 0);
            }
            *actionProc = CHECK_PATHS;
        break;

        /* Never reached...
        case CLAIM_ROAD: 
            *actionProc = CHECK_PATHS;
        break;

        case DRAW:
            *actionProc = CHECK_PATHS;
        break;
        
        case DRAW_BLIND:
            *actionProc = CHECK_PATHS;
        break;
        */

        default: // Allows for a first function call which will precede the first one in the game loop
            *actionProc = START;
        break;
    }
    char* actionNames[11] = {"CLAIM_ROUTE", "DRAW_BLIND_CARD", "DRAW_CARD", "DRAW_OBJECTIVES", "CHOOSE_OBJECTIVES", "START", "DRAW_OBJ", "CHECK_PATHS", "CLAIM_ROAD", "DRAW", "DRAW_BLIND"};
    printf("\nACTION = %s\nACTIONPROC = %s\n", (moveData->action == -1)? "INVALID!?" : actionNames[moveData->action-1], actionNames[*actionProc+5]);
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

void freeRoadStruct(int size, GameBoard* gameBoard) {
    for (int i = 0 ; i < size ; i++) {
        FREE(gameBoard->roadStruct[i])
    }
    FREE(gameBoard->roadStruct)
}

void freeGameBoard(GameBoard* gameBoard) {
    if (!gameBoard) return;

    if (gameBoard->roadStruct) {
        for (int i = 0; i < gameBoard->cityNb; i++) {
            FREE(gameBoard->roadStruct[i]);
        }
        FREE(gameBoard->roadStruct);
    }

    FREE(gameBoard->roadArray);
    FREE(gameBoard->d);
    FREE(gameBoard->prec);
    FREE(gameBoard->path);
    FREE(gameBoard->roadPath);

    FREE(gameBoard);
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
    player->remainingCards = MAXCARDS;
    player->remainingObj   = MAXOBJECTIVE;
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
    match->currState = (gameData->starter == ME)? IPLAY : OPLAY; // Tells who plays and how (a card? an objective? once or twice?)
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
        printf("\n\n");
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

// Updates the cardNb and array accordingly (true = Remove)
void addRemoveCard(Player* player, CardColor color, bool remove) {
    int incr = (remove)? -1 : 1;
    (player->cardNb) += incr;
    (player->remainingCards)--;
    if (player->is == ME) (player->cardHand[color - 1]) += incr;
}

void removeEmptyObjectives(Player* player, int initialObjNb) {
    for (Objective* obj = player->obj ; obj < player->obj+initialObjNb ; obj++) {
        if (obj->score == -1) { // Necessarily means it's an empty objective
            // Scan until we find the next valid objective
            Objective* cursor = obj;
            while (cursor->score == -1 && cursor < player->obj+initialObjNb) {cursor++;}
            // If we reached the end without encountering a valid objective, we're done
            if (cursor >= player->obj+initialObjNb) return;
            // Put its values in the empty one
            *obj = *cursor;
            // Empty it
            cursor->from = -1;
            cursor->to = -1;
            cursor->score = -1;
        }
    }
}

// Checks and removes completed objectives
void updateObjectives(Player* player, GameBoard* gameBoard) { // Didn't read the part of the PDF about the length of completed objectives being 0 in time, oh well...
    if (player->is == ME) {
        int initialObjNb = player->objNb; // So we don't change loop boundaries during interations
        for (Objective* obj = player->obj ; obj < player->obj+initialObjNb ; obj++) {   // Used to only like High-level languages but figuring out I can do stuff like this in C just blew me away
            bool done = true;

            // Get the list of roads for the objective
            int d[gameBoard->cityNb];
            int prec[gameBoard->cityNb];
            int* path = NULL; //Size is unknown, the function will reallocate path : /!\ Don't forget to free 
            getDijkstraPath(obj->from, obj->to, gameBoard, d, prec, &path);

            if (prec[obj->to] != -1) { // If a path is still available/unblocked
                Road** roadPath = (Road**)malloc(sizeof(Road*) * (path[0]-1));
                pathToRoadPath(gameBoard, path, roadPath);

                // Check if roads are taken
                for (Road** road = roadPath ; road < roadPath+path[0]-1 ; road++) {
                    if ((*road)->takenBy == -1) { //If any road is not taken yet, the objective is kept (until it's not doable anymore)
                        done = false;
                        break; // If the road isn't taken, we're not done with this path
                    }
                }
                free(roadPath);
            }
            // else done = true; Unecessary as it's true by default

            free(path);

            if (done) { // If done stays true after the loop, all its roads are either taken by me or the opponent
                        // either way, we get rid of this objective since nothing can be done anymore and **a new one should be picked**
                obj->from = -1;
                obj->to = -1;
                obj->score = -1;
                player->objNb--;
            }
        }

        // Clean-up of the empty ({-1, -1, -1}) objectives in-between real ones
        removeEmptyObjectives(player, initialObjNb);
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
                    (player->wagonNb)-= len;
                }
                for (int i = 0 ; i < moveData->claimRoute.nbLocomotives ; i++) {
                    addRemoveCard(player, LOCOMOTIVE, true);
                    (player->wagonNb)-= len;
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
            getBoardState(match->faceUpCards);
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
                    player->remainingObj--;
                }
            }
            if (initialObjNb == player->objNb) printf("ILLEGAL MOVE");
        break;

        default:
            printf("Invalid Action?!");
        break;
        
 
    }
}


