//
//  main.c
//  SMMarble
//
//  Created by Juyeop Kim on 2023/11/05.
//
//  플레이어 관리 및 게임의 주요 동작 흐름
//  - 표준 입출력(키보드 입력, 화면 출력)은 이 파일에서만 사용
//  - 객체는 smm_object.h, 리스트는 smm_database.h 의 함수로만 접근
//

#include <stdio.h>
#include <time.h>
#include <string.h>
#ifdef _WIN32
#include <windows.h>    //콘솔 코드 페이지 설정 (SetConsoleOutputCP 등)
#endif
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
static int lab_pos = -1;    //실험실 노드 위치 (없으면 -1)
static int home_pos = -1;   //집 노드 위치 (시작점, 없으면 -1)

//player information (player_nr 만큼 동적 할당)
static char (*player_name)[MAX_CHARNAME] = NULL;
static int* player_credit = NULL;
static int* player_energy = NULL;
static int* player_position = NULL;
static int* player_isGraduate = NULL;
static int* player_inExperiment = NULL;     //실험중 상태 (1: 실험중)
static int* player_expThreshold = NULL;     //실험 성공 기준값


//콘솔 한글 설정 ----------------------------------------------------------
//소스의 문자열(-fexec-charset=CP949)과 설정 파일(txt)이 모두 CP949 이므로
//터미널이 UTF-8(65001) 등으로 설정되어 있어도 한글이 깨지지 않도록 콘솔을 CP949로 맞춤
#define CONSOLE_CODEPAGE    949

#ifdef _WIN32
static UINT origOutputCP = 0;   //프로그램 시작 전 콘솔 코드 페이지 (종료 시 복원)
static UINT origInputCP = 0;

static void restoreConsole(void)
{
    if (origOutputCP != 0)
        SetConsoleOutputCP(origOutputCP);
    if (origInputCP != 0)
        SetConsoleCP(origInputCP);
}
#endif

static void setupConsole(void)
{
#ifdef _WIN32
    origOutputCP = GetConsoleOutputCP();
    origInputCP = GetConsoleCP();
    SetConsoleOutputCP(CONSOLE_CODEPAGE);   //화면 출력
    SetConsoleCP(CONSOLE_CODEPAGE);         //키보드 입력 (한글 이름 입력용)
    atexit(restoreConsole);                 //exit()로 끝나도 원래대로 복원
#endif
}


//입력 버퍼에 남은 문자를 줄 끝까지 비움
static void clearInputBuffer(void)
{
    int c;
    while ((c = getchar()) != '\n' && c != EOF);
}

//한 글자 입력 받기 (나머지 줄은 버림, 입력 끝이면 종료)
static int getKey(void)
{
    int c = getchar();
    if (c == EOF)
    {
        printf("\n[END] input finished.\n");
        exit(0);
    }
    if (c != '\n')
        clearInputBuffer();
    return c;
}

static void* getNode(int pos)
{
    return smmdb_getData(LISTNO_NODE, pos);
}

//리스트에 객체 추가 (실패하면 에러 출력 후 -1)
static int addObject(int list_nr, void* obj, char* what)
{
    if (obj == NULL || smmdb_addTail(list_nr, obj) < 0)
    {
        printf("[ERROR] failed to store %s\n", what);
        free(obj);
        return -1;
    }
    return 0;
}


//플레이어 메모리 해제
static void freePlayers(void)
{
    free(player_name);          player_name = NULL;
    free(player_credit);        player_credit = NULL;
    free(player_energy);        player_energy = NULL;
    free(player_position);      player_position = NULL;
    free(player_isGraduate);    player_isGraduate = NULL;
    free(player_inExperiment);  player_inExperiment = NULL;
    free(player_expThreshold);  player_expThreshold = NULL;
}

//플레이어 n명 생성 (모두 집 노드에서 시작, 현재 에너지 = initEnergy)
//성공하면 0, 메모리 할당에 실패하면 -1 반환
int generatePlayers(int n, int startPos, int initEnergy)
{
    int i;

    player_name         = malloc(n * sizeof(*player_name));
    player_credit       = malloc(n * sizeof(int));
    player_energy       = malloc(n * sizeof(int));
    player_position     = malloc(n * sizeof(int));
    player_isGraduate   = malloc(n * sizeof(int));
    player_inExperiment = malloc(n * sizeof(int));
    player_expThreshold = malloc(n * sizeof(int));

    if (player_name == NULL || player_credit == NULL || player_energy == NULL || player_position == NULL ||
        player_isGraduate == NULL || player_inExperiment == NULL || player_expThreshold == NULL)
    {
        printf("[ERROR] generatePlayers() : failed to allocate memory for %i players\n", n);
        freePlayers();
        return -1;
    }

    for (i = 0; i < n; i++)
    {
        printf("Input player %i's name : ", i + 1);
        if (scanf("%199s", player_name[i]) != 1)
            exit(0);
        clearInputBuffer();

        player_credit[i] = 0;
        player_energy[i] = initEnergy;
        player_position[i] = startPos;
        player_isGraduate[i] = 0;
        player_inExperiment[i] = 0;
        player_expThreshold[i] = 0;
    }

    return 0;
}

