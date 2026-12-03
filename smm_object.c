//
//  smm_object.c
//  SMMarble
//
//  Created by Juyeop Kim on 2023/11/05.
//
//  게임에 필요한 객체(노드, 음식카드, 축제카드, 수강이력) 정보 저장
//  - 모든 객체는 한 형태의 구조체(smmObj_object_t)로 표현
//  - 구조체 정의는 이 파일 안에서만 사용되며, 외부에서는 void* 와 아래 함수로만 접근
//  - 표준 입출력을 사용하지 않음
//

#include "smm_common.h"
#include "smm_object.h"
#include <string.h>

#define MAX_NODETYPE    7
#define MAX_GRADE       9


static char smmNodeName[MAX_NODETYPE][MAX_CHARNAME] = {
    "lecture",
    "restaurant",
    "laboratory",
    "home",
    "gotoLab",
    "foodChance",
    "festival"
};

static char smmGradeName[MAX_GRADE][MAX_CHARNAME] = {
    "A+",
    "A0",
    "A-",
    "B+",
    "B0",
    "B-",
    "C+",
    "C0",
    "C-"
};

//성적 -> 평점 (4.3 만점)
static const float smmGradePoint[MAX_GRADE] = {
    4.3f, 4.0f, 3.7f, 3.3f, 3.0f, 2.7f, 2.3f, 2.0f, 1.7f
};



/*  객체 구조체 (노드, 음식카드, 축제카드, 수강이력 공통)

    객체 종류      name          type         credit   energy           grade
    -----------  ------------  -----------  -------  ---------------  -----
    보드 노드      노드 이름       노드 유형      학점      소요/보충 에너지     -
    음식 카드      음식 이름       -            -        보충 에너지         -
    축제 카드      미션 문자열     -            -        -                -
    수강 이력      강의 이름       강의 유형      학점      소요 에너지         성적
*/
typedef struct {
    char name[MAX_CHARNAME];
    int type;
    int credit;
    int energy;
    int grade;
} smmObj_object_t;



//object generation (실패하면 NULL)
void* smmObj_genNodeGradeObj(char* name, int type, int credit, int energy, int grade)
{
    smmObj_object_t* ptr = malloc(sizeof(smmObj_object_t));
    if (ptr == NULL)
        return NULL;

    strncpy(ptr->name, name, MAX_CHARNAME - 1);
    ptr->name[MAX_CHARNAME - 1] = '\0';
    ptr->type = type;
    ptr->credit = credit;
    ptr->energy = energy;
    ptr->grade = grade;

    return ptr;
}

//member retrieving
char* smmObj_getNodeGradeName(void *ptr)
{
    smmObj_object_t* oPtr = ptr;
    return oPtr->name;
}

int smmObj_getNodeGradeType(void *ptr)
{
    smmObj_object_t* oPtr = ptr;
    return oPtr->type;
}

int smmObj_getNodeGradeCredit(void *ptr)
{
    smmObj_object_t* oPtr = ptr;
    return oPtr->credit;
}

int smmObj_getNodeGradeEnergy(void *ptr)
{
    smmObj_object_t* oPtr = ptr;
    return oPtr->energy;
}

int smmObj_getNodeGradeGrade(void *ptr)
{
    smmObj_object_t* oPtr = ptr;
    return oPtr->grade;
}

//element to string / value (범위 밖 값이면 배열 밖을 읽지 않도록 처리)
char* smmObj_getNodeName(int type)
{
    if (type < 0 || type >= MAX_NODETYPE)
        return "unknown";
    return smmNodeName[type];
}

char* smmObj_getGradeName(int grade)
{
    if (grade < 0 || grade >= MAX_GRADE)
        return "unknown";
    return smmGradeName[grade];
}

float smmObj_getGradePoint(int grade)
{
    if (grade < 0 || grade >= MAX_GRADE)
        return 0.0f;
    return smmGradePoint[grade];
}
