//
//  smm_object.h
//  SMMarble object
//
//  Created by Juyeop Kim on 2023/11/05.
//

#ifndef smm_object_h
#define smm_object_h

/* node type */
#define SMMNODE_TYPE_LECTURE        0
#define SMMNODE_TYPE_RESTAURANT     1
#define SMMNODE_TYPE_LABORATORY     2
#define SMMNODE_TYPE_HOME           3
#define SMMNODE_TYPE_GOTOLAB        4
#define SMMNODE_TYPE_FOODCHANCE     5
#define SMMNODE_TYPE_FESTIVAL       6

#define SMMNODE_TYPE_NR             7   //노드 유형 수 (유효한 유형 : 0 ~ SMMNODE_TYPE_NR-1)

/* grade */
#define SMMNODE_GRADE_APLUS         0
#define SMMNODE_GRADE_AZERO         1
#define SMMNODE_GRADE_AMINU         2
#define SMMNODE_GRADE_BPLUS         3
#define SMMNODE_GRADE_BZERO         4
#define SMMNODE_GRADE_BMINU         5
#define SMMNODE_GRADE_CPLUS         6
#define SMMNODE_GRADE_CZERO         7
#define SMMNODE_GRADE_CMINU         8

#define SMMNODE_GRADE_NR            9   //성적 종류 수


/*  모든 객체(노드, 음식카드, 축제카드, 수강이력)는 한 형태의 구조체로 표현되며
    외부에서는 void* 와 아래 함수로만 접근한다.
    - 보드 노드 : (노드 이름, 유형, 학점, 에너지, 0)
    - 음식 카드 : (음식 이름, 0, 0, 보충 에너지, 0)
    - 축제 카드 : (미션 문자열, 0, 0, 0, 0)
    - 수강 이력 : (강의 이름, 유형, 학점, 에너지, 성적)
*/

//object generation
void* smmObj_genNodeGradeObj(char* name, int type, int credit, int energy, int grade);

//member retrieving
char* smmObj_getNodeGradeName(void* ptr);
int smmObj_getNodeGradeType(void* ptr);
int smmObj_getNodeGradeCredit(void* ptr);
int smmObj_getNodeGradeEnergy(void* ptr);
int smmObj_getNodeGradeGrade(void* ptr);

//element to string / value
char* smmObj_getNodeName(int type);
char* smmObj_getGradeName(int grade);
float smmObj_getGradePoint(int grade);

#endif /* smm_object_h */
