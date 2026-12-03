//
//  main.c
//  SMMarble
//
//  Created by Juyeop Kim on 2023/11/05.
//

#include <time.h>
#include <string.h>
#include "smm_object.h"
#include "smm_database.h"
#include "smm_common.h"

#define BOARDFILEPATH "marbleBoardConfig.txt"
#define FOODFILEPATH "marbleFoodConfig.txt"
#define FESTFILEPATH "marbleFestivalConfig.txt"


//board configuration parameters
static int board_nr;
static int food_nr;
static int festival_nr;
static int player_nr;

//player information (dynamically allocated after the number of players is given)
typedef struct player {
    char name[MAX_CHARNAME];    //player name
    int position;               //index of the node where the player stays
    int energy;                 //current energy
    int credit;                 //accumulated credit
    int flag_experiment;        //1 : experiment in progress
    int exp_threshold;          //die value needed to finish the experiment
    int flag_graduate;          //1 : graduated
} player_t;

static player_t *cur_player = NULL;


//function prototypes
int isGraduated(void);                          //check if any player is graduated (returns player index, -1 if nobody)
void generatePlayers(int n, int initEnergy);    //generate players
void printPlayerStatus(int turn);               //print all player status at the beginning of each turn
void goForward(int player, int step);           //make player go "step" steps on the board
int rolldie(int player);                        //roll a die
void takeLecture(int player, void *lectureNode);//take the lecture (insert a grade of the player)
void* findGrade(int player, char *lectureName); //find the grade from the player's grade history
void printGrades(int player);                   //print all the grade history of the player
void actionNode(int player, int die);           //action code when a player stays at a node


//discard the remaining characters of the input line
void clearInputBuffer(void)
{
    int c;
    while ((c = getchar()) != '\n' && c != EOF);
}

//ask the player a yes/no question (1 : yes, 0 : no)
int askYesNo(void)
{
    int answer = -1;
    int ret;
    
    while (1)
    {
        ret = scanf("%i", &answer);
        if (ret == EOF)
        {
            printf("\n[ERROR] input is closed. The game is terminated.\n");
            exit(0);
        }
        clearInputBuffer();
        
        if (ret == 1 && (answer == 1 || answer == 0))
            return answer;
        printf("  Please input 1 (yes) or 0 (no) : ");
    }
}

//find the first laboratory node of the board (-1 if there is none)
int findLabNode(void)
{
    int i;
    
    for (i=0;i<board_nr;i++)
    {
        if (smmObj_getObjectType(smmdb_getData(LISTNO_NODE, i)) == SMMNODE_TYPE_LABORATORY)
            return i;
    }
    return -1;
}


//check if any player is graduated
int isGraduated(void)
{
    int i;
    
    for (i=0;i<player_nr;i++)
    {
        if (cur_player[i].flag_graduate)
            return i;
    }
    return -1;
}

//generate players
void generatePlayers(int n, int initEnergy)
{
    int i;
    
    cur_player = (player_t*)malloc((size_t)n*sizeof(player_t));
    if (cur_player == NULL)
    {
        printf("[ERROR] failed to allocate memory for the players\n");
        exit(1);
    }
    
    for (i=0;i<n;i++)
    {
        printf("%i'th player name: ", i+1);
        if (scanf("%199s", cur_player[i].name) != 1)
        {
            printf("\n[ERROR] input is closed. The game is terminated.\n");
            exit(0);
        }
        clearInputBuffer();
        
        cur_player[i].position = 0;
        cur_player[i].energy = initEnergy;
        cur_player[i].credit = 0;
        cur_player[i].flag_experiment = 0;
        cur_player[i].exp_threshold = 0;
        cur_player[i].flag_graduate = 0;
    }
}

//print all player status at the beginning of each turn
void printPlayerStatus(int turn)
{
    int i;
    
    printf("\n========================= PLAYER STATUS =========================\n");
    for (i=0;i<player_nr;i++)
    {
        printf("%s%s : position %i (%s), ",
               (i == turn)? "> ":"  ",
               cur_player[i].name,
               cur_player[i].position,
               smmObj_getObjectName(smmdb_getData(LISTNO_NODE, cur_player[i].position)));
        
        if (cur_player[i].flag_experiment)
            printf("experiment (need %i+), ", cur_player[i].exp_threshold);
        else
            printf("no experiment, ");
        
        printf("credit %i, energy %i\n", cur_player[i].credit, cur_player[i].energy);
    }
    printf("=================================================================\n");
}