//매 턴 시작 시 전체 플레이어 상태 출력 (위치, 실험 중 상태, 누적 학점, 현재 에너지)
void printPlayerStatus(void)
{
    int i;

    printf("\n=========================== PLAYER STATUS ===========================\n");
    for (i = 0; i < player_nr; i++)
    {
        char expState[MAX_CHARNAME];

        if (player_inExperiment[i])
            sprintf(expState, "YES(>=%i)", player_expThreshold[i]);
        else
            sprintf(expState, "NO");

        printf("%-10s | position %2i.%-16s | experiment %-8s | credit %3i | energy %3i\n",
               player_name[i],
               player_position[i],
               smmObj_getNodeGradeName(getNode(player_position[i])),
               expState,
               player_credit[i],
               player_energy[i]);
    }
    printf("=====================================================================\n");
}

//플레이어의 수강 이력에서 강의 이름으로 성적 찾기 (없으면 NULL)
void* findGrade(int player_idx, char* lectureName)
{
    int i;
    int list_nr = LISTNO_OFFSET_GRADE + player_idx;
    int len = smmdb_len(list_nr);

    for (i = 0; i < len; i++)
    {
        void* gradePtr = smmdb_getData(list_nr, i);
        if (strcmp(smmObj_getNodeGradeName(gradePtr), lectureName) == 0)
            return gradePtr;
    }
    return NULL;
}

//플레이어의 평균 평점 계산 (학점 가중 평균, 수강 과목이 없으면 0)
float calcAverageGrade(int player_idx)
{
    int i;
    int list_nr = LISTNO_OFFSET_GRADE + player_idx;
    int len = smmdb_len(list_nr);
    int creditSum = 0;
    float pointSum = 0.0f;

    for (i = 0; i < len; i++)
    {
        void* gradePtr = smmdb_getData(list_nr, i);
        int credit = smmObj_getNodeGradeCredit(gradePtr);
        creditSum += credit;
        pointSum += smmObj_getGradePoint(smmObj_getNodeGradeGrade(gradePtr)) * credit;
    }

    if (creditSum == 0)
        return 0.0f;
    return pointSum / creditSum;
}

//플레이어의 전체 수강 이력 출력 (강의 이름, 학점, 성적)
void printGrades(int player_idx)
{
    int i;
    int list_nr = LISTNO_OFFSET_GRADE + player_idx;
    int len = smmdb_len(list_nr);

    printf("  ----- %s's grades -----\n", player_name[player_idx]);
    if (len == 0)
        printf("  (no lecture taken yet)\n");
    for (i = 0; i < len; i++)
    {
        void* gradePtr = smmdb_getData(list_nr, i);
        printf("  %-16s credit %2i, grade %s\n",
               smmObj_getNodeGradeName(gradePtr),
               smmObj_getNodeGradeCredit(gradePtr),
               smmObj_getGradeName(smmObj_getNodeGradeGrade(gradePtr)));
    }
    printf("  total credit : %i / %i, average grade : %.2f\n",
           player_credit[player_idx], GRADUATE_CREDIT, calcAverageGrade(player_idx));
}

//졸업한 플레이어가 있으면 그 번호, 없으면 -1
int isGraduated(void)
{
    int i;
    for (i = 0; i < player_nr; i++)
    {
        if (player_isGraduate[i])
            return i;
    }
    return -1;
}

