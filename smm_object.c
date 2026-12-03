//
//  smm_node.c
//  SMMarble
//
//  Created by Juyeop Kim on 2023/11/05.
//

#include "smm_common.h"
#include "smm_object.h"
#include <string.h>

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

//one structure for all game objects (board node, food card, festival card, grade history)
//  - this structure is visible only in this file
typedef struct smmObject {
    char name[MAX_CHARNAME];    //node name / food name / mission string / lecture name
    smmObjKind_e objKind;       //kind of the object
    int type;                   //node type (board node only)
    int credit;                 //credit (board node, grade)
    int energy;                 //energy (board node, food card)
    int grade;                  //grade (grade only)
} smmObject_t;


//object generation
void* smmObj_genObject(char* name, smmObjKind_e objKind, int type, int credit, int energy, int grade)
{
    smmObject_t* ptr = (smmObject_t*)malloc(sizeof(smmObject_t));
    
    if (ptr == NULL)
        return NULL;
    
    strncpy(ptr->name, name, MAX_CHARNAME-1);
    ptr->name[MAX_CHARNAME-1] = '\0';
    ptr->objKind = objKind;
    ptr->type = type;
    ptr->credit = credit;
    ptr->energy = energy;
    ptr->grade = grade;
    
    return (void*)ptr;
}


//member retrieving
char* smmObj_getObjectName(void* obj)
{
    return ((smmObject_t*)obj)->name;
}

int smmObj_getObjectKind(void* obj)
{
    return (int)((smmObject_t*)obj)->objKind;
}

int smmObj_getObjectType(void* obj)
{
    return ((smmObject_t*)obj)->type;
}

int smmObj_getObjectCredit(void* obj)
{
    return ((smmObject_t*)obj)->credit;
}

int smmObj_getObjectEnergy(void* obj)
{
    return ((smmObject_t*)obj)->energy;
}

int smmObj_getObjectGrade(void* obj)
{
    return ((smmObject_t*)obj)->grade;
}


//element to string
char* smmObj_getTypeName(int type)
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
