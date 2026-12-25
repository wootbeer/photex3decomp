/* level.c: what a level is made of, as in its .lvl file. */
typedef struct {
    int kind;                   /* 1: a tunnel */
    char briefingFile[40];
    char files[15][40];         /* 0 ground or tunnel, 1 texture numbers, 2 palette, 3 textures, 4 and 5 sky, 6 enemies, 7 goals,
                                   8 music, 9 fog, 10 light, 11 quakes (.qke), 12 things to find, 13 moving textures, 14 tunnels */
    VEC lightVector;
    int ambientLight;
    VEC bossLightVector;        /* and what drawGroundWithCeiling has instead */
    int bossAmbientLight, fogColor;
    char story[5][40];          /* the films before and after the mission, the story's film, its text and the text at the end */
} LEVEL;
