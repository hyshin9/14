//  smm_object.c
//  SMMarble

#include "smm_common.h"
#include "smm_object.h"
#include <string.h>

typedef struct {
    char name[MAX_CHARNAME];
    smmObjectKind_e kind;
    smmNode_e nodeType;
    int credit;
    int energy;
    smmGrade_e grade;
} smmObject_t;

static const char *const smmNodeName[] = {
    "lecture", "restaurant", "laboratory", "home",
    "experiment", "food chance", "festival"
};

static const char *const smmGradeName[] = {
    "A+", "A0", "A-", "B+", "B0", "B-", "C+", "C0", "C-"
};

void *smmObj_genObject(const char *name, smmObjectKind_e kind, smmNode_e nodeType,
                       int credit, int energy, smmGrade_e grade)
{
    smmObject_t *obj;
    if (name == NULL || strlen(name) >= MAX_CHARNAME
        || kind < SMMOBJ_NODE || kind > SMMOBJ_GRADE
        || nodeType < SMMNODE_LECTURE || nodeType > SMMNODE_FESTIVAL
        || grade < SMMGRADE_A_PLUS || grade > SMMGRADE_C_MINUS)
        return NULL;

    obj = malloc(sizeof(*obj));
    if (obj == NULL)
        return NULL;

    memcpy(obj->name, name, strlen(name) + 1);
    obj->kind = kind;
    obj->nodeType = nodeType;
    obj->credit = credit;
    obj->energy = energy;
    obj->grade = grade;
    return obj;
}

smmObjectKind_e smmObj_getObjectKind(const void *obj)
{
    return ((const smmObject_t *)obj)->kind;
}

const char *smmObj_getObjectName(const void *obj)
{
    return ((const smmObject_t *)obj)->name;
}

smmNode_e smmObj_getNodeType(const void *obj)
{
    return ((const smmObject_t *)obj)->nodeType;
}

int smmObj_getObjectCredit(const void *obj)
{
    return ((const smmObject_t *)obj)->credit;
}

int smmObj_getObjectEnergy(const void *obj)
{
    return ((const smmObject_t *)obj)->energy;
}

smmGrade_e smmObj_getObjectGrade(const void *obj)
{
    return ((const smmObject_t *)obj)->grade;
}

const char *smmObj_getNodeName(smmNode_e type)
{
    return type >= SMMNODE_LECTURE && type <= SMMNODE_FESTIVAL
        ? smmNodeName[type] : "unknown";
}

const char *smmObj_getGradeName(smmGrade_e grade)
{
    return grade >= SMMGRADE_A_PLUS && grade <= SMMGRADE_C_MINUS
        ? smmGradeName[grade] : "unknown";
}