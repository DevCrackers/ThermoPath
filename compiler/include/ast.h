
#ifndef AST_H
#define AST_H

#include <stddef.h>

/* A pedestrian zone */
typedef struct {
    char *name;
    double heat;
    double shade;
    int water_available;
} ZoneNode;

/* A walking route containing multiple zones */
typedef struct {
    char *name;
    char **zone_names;
    size_t zone_count;
} RouteNode;

/* Route evaluation policy */
typedef struct {
    char *name;
    double max_heat;
    double min_shade;
    int require_water;
} PolicyNode;

/* Complete ThermoPath program */
typedef struct {
    char *program_name;
    char *city_name;

    ZoneNode *zones;
    size_t zone_count;

    RouteNode *routes;
    size_t route_count;

    PolicyNode policy;

    char *evaluation_policy;
} ProgramNode;

/* AST management functions */
ProgramNode *ast_create_program(void);

void ast_free_program(ProgramNode *program);

/* Print the AST in a readable tree form */
void ast_print(const ProgramNode *program);

#endif
