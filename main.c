//  main.c
//  SMMarble
//  Completed from the supplied teaching skeleton.

#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <string.h>
#include <time.h>
#include "smm_object.h"
#include "smm_database.h"
#include "smm_common.h"

#define BOARDFILEPATH "marbleBoardConfig.txt"
#define FOODFILEPATH "marbleFoodConfig.txt"
#define FESTFILEPATH "marbleFestivalConfig.txt"

typedef struct {
    char name[MAX_CHARNAME];
    int position;
    int energy;
    int credits;
    int experimenting;
    int experiment_target;
    int graduated;
} player_t;

static int board_nr;
static int food_nr;
static int festival_nr;
static int player_nr;
static int laboratory_index = -1;
static int stop_requested;
static int game_error;
static player_t *players;

static int readLine(char *buffer, size_t size)
{
    size_t len;
    int c;

    if (fgets(buffer, (int)size, stdin) == NULL)
        return 0;

    len = strlen(buffer);
    if (len != 0 && buffer[len - 1] == '\n') {
        buffer[--len] = '\0';
        if (len != 0 && buffer[len - 1] == '\r')
            buffer[len - 1] = '\0';
    } else {
        while ((c = getchar()) != '\n' && c != EOF) {}
    }
    return 1;
}

static int restIsComment(const char *text)
{
    while (isspace((unsigned char)*text))
        ++text;
    return *text == '\0' || *text == '#';
}

static int addObject(int list_nr, const char *name, smmObjectKind_e kind,
                     smmNode_e type, int credit, int energy, smmGrade_e grade)
{
    void *obj = smmObj_genObject(name, kind, type, credit, energy, grade);

    if (obj == NULL) {
        fputs("[ERROR] Failed to allocate an object.\n", stderr);
        return 0;
    }
    if (smmdb_addTail(list_nr, obj) != 0) {
        free(obj);
        return 0;
    }
    return 1;
}

static int readConfig(const char *path, int list_nr)
{
    FILE *fp = fopen(path, "r");
    char line[512], name[MAX_CHARNAME];
    int line_nr = 0;

    if (fp == NULL) {
        fprintf(stderr,
                "[ERROR] Cannot open %s. Keep it next to the executable.\n",
                path);
        return 0;
    }

    while (fgets(line, sizeof(line), fp) != NULL) {
        int type = 0, credit = 0, energy = 0, consumed = 0, fields;
        size_t len;

        ++line_nr;
        len = strlen(line);

        if (len != 0 && line[len - 1] != '\n' && !feof(fp)) {
            fprintf(stderr, "[ERROR] %s:%d: line too long.\n",
                    path, line_nr);
            fclose(fp);
            return 0;
        }

        if (line_nr == 1 && len >= 3
            && (unsigned char)line[0] == 0xEF
            && (unsigned char)line[1] == 0xBB
            && (unsigned char)line[2] == 0xBF)
            memmove(line, line + 3, len - 2);

        if (restIsComment(line))
            continue;

        if (list_nr == LISTNO_NODE) {
            fields = sscanf(line, "%199s %d %d %d %n", name,
                            &type, &credit, &energy, &consumed);

            if (fields != 4 || !restIsComment(line + consumed)
                || type < SMMNODE_LECTURE || type > SMMNODE_FESTIVAL
                || credit < 0
                || (type == SMMNODE_LECTURE && credit == 0)
                || (board_nr == 0 && type != SMMNODE_HOME)
                || (board_nr != 0 && type == SMMNODE_HOME))
                goto bad_line;

            if (type == SMMNODE_LABORATORY && laboratory_index < 0)
                laboratory_index = board_nr;

            if (!addObject(list_nr, name, SMMOBJ_NODE, (smmNode_e)type,
                           type == SMMNODE_LECTURE ? credit : 0,
                           energy, SMMGRADE_A_PLUS))
                goto failure;

            ++board_nr;

        } else if (list_nr == LISTNO_FOODCARD) {
            fields = sscanf(line, "%199s %d %n",
                            name, &energy, &consumed);

            if (fields != 2 || !restIsComment(line + consumed))
                goto bad_line;

            if (!addObject(list_nr, name, SMMOBJ_FOODCARD,
                           SMMNODE_FOODCHANCE, 0, energy,
                           SMMGRADE_A_PLUS))
                goto failure;

            ++food_nr;

        } else {
            fields = sscanf(line, "%199s %n", name, &consumed);

            if (fields != 1 || !restIsComment(line + consumed))
                goto bad_line;

            if (!addObject(list_nr, name, SMMOBJ_FESTCARD,
                           SMMNODE_FESTIVAL, 0, 0,
                           SMMGRADE_A_PLUS))
                goto failure;

            ++festival_nr;
        }
        continue;

bad_line:
        fprintf(stderr, "[ERROR] %s:%d: invalid config entry.\n",
                path, line_nr);
failure:
        fclose(fp);
        return 0;
    }

    if (ferror(fp)) {
        fprintf(stderr, "[ERROR] Failed to read %s.\n", path);
        fclose(fp);
        return 0;
    }

    fclose(fp);
    return 1;
}

