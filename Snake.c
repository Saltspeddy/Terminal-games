#include <string.h>
#include <stdbool.h>
#include <termios.h>
#include <unistd.h>
#include <stdio.h>
#include <sys/select.h>
#include <time.h>
#include <stdlib.h>

// ===== Non-blocking input helpers =====
char getch_nonblock(void) {
    struct termios oldt, newt;
    char ch = 0;
    int oldf;

    // save old terminal settings
    tcgetattr(STDIN_FILENO, &oldt);
    newt = oldt;
    newt.c_lflag &= ~(ICANON | ECHO);   // disable canonical mode & echo
    tcsetattr(STDIN_FILENO, TCSANOW, &newt);

    // check if input is available
    fd_set fds;
    struct timeval tv = {0, 0};
    FD_ZERO(&fds);
    FD_SET(STDIN_FILENO, &fds);
    if (select(STDIN_FILENO+1, &fds, NULL, NULL, &tv) > 0) {
        read(STDIN_FILENO, &ch, 1);     // read one char
    }

    // restore terminal settings
    tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
    return ch;
}


int kbhit(void) {
    struct timeval tv = {0L, 0L};
    fd_set fds;
    FD_ZERO(&fds);
    FD_SET(STDIN_FILENO, &fds);
    return select(STDIN_FILENO+1, &fds, NULL, NULL, &tv);
}

// ===== Game Logic =====
#define HEIGHT 20
#define LENGTH 12

typedef struct {
    unsigned y : 5;
    unsigned x : 5;
} GridLocation_t;

GridLocation_t snakePositions[300];
unsigned snakeSize = 3;
unsigned numberOfApples = 0;
char board[HEIGHT+5][LENGTH+5];
char oppositeDirection = 'd';

void initMatrix() {
    for (int i = 0 ; i < HEIGHT ; i++) {
        board[i][0] = '#';
        for (int j = 1 ; j < LENGTH ; j++) {
            if (i == 0 || i == (HEIGHT - 1) || j == (LENGTH - 1))
                board[i][j] = '#';
            else
                board[i][j] = '.';
        }
    }
    board[10][1] = '@';
    board[10][2] = '@';
    board[10][3] = '@';
}

void showScore(){
    unsigned cpySize = snakeSize;
    unsigned i = 1;
    while(cpySize){
        board[0][LENGTH - i - 1] = '0' + cpySize % 10;
        cpySize /= 10;
        i++;
    }
}

void printMatrix() {
    printf("\033[H\033[J"); // clear screen
    for (int i = 0 ; i < HEIGHT ; i++) {
        for (int j = 0 ; j < LENGTH ; j++) {
            if (board[i][j] == '#')
                printf("\033[106m \033[0m");
            else if (board[i][j] == '@')
                printf("\033[101m \033[0m");
            else if (board[i][j] == '$')
                printf("\033[103m \033[0m");
            else if (board[i][j] >= '0' && board[i][j] <= '9')
                printf("\033[30;106m%c\033[0m",board[i][j]);
            else
                printf("%c", board[i][j]);
        }
        printf("\n");
    }
    showScore();
}

int verifyLegalMove(char direction) {
    if ((direction == 'a' && oppositeDirection == 'd') ||
        (direction == 'd' && oppositeDirection == 'a') ||
        (direction == 's' && oppositeDirection == 'w') ||
        (direction == 'w' && oppositeDirection == 's'))
        return 0;
    return 1;
}

// int didSnakeDie() {
//     if (snakePositions[0].x == 0 || snakePositions[0].x == (LENGTH - 1))
//         return 1;
//     else if (snakePositions[0].y == 0 || snakePositions[0].y == (HEIGHT - 1))
//         return 1;
//     else
//         return 0;
// }

int randomRowNumber(void) {
    return (rand() % (HEIGHT-2)) + 1;  // gives 1..19 inclusive
}

int randomColNumber(void) {
    return (rand() % (LENGTH-2)) + 1;  // gives 1..19 inclusive
}

int eatApple(){

}

int moveSnake() {
    // if (didSnakeDie() == 1) return 0;
    if(numberOfApples == 0){
        while(1){
            unsigned randNo1 = randomRowNumber();
            unsigned randNo2 = randomColNumber();
            if(board[randNo1][randNo2] != '@'){
                board[randNo1][randNo2] = '$';
                break;
            }
        }
        numberOfApples++;
    }
    // check for user input (non-blocking)
    char direction = oppositeDirection;
    char key = getch_nonblock();
    if (key) {   // only if a key was pressed
        if (key == 'q') return 0;
        if (verifyLegalMove(key))
            direction = key;
    }


    // move snake head
    GridLocation_t prevPos1 = snakePositions[0];
    if (direction == 'a'){
        if(board[snakePositions[0].y][snakePositions[0].x - 1] == '$'){
            snakeSize++;
            numberOfApples--;
        }
        else if(board[snakePositions[0].y][snakePositions[0].x - 1] == '#' || board[snakePositions[0].y][snakePositions[0].x - 1] == '@'){
            return 0;
        }
        snakePositions[0].x--;
    }
    else if (direction == 'w'){
        if(board[snakePositions[0].y-1][snakePositions[0].x] == '$'){
            snakeSize++;
            numberOfApples--;
        }
        else if(board[snakePositions[0].y - 1][snakePositions[0].x] == '#' || board[snakePositions[0].y - 1][snakePositions[0].x] == '@'){
            return 0;
        }
        snakePositions[0].y--;
    }
    else if (direction == 'd'){ 
        if(board[snakePositions[0].y][snakePositions[0].x + 1] == '$'){
            snakeSize++;
            numberOfApples--;
        }
        else if(board[snakePositions[0].y][snakePositions[0].x + 1] == '#' || board[snakePositions[0].y][snakePositions[0].x + 1] == '@'){
            return 0;
        }
        snakePositions[0].x++;
    }
    else if (direction == 's'){
        if(board[snakePositions[0].y + 1][snakePositions[0].x] == '$'){
            snakeSize++;
            numberOfApples--;
        }
        else if(board[snakePositions[0].y + 1][snakePositions[0].x] == '#' || board[snakePositions[0].y + 1][snakePositions[0].x] == '@'){
            return 0;
        }
        snakePositions[0].y++;
    }

    // update body
    board[snakePositions[0].y][snakePositions[0].x] = '@';
    GridLocation_t Aux;
    Aux = snakePositions[1];
    for (int i = 1 ; i < snakeSize ; i++) {
        Aux = snakePositions[i];
        snakePositions[i] = prevPos1;
        prevPos1 = Aux;
    }
    board[Aux.y][Aux.x] = '.'; // erase tail

    oppositeDirection = direction;
    return 1;
}

int main() {
    srand(time(NULL));
    unsigned middle = HEIGHT / 2;
    snakePositions[0].y = middle; 
    snakePositions[0].x = 3;
    snakePositions[1].y = middle;
    snakePositions[1].x = 2;
    snakePositions[2].y = middle;
    snakePositions[2].x = 1;
    initMatrix();

    while (1) {
        if (!moveSnake()) break;
        printMatrix();
        usleep(300000); // 0.5 seconds
    }
}
