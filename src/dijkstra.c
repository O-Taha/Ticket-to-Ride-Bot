#include "headers/dijkstra.h"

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