//make player go "step" steps on the board (check if player is graduated)
void goForward(int player, int step)
{
    int i;
    void *nodePtr;
    
    printf("  %s goes :", cur_player[player].name);
    for (i=0;i<step;i++)
    {
        cur_player[player].position = (cur_player[player].position+1)%board_nr;
        nodePtr = smmdb_getData(LISTNO_NODE, cur_player[player].position);
        printf(" -> %s", smmObj_getObjectName(nodePtr));
        
        //passing (or arriving at) home : energy is charged
        if (smmObj_getObjectType(nodePtr) == SMMNODE_TYPE_HOME)
        {
            cur_player[player].energy += smmObj_getObjectEnergy(nodePtr);
            printf(" (home : +%i energy)", smmObj_getObjectEnergy(nodePtr));
            
            //graduate : enough credit and move to home
            if (cur_player[player].credit >= GRADUATE_CREDIT)
            {
                cur_player[player].flag_graduate = 1;
                break;
            }
        }
    }
    printf("\n");
}

//roll a die
int rolldie(int player)
{
    int c;
    
    printf("%s's turn. Press Enter to roll a die (type g and Enter to see grade): ", cur_player[player].name);
    c = getchar();
    if (c == EOF)
    {
        printf("\n[ERROR] input is closed. The game is terminated.\n");
        exit(0);
    }
    if (c != '\n')
        clearInputBuffer();
    
    if (c == 'g')
        printGrades(player);
    
    return (rand()%MAX_DIE + 1);
}

//find the grade from the player's grade history
void* findGrade(int player, char *lectureName)
{
    int i;
    void *gradePtr;
    int list_nr = LISTNO_OFFSET_GRADE + player;
    
    for (i=0;i<smmdb_len(list_nr);i++)
    {
        gradePtr = smmdb_getData(list_nr, i);
        if (strcmp(smmObj_getObjectName(gradePtr), lectureName) == 0)
            return gradePtr;
    }
    return NULL;
}

//take the lecture : energy is consumed, credit and a random grade are obtained
void takeLecture(int player, void *lectureNode)
{
    int grade = rand()%MAX_GRADE;
    void *gradePtr;
    
    gradePtr = smmObj_genObject(smmObj_getObjectName(lectureNode), smmObjKind_grade, 0,
                                smmObj_getObjectCredit(lectureNode), 0, grade);
    if (gradePtr == NULL || smmdb_addTail(LISTNO_OFFSET_GRADE + player, gradePtr) != 0)
    {
        printf("  [ERROR] failed to store the grade.\n");
        return;
    }
    
    cur_player[player].energy -= smmObj_getObjectEnergy(lectureNode);
    cur_player[player].credit += smmObj_getObjectCredit(lectureNode);
    
    printf("  %s took %s! (credit +%i, energy -%i) -> grade : %s\n",
           cur_player[player].name,
           smmObj_getObjectName(lectureNode),
           smmObj_getObjectCredit(lectureNode),
           smmObj_getObjectEnergy(lectureNode),
           smmObj_getGradeName(grade));
}

//print all the grade history of the player
void printGrades(int player)
{
    int i;
    void *gradePtr;
    int list_nr = LISTNO_OFFSET_GRADE + player;
    
    printf("---------- %s's grade history ----------\n", cur_player[player].name);
    if (smmdb_len(list_nr) == 0)
        printf("  (no lecture taken yet)\n");
    
    for (i=0;i<smmdb_len(list_nr);i++)
    {
        gradePtr = smmdb_getData(list_nr, i);
        printf("  %s (credit : %i) : %s\n",
               smmObj_getObjectName(gradePtr),
               smmObj_getObjectCredit(gradePtr),
               smmObj_getGradeName(smmObj_getObjectGrade(gradePtr)));
    }
    printf("total credit : %i\n", cur_player[player].credit);
    printf("---------------------------------------\n");
}