//플레이어를 step 칸 이동 (마지막 칸 다음은 첫 칸)
//집으로 이동하면 보충 에너지만큼 충전하고,
//그때 졸업 학점 이상이면 졸업 처리 후 즉시 멈춤 (반환값 1, 그 외 0)
int goForward(int player_idx, int step)
{
    int i;

    printf("  %s : %s", player_name[player_idx],
           smmObj_getNodeGradeName(getNode(player_position[player_idx])));

    for (i = 0; i < step; i++)
    {
        void* nodePtr;

        player_position[player_idx] = (player_position[player_idx] + 1) % board_nr;
        nodePtr = getNode(player_position[player_idx]);
        printf(" > %s", smmObj_getNodeGradeName(nodePtr));

        if (smmObj_getNodeGradeType(nodePtr) == SMMNODE_TYPE_HOME)
        {
            //졸업 학점을 채우고 집으로 이동 -> 게임 즉시 종료
            if (player_credit[player_idx] >= GRADUATE_CREDIT)
            {
                player_isGraduate[player_idx] = 1;
                printf("\n  -> %s came home with %i credits and GRADUATED!\n",
                       player_name[player_idx], player_credit[player_idx]);
                return 1;
            }

            //집: 지나가는 순간 보충 에너지만큼 충전
            player_energy[player_idx] += smmObj_getNodeGradeEnergy(nodePtr);
            printf("(+%i energy)", smmObj_getNodeGradeEnergy(nodePtr));
        }
    }
    printf("\n");
    return 0;
}

//주사위 굴리기 (g를 누르면 성적 확인 후 굴림)
int rolldie(int player_idx)
{
    int c;

    printf("\n[%s's turn] Press Enter to roll a die (press g to see grade): ", player_name[player_idx]);
    c = getKey();

    if (c == 'g')
        printGrades(player_idx);

    return (rand() % MAX_DIE + 1);
}

//강의 수강
static void takeLecture(int player_idx, void* nodePtr)
{
    char* lectureName = smmObj_getNodeGradeName(nodePtr);
    int credit = smmObj_getNodeGradeCredit(nodePtr);
    int energy = smmObj_getNodeGradeEnergy(nodePtr);
    int c;

    printf("  Lecture %s (credit %i, energy %i)\n", lectureName, credit, energy);

    if (findGrade(player_idx, lectureName) != NULL)
    {
        printf("  -> %s has already taken this lecture.\n", player_name[player_idx]);
        return;
    }
    if (player_energy[player_idx] < energy)
    {
        printf("  -> not enough energy (current %i, required %i). cannot take the lecture.\n",
               player_energy[player_idx], energy);
        return;
    }

    do
    {
        printf("  Take the lecture? (y: take / n: drop) : ");
        c = getKey();
    }
    while (c != 'y' && c != 'n');

    if (c == 'y')
    {
        int grade = rand() % SMMNODE_GRADE_NR;
        void* gradePtr = smmObj_genNodeGradeObj(lectureName, SMMNODE_TYPE_LECTURE, credit, energy, grade);

        if (addObject(LISTNO_OFFSET_GRADE + player_idx, gradePtr, "grade") < 0)
            return;

        player_credit[player_idx] += credit;
        player_energy[player_idx] -= energy;

        printf("  -> %s took %s! grade : %s (credit %i, energy %i)\n",
               player_name[player_idx], lectureName, smmObj_getGradeName(grade),
               player_credit[player_idx], player_energy[player_idx]);
    }
    else
    {
        printf("  -> %s dropped %s.\n", player_name[player_idx], lectureName);
    }
}

//실험중인 플레이어의 실험 시도 (이동하지 않음)
//성공하면 실험 종료 -> 이번 턴은 끝나고 다음 턴부터 이동, 실패하면 실험실에 머무름
static void tryExperiment(int player_idx)
{
    int die_result;
    int energy = smmObj_getNodeGradeEnergy(getNode(lab_pos));

    printf("\n  %s is in experiment. (success if die >= %i)", player_name[player_idx], player_expThreshold[player_idx]);
    die_result = rolldie(player_idx);

    player_energy[player_idx] -= energy;    //시도마다 에너지 소요 (음수 가능)
    printf("  die result : %i, energy -%i -> %i\n", die_result, energy, player_energy[player_idx]);

    if (die_result >= player_expThreshold[player_idx])
    {
        player_inExperiment[player_idx] = 0;
        printf("  -> experiment succeeded! %s can move from next turn.\n", player_name[player_idx]);
    }
    else
    {
        printf("  -> experiment failed. %s stays in the laboratory.\n", player_name[player_idx]);
    }
}


