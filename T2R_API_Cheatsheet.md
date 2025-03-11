**Ticket to Ride API Cheatsheet**

---

### **1. Connecting to the Server**
- `ResultCode connectToCGS(const char *address, unsigned int port);`
  - Connect to the server using an address and port.

- `ResultCode sendName(const char *name);`
  - Send player's name to the server (max 90 chars).

- `ResultCode sendGameSettings(GameSettings gameSettings, GameData* gameData);`
  - Send game settings and receive game data.

---

### **2. Game Flow Functions**
- `ResultCode getMove(MoveData* moveData, MoveResult* moveResult);`
  - Retrieve opponent's last move and its result.

- `ResultCode sendMove(const MoveData *moveData, MoveResult* moveResult);`
  - Send player's move and get result.

- `ResultCode getBoardState(BoardState* boardState);`
  - Retrieve the current state of the board.

- `ResultCode sendMessage(const char *message);`
  - Send a message to the opponent (max 256 chars).

- `ResultCode printBoard();`
  - Print the game board to the console.

- `ResultCode printCity(unsigned int cityId);`
  - Print the name of a city.

- `ResultCode quitGame();`
  - Quit the current game.

---

### **3. Constants & Enums**
#### **Result Codes:**
- `PARAM_ERROR (0x10)`: Invalid parameters.
- `SERVER_ERROR (0x20)`: Server/network error.
- `OTHER_ERROR (0x30)`: Other unspecified error.
- `MEMORY_ALLOCATION_ERROR (0x40)`: Memory allocation issue.
- `ALL_GOOD (0x50)`: Successful operation.

#### **Game Modes:**
- `TRAINING (0x1)`: Play against a bot.
- `MATCH (0x2)`: Play against another player.
- `TOURNAMENT (0x3)`: Enter a tournament.

#### **Bot Opponents:**
- `RANDOM_PLAYER (0x1)`: Random player bot.
- `NICE_BOT (0x2)`: Predefined bot.

#### **Move Types:**
- `NORMAL_MOVE (0x1)`: Standard move.
- `LOOSING_MOVE (0x2)`: Losing move.
- `WINNING_MOVE (0x3)`: Winning move.
- `ILLEGAL_MOVE (0x4)`: Illegal move.

#### **Actions:**
- `CLAIM_ROUTE (0x1)`: Claim a train route.
- `DRAW_BLIND_CARD (0x2)`: Draw from the deck.
- `DRAW_CARD (0x3)`: Draw from visible cards.
- `DRAW_OBJECTIVES (0x4)`: Draw 3 objectives.
- `CHOOSE_OBJECTIVES (0x5)`: Choose objectives.

#### **Card Colors:**
- `NONE (0)`, `PURPLE (1)`, `WHITE (2)`, `BLUE (3)`, `YELLOW (4)`, `ORANGE (5)`, `BLACK (6)`, `RED (7)`, `GREEN (8)`, `LOCOMOTIVE (9)`

---

### **4. Structs**
#### **Game Settings (`GameSettings`)**
- `GamesType gameType;` *(TRAINING, MATCH, TOURNAMENT)*
- `BotsNames botId;` *(Only for training mode)*
- `unsigned int timeout;` *(Max: 60s, Default: 15s)*
- `unsigned char starter;` *(1 = Player, 2 = Opponent, 0 = Random)*
- `unsigned int seed;` *(Max: 9999, Default: 0)*
- `unsigned char reconnect;` *(1 to reconnect, Default: 0)*

#### **Game Data (`GameData`)**
- `char* gameName;`
- `int gameSeed;`
- `int starter;`
- `int nbCities;`
- `int nbTracks;`
- `int* trackData;`
- `CardColor cards[4];`

#### **Move Data (`MoveData`)**
- `Action action;`
- `union`:
  - `ClaimRouteMove claimRoute;`
  - `CardColor drawCard;`
  - `bool chooseObjectives[3];`

#### **Move Result (`MoveResult`)**
- `MoveState state;`
- `union`:
  - `CardColor card;`
  - `Objective objectives[3];`
- `char* opponentMessage;`
- `char* message;`

#### **Board State (`BoardState`)**
- `CardColor card[5];`

---

### **5. Coding Game Server API Functions**
#### **Packing & Unpacking JSON Data**
- `int packGameSettings(char* data, GameSettings gameSettings);`
- `ResultCode unpackGameSettingsData(char *string, jsmntok_t *tokens, GameData *gameData);`
- `ResultCode unpackGetMoveData(char* string, jsmntok_t* tokens, MoveData* moveData, MoveResult* moveResult);`
- `int packSendMoveData(char* data, const MoveData *moveData);`
- `ResultCode unpackSendMoveResult(char *string, jsmntok_t *tokens, MoveResult *moveResult);`
- `ResultCode unpackGetBoardState(char *string, jsmntok_t *tokens, BoardState *boardState);`

#### **Socket & Communication Functions**
- `static ResultCode connectToSocket(const char *address, unsigned int port, int adrType);`
- `static ResultCode dnsSearch(const char *domain, char** ipAddress, int* adrType);`
- `static ResultCode sendData(const char *data, unsigned int dataLength);`
- `static ResultCode getServerResponse(char **string, jsmntok_t **tokens, int nbMaxTokens);`
- `static ResultCode getData(char **string, int *stringLength);`
- `static ResultCode readNByte(char **buffer, int nbByte);`

#### **Utility Functions**
- `ResultCode printError(const char* function, ResultCode code, const char* message, ...);`
- `void printDebugMessage(const char* function, unsigned int level, const char* message, ...);`
- `int getIntFromTokens(const char *string, const char* prop, const jsmntok_t *tokens, int nbMaxTokens);`
- `char* getStringFromTokens(const char *string, const char* prop, const jsmntok_t *tokens, int nbMaxTokens);`
- `int searchInTokens(const char *string, const char* prop, const jsmntok_t *tokens, int nbMaxTokens);`

---

### **6. Memory Management**
**Allocated memory that needs to be freed:**
- `gameName` from `GameData`
- `board` from `GameData`
- `opponentMessage` from `MoveData`

---

This cheatsheet provides a quick reference for using the Ticket to Ride API and Coding Game Server functions efficiently.

