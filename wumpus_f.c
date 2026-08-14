#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#define SIZE 4

struct Room {
    int pit, wumpus, gold;
    int breeze, stench;
    int x, y;
    struct Room *north, *south, *east, *west;
};

struct Room* currentRoom = NULL;
struct Room* entryPoint = NULL;
struct Room* gridReference[SIZE][SIZE];
int goldCollected = 0;
int gameOver = 0;

struct Room* createRoom(int x, int y) {
    struct Room* newRoom = (struct Room*)malloc(sizeof(struct Room));
    newRoom->pit = newRoom->wumpus = newRoom->gold = 0;
    newRoom->breeze = newRoom->stench = 0;
    newRoom->x = x; newRoom->y = y;
    newRoom->north = newRoom->south = newRoom->east = newRoom->west = NULL;
    return newRoom;
}

int isSafeZone(int x, int y) {
    // Standard safe start at 0,0 and adjacent cells
    if ((x == 0 && y == 0) || (x == 0 && y == 1) || (x == 1 && y == 0)) return 1;
    return 0;
}

void freeWorld() {
    for (int i = 0; i < SIZE; i++) {
        for (int j = 0; j < SIZE; j++) {
            if (gridReference[i][j]) {
                free(gridReference[i][j]);
                gridReference[i][j] = NULL;
            }
        }
    }
}

// Function to print the coordinate structure and highlight player position
void printMapStructure(int playerX, int playerY) {
    printf("\n--- CAVE MAP STRUCTURE ---\n");
    for (int i = 0; i < SIZE; i++) {
        for (int j = 0; j < SIZE; j++) {
            if (i == playerX && j == playerY) {
                printf("[YOU] "); // Highlights current position
            } else {
                printf("[%d,%d] ", i, j);
            }
        }
        printf("\n");
    }
    printf("--------------------------\n");
}

void generateWorld() {
    srand(time(NULL));

    // Initialize all rooms
    for (int i = 0; i < SIZE; i++)
        for (int j = 0; j < SIZE; j++)
            gridReference[i][j] = createRoom(i, j);

    // Stitch rooms together using directional pointers
    for (int i = 0; i < SIZE; i++) {
        for (int j = 0; j < SIZE; j++) {
            if (i > 0) gridReference[i][j]->north = gridReference[i - 1][j];
            if (i < SIZE - 1) gridReference[i][j]->south = gridReference[i + 1][j];
            if (j > 0) gridReference[i][j]->west = gridReference[i][j - 1];
            if (j < SIZE - 1) gridReference[i][j]->east = gridReference[i][j + 1];
        }
    }

    entryPoint = gridReference[0][0];
    currentRoom = entryPoint;
    goldCollected = 0;
    gameOver = 0;

    // Place Wumpus
    int wx, wy, gx, gy;
    do { wx = rand() % SIZE; wy = rand() % SIZE; } while (isSafeZone(wx, wy));
    gridReference[wx][wy]->wumpus = 1;
    if (gridReference[wx][wy]->north) gridReference[wx][wy]->north->stench = 1;
    if (gridReference[wx][wy]->south) gridReference[wx][wy]->south->stench = 1;
    if (gridReference[wx][wy]->east)  gridReference[wx][wy]->east->stench = 1;
    if (gridReference[wx][wy]->west)  gridReference[wx][wy]->west->stench = 1;

    // Place Gold
    do { gx = rand() % SIZE; gy = rand() % SIZE; } while (isSafeZone(gx, gy));
    gridReference[gx][gy]->gold = 1;

    // Place Pits
    for (int i = 0; i < SIZE; i++) {
        for (int j = 0; j < SIZE; j++) {
            if (isSafeZone(i, j) || gridReference[i][j]->wumpus || gridReference[i][j]->gold) continue;
            if (rand() % 6 == 0) {
                gridReference[i][j]->pit = 1;
                if (gridReference[i][j]->north) gridReference[i][j]->north->breeze = 1;
                if (gridReference[i][j]->south) gridReference[i][j]->south->breeze = 1;
                if (gridReference[i][j]->east)  gridReference[i][j]->east->breeze = 1;
                if (gridReference[i][j]->west)  gridReference[i][j]->west->breeze = 1;
            }
        }
    }
}

int main() {
    char playAgain;
    printf("========================================\n");
    printf("       WELCOME TO THE WUMPUS WORLD      \n");
    printf("========================================\n");

    do {
        generateWorld();
        printf("\nStarting New Game... The area around (0,0) is safe.\n");
        
        // Print structure at start
        printMapStructure(currentRoom->x, currentRoom->y);

        while (!gameOver) {
            // Percepts
            if (currentRoom->breeze) printf("SENSE: You feel a cold breeze blowing from a nearby pit.\n");
            if (currentRoom->stench) printf("SENSE: You smell a foul, overwhelming stench of a Wumpus.\n");
            if (currentRoom->gold && !goldCollected) printf("SENSE: You see a bright glitter reflecting off the floor!\n");
            if (!currentRoom->breeze && !currentRoom->stench && !(currentRoom->gold && !goldCollected)) {
                printf("SENSE: The room is quiet and the air is still.\n");
            }

            printf("\nACTIONS: [N]orth, [S]outh, [E]ast, [W]est | [G]rab Gold | [Q]uit Game\n");
            printf("Enter your move: ");
            char move; scanf(" %c", &move);

            struct Room* next = NULL;
            
            if (move == 'N' || move == 'n')      next = currentRoom->north;
            else if (move == 'S' || move == 's') next = currentRoom->south;
            else if (move == 'E' || move == 'e') next = currentRoom->east;
            else if (move == 'W' || move == 'w') next = currentRoom->west;
            else if (move == 'G' || move == 'g') {
                if (currentRoom->gold) { 
                    goldCollected = 1; 
                    currentRoom->gold = 0; 
                    printf("\n>> SUCCESS: You picked up the heavy bar of Gold!\n"); 
                } else {
                    printf("\n>> NOTICE: You reach down but find nothing but dust.\n");
                }
                // Reprint structure even if we didn't move, to keep UI consistent
                printMapStructure(currentRoom->x, currentRoom->y);
                continue;
            } else if (move == 'Q' || move == 'q') {
                printf("\n>> SYSTEM: You have chosen to abandon the quest.\n");
                gameOver = 1;
                break;
            } else {
                printf("\n>> ERROR: Invalid command.\n");
                continue;
            }

            if (next) {
                currentRoom = next;
                
                // --- UPDATE: Print the Grid Structure with Coordinates ---
                printMapStructure(currentRoom->x, currentRoom->y);
                // ---------------------------------------------------------

                if (currentRoom->pit) {
                    printf("\nGAME OVER: You stepped into a bottomless pit! You fall forever...\n");
                    gameOver = 1;
                } else if (currentRoom->wumpus) {
                    printf("\nGAME OVER: The Wumpus was waiting in the dark! You have been eaten.\n");
                    gameOver = 1;
                }
            } else {
                printf("\n>> BUMP: You hit a solid stone wall.\n");
                printMapStructure(currentRoom->x, currentRoom->y);
            }

            if (goldCollected && currentRoom == entryPoint) {
                printf("\n========================================\n");
                printf("   VICTORY: YOU ESCAPED WITH THE GOLD!   \n");
                printf("========================================\n");
                gameOver = 1;
            }
        }

        printf("\nWould you like to start a new game? (Y/N): ");
        scanf(" %c", &playAgain);
        freeWorld(); 

    } while (playAgain == 'Y' || playAgain == 'y');

    printf("\nThank you for playing Wumpus World. Goodbye!\n");
    return 0;
}