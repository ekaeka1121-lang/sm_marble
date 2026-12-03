//
//  smm_object.h
//  SMMarble object
//
//  Created by Juyeop Kim on 2023/11/05.
//

#ifndef smm_object_h
#define smm_object_h

/* object kind : which game element a smmObject_t represents */
typedef enum smmObjKind {
    smmObjKind_board = 0,       //board node
    smmObjKind_food,            //food card
    smmObjKind_festival,        //festival card
    smmObjKind_grade            //lecture history (grade)
} smmObjKind_e;

/* node type */
#define MAX_NODETYPE                7

#define SMMNODE_TYPE_LECTURE        0   //lecture
#define SMMNODE_TYPE_RESTAURANT     1   //restaurant
#define SMMNODE_TYPE_LABORATORY     2   //laboratory
#define SMMNODE_TYPE_HOME           3   //home
#define SMMNODE_TYPE_GOTOLAB        4   //experiment (go to laboratory)
#define SMMNODE_TYPE_FOODCHANCE     5   //food chance
#define SMMNODE_TYPE_FESTIVAL       6   //festival

/* grade : A+, A0, A-, B+, B0, B-, C+, C0, C- */
#define MAX_GRADE                   9

#define SMMNODE_GRADE_APLUS         0
#define SMMNODE_GRADE_AZERO         1
#define SMMNODE_GRADE_AMINU         2
#define SMMNODE_GRADE_BPLUS         3
#define SMMNODE_GRADE_BZERO         4
#define SMMNODE_GRADE_BMINU         5
#define SMMNODE_GRADE_CPLUS         6
#define SMMNODE_GRADE_CZERO         7
#define SMMNODE_GRADE_CMINU         8


//object generation : returns the generated object (as void pointer)
//  board node    : name, type, credit, energy
//  food card     : name, energy
//  festival card : name (mission string)
//  grade         : name (lecture), credit, grade
void* smmObj_genObject(char* name, smmObjKind_e objKind, int type, int credit, int energy, int grade);

//member retrieving
char* smmObj_getObjectName(void* obj);
int smmObj_getObjectKind(void* obj);
int smmObj_getObjectType(void* obj);
int smmObj_getObjectCredit(void* obj);
int smmObj_getObjectEnergy(void* obj);
int smmObj_getObjectGrade(void* obj);

//element to string
char* smmObj_getTypeName(int type);
char* smmObj_getGradeName(int grade);

#endif /* smm_object_h */
