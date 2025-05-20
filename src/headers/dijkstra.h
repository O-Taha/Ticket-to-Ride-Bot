#ifndef DIJKSTRA
#define DIJKSTRA

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <stdint.h>
#include <limits.h>
#include "clientAPI.h"
#include "ticketToRide.h"       // Handles servers and gameplay aspects
                                        // Specific to T2R
#include "match.h"

int shortestDistance(int* d, bool visited[], int N);
void computeDijkstra(int src, int dest, GameBoard* gameBoard, int* d, int* prec);
// Displays and updates the computed path array
void dispnUpdDijkstraPath(int src, int dest, GameBoard* gameBoard, int* prec, int** path, bool display); // int** path to reallocate path and not its local copy
// Wrapper for all things Dijkstra : expects either VALID static/allocated arrays or will REALLOCATE gameBoard ones
void getDijkstraPath(int src, int dest, GameBoard* gameBoard, int* d, int* prec, int** path);
void pathToRoadPath(GameBoard* gameBoard, int* cityPath, Road** roadPath);

#endif