//action code when a player stays at a node
void actionNode(int player, int die)
{
    void *nodePtr = smmdb_getData(LISTNO_NODE, cur_player[player].position);
    int type = smmObj_getObjectType(nodePtr);
    void *cardPtr;
    int lab;
    
    printf("  [%s] %s\n", smmObj_getTypeName(type), smmObj_getObjectName(nodePtr));
    
    switch(type)
    {
        case SMMNODE_TYPE_LECTURE:
            if (findGrade(player, smmObj_getObjectName(nodePtr)) != NULL)
            {
                printf("  You already took this lecture.\n");
            }
            else if (cur_player[player].energy < smmObj_getObjectEnergy(nodePtr))
            {
                printf("  Not enough energy to take this lecture (need %i, have %i).\n",
                       smmObj_getObjectEnergy(nodePtr), cur_player[player].energy);
            }
            else
            {
                printf("  Take this lecture? (credit %i, energy -%i) [1 : take, 0 : drop] : ",
                       smmObj_getObjectCredit(nodePtr), smmObj_getObjectEnergy(nodePtr));
                if (askYesNo() == 1)
                    takeLecture(player, nodePtr);
                else
                    printf("  %s dropped the lecture.\n", cur_player[player].name);
            }
            break;
            
        case SMMNODE_TYPE_RESTAURANT:
            cur_player[player].energy += smmObj_getObjectEnergy(nodePtr);
            printf("  %s ate at the restaurant (energy +%i). Current energy : %i\n",
                   cur_player[player].name, smmObj_getObjectEnergy(nodePtr), cur_player[player].energy);
            break;
            
        case SMMNODE_TYPE_LABORATORY:
            //only the player in the experiment state does the experiment
            if (cur_player[player].flag_experiment)
            {
                cur_player[player].energy -= smmObj_getObjectEnergy(nodePtr);
                printf("  Experiment! die : %i (need %i+), energy -%i -> ",
                       die, cur_player[player].exp_threshold, smmObj_getObjectEnergy(nodePtr));
                if (die >= cur_player[player].exp_threshold)
                {
                    cur_player[player].flag_experiment = 0;
                    printf("SUCCESS! The experiment is finished.\n");
                }
                else
                {
                    printf("FAIL. %s stays in the laboratory.\n", cur_player[player].name);
                }
            }
            break;
            
        case SMMNODE_TYPE_HOME:
            //energy is charged while passing home (see goForward)
            break;
            
        case SMMNODE_TYPE_GOTOLAB:
            lab = findLabNode();
            if (lab < 0)
            {
                printf("  There is no laboratory on the board. Nothing happens.\n");
                break;
            }
            cur_player[player].flag_experiment = 1;
            cur_player[player].exp_threshold = rand()%MAX_DIE + 1;
            cur_player[player].position = lab;
            printf("  %s goes to the laboratory for an experiment! (success if die >= %i)\n",
                   cur_player[player].name, cur_player[player].exp_threshold);
            break;
            
        case SMMNODE_TYPE_FOODCHANCE:
            if (food_nr <= 0)
            {
                printf("  There is no food card.\n");
                break;
            }
            cardPtr = smmdb_getData(LISTNO_FOODCARD, rand()%food_nr);
            cur_player[player].energy += smmObj_getObjectEnergy(cardPtr);
            printf("  Food card : %s (energy %+i). Current energy : %i\n",
                   smmObj_getObjectName(cardPtr), smmObj_getObjectEnergy(cardPtr), cur_player[player].energy);
            break;
            
        case SMMNODE_TYPE_FESTIVAL:
            if (festival_nr <= 0)
            {
                printf("  There is no festival card.\n");
                break;
            }
            cardPtr = smmdb_getData(LISTNO_FESTCARD, rand()%festival_nr);
            printf("  Festival mission : %s\n", smmObj_getObjectName(cardPtr));
            break;
            
        default:
            break;
    }
}