static int validateBoard(void)
{
    int i, total_credits = 0, has_experiment = 0;

    for (i = 0; i < board_nr; ++i) {
        void *node = smmdb_getData(LISTNO_NODE, i);

        if (smmObj_getNodeType(node) == SMMNODE_LECTURE) {
            int credit = smmObj_getObjectCredit(node);
            if (credit > INT_MAX - total_credits)
                return 0;
            total_credits += credit;
        }

        if (smmObj_getNodeType(node) == SMMNODE_EXPERIMENT)
            has_experiment = 1;
    }

    if (board_nr < 2 || total_credits < GRADUATE_CREDIT
        || (has_experiment && laboratory_index < 0)) {
        fputs("[ERROR] Board needs a home, enough lecture credits and an experiment destination.\n",
              stderr);
        return 0;
    }
    return 1;
}

static int readPlayerCount(void)
{
    char input[64], *end;
    long count;

    for (;;) {
        printf("Number of players (2-%d): ", MAX_PLAYER);

        if (!readLine(input, sizeof(input)))
            return 0;

        errno = 0;
        count = strtol(input, &end, 10);

        while (isspace((unsigned char)*end))
            ++end;

        if (errno == 0 && end != input && *end == '\0'
            && count >= 2 && count <= MAX_PLAYER)
            return (int)count;

        puts("Enter a number in the indicated range.");
    }
}

static int generatePlayers(int n, int initEnergy)
{
    int i;

    players = calloc((size_t)n, sizeof(*players));
    if (players == NULL)
        return 0;

    player_nr = n;

    for (i = 0; i < n; ++i) {
        printf("Player %d name: ", i + 1);

        if (!readLine(players[i].name, sizeof(players[i].name)))
            return 0;

        if (players[i].name[0] == '\0')
            snprintf(players[i].name, sizeof(players[i].name),
                     "Player%d", i + 1);

        players[i].energy = initEnergy;
    }
    return 1;
}

static void printBoard(void)
{
    int i;

    puts("\n============= SM MARBLE BOARD =============");

    for (i = 0; i < board_nr; ++i) {
        void *node = smmdb_getData(LISTNO_NODE, i);

        printf("%2d: %s (%s), credit %d, energy %d\n",
               i,
               smmObj_getObjectName(node),
               smmObj_getNodeName(smmObj_getNodeType(node)),
               smmObj_getObjectCredit(node),
               smmObj_getObjectEnergy(node));
    }
}

static int isGraduated(void)
{
    int i;

    for (i = 0; i < player_nr; ++i) {
        if (players[i].graduated)
            return 1;
    }
    return 0;
}

static void printPlayerStatus(void)
{
    int i;

    puts("\n[All player status]");

    for (i = 0; i < player_nr; ++i) {
        void *node = smmdb_getData(LISTNO_NODE, players[i].position);

        printf("%s: %s (square %d), experiment %s, credits %d/%d, energy %d\n",
               players[i].name,
               smmObj_getObjectName(node),
               players[i].position,
               players[i].experimenting ? "in progress" : "no",
               players[i].credits,
               GRADUATE_CREDIT,
               players[i].energy);
    }
}

static double calcAverageGrade(int player)
{
    static const double grade_points[] = {
        4.3, 4.0, 3.7, 3.3, 3.0, 2.7, 2.3, 2.0, 1.7
    };
    int i, credits = 0;
    int list_nr = LISTNO_OFFSET_GRADE + player;
    double weighted_points = 0.0;

    for (i = 0; i < smmdb_len(list_nr); ++i) {
        void *record = smmdb_getData(list_nr, i);
        int course_credits = smmObj_getObjectCredit(record);
        smmGrade_e grade = smmObj_getObjectGrade(record);

        weighted_points += grade_points[grade] * course_credits;
        credits += course_credits;
    }

    return credits > 0 ? weighted_points / credits : 0.0;
}