//action code when a player stays at a node
void actionNode(int player_idx)
{
    void* nodePtr = getNode(player_position[player_idx]);
    int type = smmObj_getNodeGradeType(nodePtr);
    int energy = smmObj_getNodeGradeEnergy(nodePtr);

    printf("  -> arrived at %s (%s)\n", smmObj_getNodeGradeName(nodePtr), smmObj_getNodeName(type));

    switch (type)
    {
        case SMMNODE_TYPE_LECTURE:
            takeLecture(player_idx, nodePtr);
            break;

        case SMMNODE_TYPE_RESTAURANT:
            player_energy[player_idx] += energy;
            printf("  -> %s gets %i energy. (energy %i)\n", player_name[player_idx], energy, player_energy[player_idx]);
            break;

        case SMMNODE_TYPE_LABORATORY:
            //그냥 머무르는 것은 실험중 상태가 아님
            printf("  -> just visiting the laboratory.\n");
            break;

        case SMMNODE_TYPE_HOME:
            //에너지 보충은 지나가는 순간(goForward)에 처리됨
            break;

        case SMMNODE_TYPE_GOTOLAB:
            if (lab_pos < 0)
            {
                printf("  -> there is no laboratory on the board.\n");
                break;
            }
            player_inExperiment[player_idx] = 1;
            player_expThreshold[player_idx] = 3;    //실험 성공 기준: 주사위 3 이상
            player_position[player_idx] = lab_pos;
            printf("  -> %s goes to %s for an experiment! (success threshold : %i)\n",
                   player_name[player_idx], smmObj_getNodeGradeName(getNode(lab_pos)), player_expThreshold[player_idx]);
            break;

        case SMMNODE_TYPE_FOODCHANCE:
            if (food_nr > 0)
            {
                void* foodPtr = smmdb_getData(LISTNO_FOODCARD, rand() % food_nr);
                player_energy[player_idx] += smmObj_getNodeGradeEnergy(foodPtr);
                printf("  -> food card : %s (%+i energy) -> energy %i\n",
                       smmObj_getNodeGradeName(foodPtr), smmObj_getNodeGradeEnergy(foodPtr), player_energy[player_idx]);
            }
            break;

        case SMMNODE_TYPE_FESTIVAL:
            if (festival_nr > 0)
            {
                void* festPtr = smmdb_getData(LISTNO_FESTCARD, rand() % festival_nr);
                printf("  -> festival mission : %s\n", smmObj_getNodeGradeName(festPtr));
                printf("  Press Enter when the mission is done : ");
                getKey();
            }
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
    int turn = 0;
    int i;

    board_nr = 0;
    food_nr = 0;
    festival_nr = 0;

    setupConsole();
    srand((unsigned int)time(NULL));


    //1. import parameters ---------------------------------------------------------------------------------
    //1-1. boardConfig
    if ((fp = fopen(BOARDFILEPATH, "r")) == NULL)
    {
        printf("[ERROR] failed to open %s. This file should be in the same directory of SMMarble.exe.\n", BOARDFILEPATH);
        getchar();
        return -1;
    }

    printf("Reading board component......\n");
    i = 0;  //읽은 줄 번호
    while (4 == fscanf(fp, "%199s %i %i %i", name, &type, &credit, &energy)) //read a node parameter set
    {
        i++;

        //노드 유형 범위 확인 (0 ~ 6 이 아니면 그 줄은 건너뜀)
        if (type < 0 || type >= SMMNODE_TYPE_NR)
        {
            printf("[ERROR] %s line %i : invalid node type %i (%s). this node is skipped.\n",
                   BOARDFILEPATH, i, type, name);
            continue;
        }

        if (addObject(LISTNO_NODE, smmObj_genNodeGradeObj(name, type, credit, energy, 0), "board node") < 0)
            break;

        if (type == SMMNODE_TYPE_LABORATORY && lab_pos < 0)
            lab_pos = board_nr;
        if (type == SMMNODE_TYPE_HOME && home_pos < 0)
            home_pos = board_nr;
        board_nr++;
    }
    fclose(fp);
    printf("Total number of board nodes : %i\n", board_nr);

    if (board_nr == 0)
    {
        printf("[ERROR] no board node is read.\n");
        return -1;
    }
    if (home_pos < 0)
    {
        printf("[ERROR] there is no home node in %s.\n", BOARDFILEPATH);
        return -1;
    }
    if (home_pos != 0)
        printf("[WARNING] the first node is not home. players start at node %i.\n", home_pos);

    for (i = 0; i < board_nr; i++)
    {
        void* nodePtr = getNode(i);
        printf("  node %2i : %-16s type %i(%s), credit %i, energy %i\n", i,
               smmObj_getNodeGradeName(nodePtr),
               smmObj_getNodeGradeType(nodePtr),
               smmObj_getNodeName(smmObj_getNodeGradeType(nodePtr)),
               smmObj_getNodeGradeCredit(nodePtr),
               smmObj_getNodeGradeEnergy(nodePtr));
    }


    //1-2. food card config : (음식 이름) (보충 에너지)
    if ((fp = fopen(FOODFILEPATH, "r")) == NULL)
    {
        printf("[ERROR] failed to open %s. This file should be in the same directory of SMMarble.exe.\n", FOODFILEPATH);
        return -1;
    }

    printf("\n\nReading food card component......\n");
    while (2 == fscanf(fp, "%199s %i", name, &energy)) //read a food parameter set
    {
        if (addObject(LISTNO_FOODCARD, smmObj_genNodeGradeObj(name, 0, 0, energy, 0), "food card") < 0)
            break;
        food_nr++;
    }
    fclose(fp);
    printf("Total number of food cards : %i\n", food_nr);
    for (i = 0; i < food_nr; i++)
    {
        void* foodPtr = smmdb_getData(LISTNO_FOODCARD, i);
        printf("  food %2i : %-12s energy %i\n", i, smmObj_getNodeGradeName(foodPtr), smmObj_getNodeGradeEnergy(foodPtr));
    }


    //1-3. festival card config : (미션 문자열)
    if ((fp = fopen(FESTFILEPATH, "r")) == NULL)
    {
        printf("[ERROR] failed to open %s. This file should be in the same directory of SMMarble.exe.\n", FESTFILEPATH);
        return -1;
    }

    printf("\n\nReading festival card component......\n");
    while (1 == fscanf(fp, "%199s", name)) //read a festival card string
    {
        if (addObject(LISTNO_FESTCARD, smmObj_genNodeGradeObj(name, 0, 0, 0, 0), "festival card") < 0)
            break;
        festival_nr++;
    }
    fclose(fp);
    printf("Total number of festival cards : %i\n", festival_nr);
    for (i = 0; i < festival_nr; i++)
    {
        printf("  festival %2i : %s\n", i, smmObj_getNodeGradeName(smmdb_getData(LISTNO_FESTCARD, i)));
    }


    //2. Player configuration ---------------------------------------------------------------------------------
    do
    {
        int ret;
        printf("\nInput player no. (1~%i) : ", MAX_PLAYER);
        ret = scanf("%i", &player_nr);
        if (ret == EOF)
            return -1;
        if (ret != 1)
            player_nr = 0;
        clearInputBuffer();
    }
    while (player_nr <= 0 || player_nr > MAX_PLAYER);

    //시작 위치 = 집 노드, 초기 에너지 = 집 노드의 보충 에너지
    if (generatePlayers(player_nr, home_pos, smmObj_getNodeGradeEnergy(getNode(home_pos))) < 0)
        return -1;


    //3. SM Marble game starts ---------------------------------------------------------------------------------
    while (isGraduated() < 0) //is anybody graduated?
    {
        int die_result;

        //4-1. initial printing
        printPlayerStatus();

        if (player_inExperiment[turn])
        {
            //4-2'. 실험중이면 이동 대신 실험 시도 (성공해도 이번 턴은 종료, 다음 턴부터 이동)
            tryExperiment(turn);
        }
        else
        {
            //4-2. die rolling
            die_result = rolldie(turn);
            printf("  die result : %i\n", die_result);

            //4-3. go forward (졸업 학점을 채우고 집으로 이동하면 즉시 종료)
            if (goForward(turn, die_result))
                break;

            //4-4. take action at the destination node of the board
            actionNode(turn);
        }

        //4-5. next turn
        turn = (turn + 1) % player_nr;
    }


    //5. game end : 졸업한 플레이어의 수강 강의 이름, 학점, 성적 출력 ----------------------------------------------
    {
        int winner = isGraduated();

        printf("\n\n*****************************************************************\n");
        printf("  GAME OVER! %s graduated with %i credits! (graduate credit : %i)\n",
               player_name[winner], player_credit[winner], GRADUATE_CREDIT);
        printf("*****************************************************************\n");
        printGrades(winner);

        printf("\n----- final status of all players -----\n");
        for (i = 0; i < player_nr; i++)
        {
            printf("  %s : credit %i, energy %i, average grade %.2f, lectures %i%s\n",
                   player_name[i], player_credit[i], player_energy[i],
                   calcAverageGrade(i), smmdb_len(LISTNO_OFFSET_GRADE + i),
                   (i == winner) ? " <- GRADUATED" : "");
        }
    }

    //6. 동적 할당한 플레이어 메모리 해제
    freePlayers();

    return 0;
}