int main(int argc, const char * argv[]) {
    
    FILE* fp;
    char name[MAX_CHARNAME];
    int type;
    int credit;
    int energy;
    void *objPtr;
    int turn;
    int winner;
    
    board_nr = 0;
    food_nr = 0;
    festival_nr = 0;

    
    srand((unsigned int)time(NULL));
    
    
    //1. import parameters ---------------------------------------------------------------------------------
    //1-1. boardConfig
    if ((fp = fopen(BOARDFILEPATH,"r")) == NULL)
    {
        printf("[ERROR] failed to open %s. This file should be in the same directory of SMMarble.exe.\n", BOARDFILEPATH);
        getchar();
        return -1;
    }
    
    //skip UTF-8 BOM (added by some Windows editors)
    if (getc(fp) != 0xEF || getc(fp) != 0xBB || getc(fp) != 0xBF)
        rewind(fp);
    
    printf("Reading board component......\n");
    while (4 == fscanf(fp, "%199s %i %i %i", name, &type, &credit, &energy)) //read a node parameter set
    {
        //store the parameter set
        objPtr = smmObj_genObject(name, smmObjKind_board, type, credit, energy, 0);
        if (objPtr == NULL || smmdb_addTail(LISTNO_NODE, objPtr) != 0)
        {
            printf("[ERROR] failed to store the board node.\n");
            fclose(fp);
            return -1;
        }
        board_nr++;
    }
    fclose(fp);
    printf("Total number of board nodes : %i\n", board_nr);
    
    if (board_nr == 0)
    {
        printf("[ERROR] there is no node in %s.\n", BOARDFILEPATH);
        return -1;
    }
    if (smmObj_getObjectType(smmdb_getData(LISTNO_NODE, 0)) != SMMNODE_TYPE_HOME)
    {
        printf("[ERROR] the first node of %s should be the home node.\n", BOARDFILEPATH);
        return -1;
    }
    
    
    //1-2. food card config
    if ((fp = fopen(FOODFILEPATH,"r")) == NULL)
    {
        printf("[ERROR] failed to open %s. This file should be in the same directory of SMMarble.exe.\n", FOODFILEPATH);
        return -1;
    }
    
    printf("\n\nReading food card component......\n");
    while (2 == fscanf(fp, "%199s %i", name, &energy)) //read a food parameter set
    {
        //store the parameter set
        objPtr = smmObj_genObject(name, smmObjKind_food, 0, 0, energy, 0);
        if (objPtr == NULL || smmdb_addTail(LISTNO_FOODCARD, objPtr) != 0)
        {
            printf("[ERROR] failed to store the food card.\n");
            fclose(fp);
            return -1;
        }
        food_nr++;
    }
    fclose(fp);
    printf("Total number of food cards : %i\n", food_nr);
    
    
    //1-3. festival card config
    if ((fp = fopen(FESTFILEPATH,"r")) == NULL)
    {
        printf("[ERROR] failed to open %s. This file should be in the same directory of SMMarble.exe.\n", FESTFILEPATH);
        return -1;
    }
    
    printf("\n\nReading festival card component......\n");
    while (1 == fscanf(fp, "%199s", name)) //read a festival card string
    {
        //store the parameter set
        objPtr = smmObj_genObject(name, smmObjKind_festival, 0, 0, 0, 0);
        if (objPtr == NULL || smmdb_addTail(LISTNO_FESTCARD, objPtr) != 0)
        {
            printf("[ERROR] failed to store the festival card.\n");
            fclose(fp);
            return -1;
        }
        festival_nr++;
    }
    fclose(fp);
    printf("Total number of festival cards : %i\n", festival_nr);
    
    
    //2. Player configuration ---------------------------------------------------------------------------------
    
    do
    {
        //input player number to player_nr
        int ret;
        
        printf("\nInput player no. (1 ~ %i) : ", MAX_PLAYER);
        ret = scanf("%i", &player_nr);
        if (ret == EOF)
        {
            printf("\n[ERROR] input is closed. The game is terminated.\n");
            return 0;
        }
        if (ret != 1)
            player_nr = 0; //not a number : ask again
        clearInputBuffer();
    }
    while (player_nr <= 0 || player_nr > MAX_PLAYER);
    
    //initial energy : energy of the home node
    generatePlayers(player_nr, smmObj_getObjectEnergy(smmdb_getData(LISTNO_NODE, 0)));
    


    //3. SM Marble game starts ---------------------------------------------------------------------------------
    turn = 0;
    while (isGraduated() < 0) //is anybody graduated?
    {
        int die_result;
        
        //3-1. initial printing
        printPlayerStatus(turn);
        
        //3-2. die rolling (if not in experiment, the player moves)
        die_result = rolldie(turn);
        printf("  die : %i\n", die_result);

        //3-3. go forward (a player in the experiment state cannot move)
        if (!cur_player[turn].flag_experiment)
            goForward(turn, die_result);
        
        //3-4. take action at the destination node of the board
        if (!cur_player[turn].flag_graduate)
            actionNode(turn, die_result);
        
        //3-5. next turn
        turn = (turn + 1)%player_nr;
    }
    
    
    //4. game over : print the result of the graduated player -------------------------------------------------
    winner = isGraduated();
    printf("\n\n================ GAME OVER ================\n");
    printf("%s graduated with %i credits!\n", cur_player[winner].name, cur_player[winner].credit);
    printGrades(winner);
    
    free(cur_player);
    
    return 0;
}