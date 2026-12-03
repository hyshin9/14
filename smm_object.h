//  smm_object.h
//  SMMarble object
//  Data is encapsulated: the structure is defined in smm_object.c only.

#ifndef smm_object_h
#define smm_object_h

typedef enum {
    SMMNODE_LECTURE = 0,
    SMMNODE_RESTAURANT = 1,
    SMMNODE_LABORATORY = 2,
    SMMNODE_HOME = 3,
    SMMNODE_EXPERIMENT = 4,
    SMMNODE_FOODCHANCE = 5,
    SMMNODE_FESTIVAL = 6
} smmNode_e;

typedef enum {
    SMMGRADE_A_PLUS = 0, SMMGRADE_A_ZERO, SMMGRADE_A_MINUS,
    SMMGRADE_B_PLUS, SMMGRADE_B_ZERO, SMMGRADE_B_MINUS,
    SMMGRADE_C_PLUS, SMMGRADE_C_ZERO, SMMGRADE_C_MINUS
} smmGrade_e;

typedef enum {
    SMMOBJ_NODE, SMMOBJ_FOODCARD, SMMOBJ_FESTCARD, SMMOBJ_GRADE
} smmObjectKind_e;

void *smmObj_genObject(const char *name, smmObjectKind_e kind, smmNode_e nodeType,
                       int credit, int energy, smmGrade_e grade);
smmObjectKind_e smmObj_getObjectKind(const void *obj);
const char *smmObj_getObjectName(const void *obj);
smmNode_e smmObj_getNodeType(const void *obj);
int smmObj_getObjectCredit(const void *obj);
int smmObj_getObjectEnergy(const void *obj);
smmGrade_e smmObj_getObjectGrade(const void *obj);
const char *smmObj_getNodeName(smmNode_e type);
const char *smmObj_getGradeName(smmGrade_e grade);

#endif