static void printGrades(int player)
{
    int i;
    int list_nr = LISTNO_OFFSET_GRADE + player;

    printf("\n=== Grade history: %s ===\n", players[player].name);

    if (smmdb_len(list_nr) == 0)
        puts("No courses taken yet.");

    for (i = 0; i < smmdb_len(list_nr); ++i) {
        void *grade = smmdb_getData(list_nr, i);

        printf("  %s : %d credits / %s\n",
               smmObj_getObjectName(grade),
               smmObj_getObjectCredit(grade),
               smmObj_getGradeName(smmObj_getObjectGrade(grade)));
    }

    printf("Total credits: %d / %d | GPA: %.2f\n",
           players[player].credits,
           GRADUATE_CREDIT,
           calcAverageGrade(player));
}

static void *findGrade(int player, const char *lectureName)
{
    int i;
    int list_nr = LISTNO_OFFSET_GRADE + player;

    for (i = 0; i < smmdb_len(list_nr); ++i) {
        void *record = smmdb_getData(list_nr, i);

        if (strcmp(smmObj_getObjectName(record), lectureName) == 0)
            return record;
    }
    return NULL;
}

static void startExperiment(int player)
{
    players[player].experimenting = 1;
    players[player].position = laboratory_index;
    players[player].experiment_target = rand() % MAX_DIE + 1;

    printf("Move to %s. Experiment needs a die roll of at least %d.\n",
           smmObj_getObjectName(
               smmdb_getData(LISTNO_NODE, laboratory_index)),
           players[player].experiment_target);
}

static void goForward(int player, int step)
{
    int i;

    for (i = 0; i < step; ++i) {
        void *node;

        players[player].position =
            (players[player].position + 1) % board_nr;
        node = smmdb_getData(LISTNO_NODE, players[player].position);

        printf(" -> %s\n", smmObj_getObjectName(node));

        if (players[player].position == 0) {
            int recharge = smmObj_getObjectEnergy(node);
            players[player].energy += recharge;

            printf("Home: energy %+d => %d\n",
                   recharge, players[player].energy);

            if (i == step - 1
                && players[player].credits >= GRADUATE_CREDIT) {
                players[player].graduated = 1;

                printf("\n*** %s graduated by returning home! ***\n\n",
                       players[player].name);
                printf("===== WINNER: %s =====\n",
                       players[player].name);

                printGrades(player);
                return;
            }
        }
    }
}

static int takeLecture(int player, const char *lectureName,
                       int credit, int energy)
{
    smmGrade_e grade = (smmGrade_e)(rand() % 9);

    if (!addObject(LISTNO_OFFSET_GRADE + player, lectureName,
                   SMMOBJ_GRADE, SMMNODE_LECTURE,
                   credit, 0, grade))
        return 0;

    players[player].energy -= energy;
    players[player].credits += credit;

    printf("Completed %s: %d credits, grade %s, energy %d\n",
           lectureName,
           credit,
           smmObj_getGradeName(grade),
           players[player].energy);
    return 1;
}

int rolldie(int player)
{
    char input[64];

    for (;;) {
        printf("%s: Enter to roll, g for grades, q to quit > ",
               players[player].name);

        if (!readLine(input, sizeof(input))) {
            stop_requested = 1;
            return 0;
        }

        if (input[0] == '\0')
            return rand() % MAX_DIE + 1;

        if (strcmp(input, "g") == 0 || strcmp(input, "G") == 0) {
            printGrades(player);
            continue;
        }

        if (strcmp(input, "q") == 0 || strcmp(input, "Q") == 0) {
            stop_requested = 1;
            return 0;
        }

        puts("Press Enter, g or q.");
    }
}

static int chooseLecture(void)
{
    char input[64];

    for (;;) {
        printf("Take lecture (t) or drop (d)? ");

        if (!readLine(input, sizeof(input))) {
            stop_requested = 1;
            return 0;
        }

        if (strcmp(input, "t") == 0 || strcmp(input, "T") == 0)
            return 1;

        if (strcmp(input, "d") == 0 || strcmp(input, "D") == 0)
            return 0;

        puts("Enter t or d.");
    }
}

