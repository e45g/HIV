#include <X11/keysym.h>
#include <stdio.h>
#include <math.h>
#include "linx.h"

#define SIZE 1000
#define CENTER (SIZE/2)
#define BLOCK_SIZE (int)(SIZE/4)
#define DIM 4

#define deg2rad(deg) (deg*M_PI/180)

static float axes[DIM][DIM];

static int plane_a = 0;
static int plane_b = 1;

static unsigned long iter = 0;
static unsigned short rotation = 0;

void init_axes() {
    for(int i = 0; i < DIM; i++) {
        for(int j = 0; j < DIM; j++) {
            axes[i][j] = i == j ? 1.0 : 0.0;
        }
    }
}

void project_vector(float vec[DIM], int *sx, int *sy, float cx, float cy) {
    *sx = CENTER + (int)((vec[0] - cx) * BLOCK_SIZE);
    *sy = CENTER - (int)((vec[1] - cy) * BLOCK_SIZE);
}

void rotate_axes(int a, int b, float angle) {
    float c = cosf(deg2rad(angle));
    float s = sinf(deg2rad(angle));
    for(int i = 0; i < DIM; i++) {
        float va = axes[i][a];
        float vb = axes[i][b];

        axes[i][a] = c * va - s * vb;
        axes[i][b] = s * va + c * vb;
    }
}


void draw(linx_t *linx) {
    if(iter % 10 && rotation) {
        rotate_axes(plane_a, plane_b, 2);

        int p = 1;
        if(plane_b == p || plane_a == p) p++;
        rotate_axes(plane_b, p, 2);
    }
    iter++;

    char dim_txt[256];
    char plane_txt[256];

    snprintf(dim_txt, sizeof(dim_txt), "dimensions: %d", DIM);

    char axis_a_name[16], axis_b_name[16];
    if (plane_a < 4) {
        snprintf(axis_a_name, sizeof(axis_a_name), "%c", 'X' + plane_a);
    } else {
        snprintf(axis_a_name, sizeof(axis_a_name), "%d", plane_a);
    }

    if (plane_b < 3) {
        snprintf(axis_b_name, sizeof(axis_b_name), "%c", 'X' + plane_b);
    } else {
        snprintf(axis_b_name, sizeof(axis_b_name), "%d", plane_b);
    }

    snprintf(plane_txt, sizeof(plane_txt), "rotating around: %s%s",
             axis_a_name, axis_b_name);

    linx_string(linx, 10, 10, dim_txt);
    linx_string(linx, 10, 30, plane_txt);
    linx_string(linx, 10, 50, "Left/Right: rotate current plane");
    linx_string(linx, 10, 70, "Up/Down: rotate perpendicular plane");
    linx_string(linx, 10, 90, "O: change rotation plane");
    linx_string(linx, 10, 110, "P: toggle automatic rotation");
    linx_string(linx, 10, 130, "R: reset");

    float centroid[DIM] = {0};
    int total = 1 << DIM;

    for(int i = 0; i < total; i++) {
        float vec[DIM] = {0};
        for(int k = 0; k < DIM; k++) {
            if(i & (1<<k)) {
                for(int j = 0; j < DIM; j++) vec[j] += axes[k][j];
            }
        }
        for(int j = 0; j < DIM; j++) centroid[j] += vec[j];
    }
    for(int j = 0; j < DIM; j++) centroid[j] /= total;

    for(int i = 0; i < total; i++) {
        float vec[DIM] = {0};
        for(int k = 0; k < DIM; k++) {
            if(i & (1<<k)) {
                for(int j = 0; j < DIM; j++) {
                    vec[j] += axes[k][j];
                }
            }
        }

        int x, y;
        project_vector(vec, &x, &y, centroid[0], centroid[1]);

        for(int k = 0; k < DIM; k++) {
            int adj = i ^ (1<<k);
            if(i < adj) {
                float vec2[DIM] = {0};
                for(int j = 0; j < DIM; j++) {
                    vec2[j] = vec[j] + axes[k][j];
                }
                int x2, y2;
                project_vector(vec2, &x2, &y2, centroid[0], centroid[1]);
                linx_drawline(linx, x, y, x2, y2);
            }
        }
    }
}

void on_key(linx_t *lx, XKeyEvent *ev) {
    (void)lx;
    KeySym sym = XLookupKeysym(ev, 0);
    switch(sym) {
        case XK_Left: {
            rotate_axes(plane_a, plane_b, 5);
            break;
        }

        case XK_Right: {
            rotate_axes(plane_a, plane_b, -5);
            break;
        }

        case XK_Up: {
            int p = 1;
            if(plane_b == p || plane_a == p) p ++;
            rotate_axes(plane_b, p, 5);
            break;
        }

        case XK_Down: {
            int p = 1;
            if(plane_b == p || plane_a == p) p ++;
            rotate_axes(plane_b, p, -5);
            break;
        }

        case XK_O:
        case XK_o: {
            plane_b = (plane_b+1) % DIM;
            if(plane_b == plane_a) plane_b = (plane_b+1) % DIM;
            break;
        }

        case XK_P:
        case XK_p: {
            rotation = !rotation;
            break;
        }

        case XK_r: {
            init_axes();
            break;
        }
    }
}

int main(void) {
    init_axes();

    linx_t *linx = linx_init(SIZE, SIZE, "hehe");
    linx_mainloop(linx, draw, on_key);
    linx_close(linx);
    return 0;
}
