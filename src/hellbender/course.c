#include "game.h"
#include <string.h>

/* The courses that enemies follow, up to 20 in a level. The names are those that writeCourse writes: the count of the
   points, 1 for a course on the ground, 1 for one that begins again after its end */
typedef struct { int groundCourse, count, periodic; VEC points[150]; } COURSE;
typedef struct { int command, count, v[2]; } LINES;
typedef struct { int command, color; } COLOR;

VEC coursePointAhead(ENEMY *e, COURSE *course, int ahead);
void drawCourse(COURSE *course);
void curvePlaces();             /* it wants t as a float and is given a double here */
extern COURSE trail;

COURSE courses[20];
int courseCount = 0;

int recordingCourse;

void clearRecordedCourse(void)
{
    trail.count = 0;
}

void clearCourses(void)
{
    int i;

    for (i = 0; i < 20; i++)
        courses[i].count = 0;
    courseCount = 0;
}

void readCourse(char *name)
{
    int i, j, n;
    char s[80];
    FILE *f;

    if (strlen(name)) {
        f = openFile("data", name, "rt");
        if (!f)
            error("Unable to load course file.");
        for (i = 0; i < 20; i++) {
            courses[i].count = 0;
            courses[i].groundCourse = 0;
        }
        n = 0;
        fscanf(f, "%d\n", &n);
        for (i = 0; i < n; i++) {
            fgets(s, 80, f);
            fgets(s, 80, f);
            fscanf(f, "%d,%d,%d\n", &courses[i].count, &courses[i].groundCourse, &courses[i].periodic);
            for (j = 0; j < courses[i].count; j++) {
                VEC *point = &courses[i].points[j];

                fscanf(f, "%d,%d,%d\n", &point->x, &point->y, &point->z);
            }
        }
        fclose(f);
        courseCount = n;
    }
}

/* Of the level editor. Nothing calls it */
void writeCourse(char *name)
{
    int i, j;
    FILE *f;

    if (strlen(name)) {
        f = openFile("data", name, "wt");
        if (!f)
            error("Unable to save course to disk.");
        fprintf(f, "%d\n", courseCount);
        for (i = 0; i < courseCount; i++) {
            fprintf(f, "*********************************************\n");
            fprintf(f, "numPoints,groundCourse,periodic\n", i + 1);
            fprintf(f, "%d,%d,%d\n", courses[i].count, courses[i].groundCourse, courses[i].periodic);
            for (j = 0; j < courses[i].count; j++) {
                VEC *point = &courses[i].points[j];

                fprintf(f, "%d,%d,%d\n", point->x, point->y, point->z);
            }
        }
        fclose(f);
    }
}

/* What it is for is not known; nothing calls it */
int sameCourse(int n)
{
    return n;
}

COURSE *findCourse(int number)
{
    if (number == -1)
        return 0;
    return &courses[number];
}

/* For the developers: all courses as lines */
void drawCourses(void)
{
    int i;

    for (i = 0; i < courseCount; i++)
        drawCourse(&courses[i]);
}

void drawCourse(COURSE *course)
{
    CAMERA camera;
    VEC zero;
    LINES line;
    COLOR command;
    int i;

    if (course->count < 2)
        return;
    line.count = 2;
    line.v[0] = 0;
    line.v[1] = 1;
    command.color = 1;
    color((int *)&command);
    zero.x = zero.y = zero.z = 0;
    for (i = 1; i < course->count; i++) {
        camera.at.x = course->points[i - 1].x;
        camera.at.y = course->points[i - 1].y;
        camera.at.z = course->points[i - 1].z;
        setPlace((int *)&camera);
        worldToView(0, &zero);
        camera.at.x = course->points[i].x;
        camera.at.y = course->points[i].y;
        camera.at.z = course->points[i].z;
        setPlace((int *)&camera);
        worldToView(1, &zero);
        lines((int *)&line);
    }
    if (course->periodic) {
        camera.at.x = course->points[i - 1].x;
        camera.at.y = course->points[i - 1].y;
        camera.at.z = course->points[i - 1].z;
        setPlace((int *)&camera);
        worldToView(0, &zero);
        camera.at.x = course->points[0].x;
        camera.at.y = course->points[0].y;
        camera.at.z = course->points[0].z;
        setPlace((int *)&camera);
        worldToView(1, &zero);
        lines((int *)&line);
    }
}

/* The curve through the next points of an enemy's course. Nothing calls it */
void drawCurve(COURSE *course, ENEMY *enemy)
{
    float a, b, g, d, t, x3, x2, x1, x0, y3, y2, y1, y0, z3, z2, z1, z0;
    VEC p0, p1, p2, p3, last, p, zero;
    CAMERA camera;
    LINES line;
    COLOR command;

    if (course->count < 3)
        return;
    line.count = 2;
    line.v[0] = 0;
    line.v[1] = 1;
    command.color = 1;
    color((int *)&command);
    p = coursePointAhead(enemy, course, -1);
    last = p;
    p0 = coursePointAhead(enemy, course, -1);
    p1 = coursePointAhead(enemy, course, 0);
    p2 = coursePointAhead(enemy, course, 1);
    p3 = coursePointAhead(enemy, course, 2);
    t = 0;
    x3 = p3.x;
    x2 = p2.x;
    x1 = p1.x;
    x0 = p0.x;
    y3 = p3.y;
    y2 = p2.y;
    y1 = p1.y;
    y0 = p0.y;
    z3 = p3.z;
    z2 = p2.z;
    z1 = p1.z;
    z0 = p0.z;
    do {
        double t2 = t;

        curvePlaces(&a, &b, &g, &d, t2);
        p.x = (int)(d * x3 + g * x2 + b * x1 + a * x0) << 6 >> 6;
        p.y = (int)(d * y3 + g * y2 + b * y1 + a * y0) << 6 >> 6;
        p.z = (int)(d * z3 + g * z2 + b * z1 + a * z0) << 6 >> 6;
        zero.x = zero.y = zero.z = 0;
        camera.at.x = p.x;
        camera.at.y = p.y;
        camera.at.z = p.z;
        setPlace((int *)&camera);
        worldToView(0, &zero);
        camera.at.x = last.x;
        camera.at.y = last.y;
        camera.at.z = last.z;
        setPlace((int *)&camera);
        worldToView(1, &zero);
        lines((int *)&line);
        last = p;
        t = t2 + 0.05;
    } while (t <= 1.0);
}

/* Nothing calls it; the name is ours */
int noCurve(void)
{
    return 0;
}