static void actionNode(int player)
{
    void *node = smmdb_getData(LISTNO_NODE, players[player].position);
    smmNode_e type = smmObj_getNodeType(node);
    const char *name = smmObj_getObjectName(node);
    int cost = smmObj_getObjectEnergy(node);

    printf("Destination: %s (%s)\n",
           name, smmObj_getNodeName(type));

    switch (type) {
    case SMMNODE_LECTURE:
        if (findGrade(player, name) != NULL) {
            puts("Already taken: no duplicate credits.");
        } else if (players[player].energy < cost) {
            puts("Not enough energy to take this lecture.");
        } else if (chooseLecture()) {
            if (!takeLecture(player, name,
                             smmObj_getObjectCredit(node), cost))
                game_error = 1;
        } else if (!stop_requested) {
            puts("Lecture dropped.");
        }
        break;

    case SMMNODE_RESTAURANT:
        players[player].energy += cost;
        printf("Restaurant: energy %+d => %d\n",
               cost, players[player].energy);
        break;

    case SMMNODE_LABORATORY:
        puts("Not currently experimenting.");
        break;

    case SMMNODE_HOME:
        break;

    case SMMNODE_EXPERIMENT:
        startExperiment(player);
        break;

    case SMMNODE_FOODCHANCE: {
        void *food =
            smmdb_getData(LISTNO_FOODCARD, rand() % food_nr);
        int amount = smmObj_getObjectEnergy(food);

        players[player].energy += amount;
        printf("Food card: %s, energy %+d => %d\n",
               smmObj_getObjectName(food),
               amount,
               players[player].energy);
        break;
    }

    case SMMNODE_FESTIVAL: {
        char input[64];
        void *card =
            smmdb_getData(LISTNO_FESTCARD, rand() % festival_nr);

        printf("Festival mission: %s\n",
               smmObj_getObjectName(card));
        printf("Complete the mission, then press Enter > ");

        if (!readLine(input, sizeof(input)))
            stop_requested = 1;
        break;
    }

    default:
        game_error = 1;
        break;
    }
}

int main(int argc, const char *argv[])
{
    int turn = 0;
    int result = EXIT_FAILURE;
    void *home;
    (void)argv;

    if (argc != 1) {
        fputs("Run from the directory containing the three config files.\n",
              stderr);
        return EXIT_FAILURE;
    }

    srand((unsigned)time(NULL));

    puts("Reading board component...");
    if (!readConfig(BOARDFILEPATH, LISTNO_NODE)
        || !validateBoard())
        goto finish;
    printf("Total number of board nodes: %d\n", board_nr);

    puts("Reading food card component...");
    if (!readConfig(FOODFILEPATH, LISTNO_FOODCARD)
        || food_nr == 0)
        goto finish;
    printf("Total number of food cards: %d\n", food_nr);

    puts("Reading festival card component...");
    if (!readConfig(FESTFILEPATH, LISTNO_FESTCARD)
        || festival_nr == 0)
        goto finish;
    printf("Total number of festival cards: %d\n", festival_nr);

    player_nr = readPlayerCount();
    if (player_nr == 0)
        goto finish;

    home = smmdb_getData(LISTNO_NODE, 0);

    if (!generatePlayers(player_nr,
                         smmObj_getObjectEnergy(home))) {
        fputs("[ERROR] Failed to create players.\n", stderr);
        goto finish;
    }

    printBoard();

    while (!isGraduated() && !stop_requested && !game_error) {
        int player = turn % player_nr;
        int die_result;

        printf("\n======= %s's turn =======\n",
               players[player].name);
        printPlayerStatus();

        die_result = rolldie(player);
        if (stop_requested)
            break;

        printf("Die result: %d\n", die_result);

        if (players[player].experimenting) {
            void *lab =
                smmdb_getData(LISTNO_NODE,
                              players[player].position);
            int cost = smmObj_getObjectEnergy(lab);

            players[player].energy -= cost;
            printf("Experiment attempt: energy -%d => %d\n",
                   cost, players[player].energy);

            if (die_result < players[player].experiment_target) {
                printf("Experiment failed (need %d). Stay in the laboratory.\n",
                       players[player].experiment_target);
                ++turn;
                continue;
            }

            players[player].experimenting = 0;
            puts("Experiment succeeded! Move with this die result.");
        }

        goForward(player, die_result);

        if (players[player].graduated)
            break;

        actionNode(player);
        ++turn;
    }

    if (game_error) {
        fputs("[ERROR] Game stopped because of an allocation or data error.\n",
              stderr);
    } else {
        if (stop_requested)
            puts("Game stopped.");
        result = EXIT_SUCCESS;
    }

finish:
    free(players);
    return result;
}