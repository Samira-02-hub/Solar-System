// 3D Solar System (Advanced) - OpenGL + FreeGLUT (Code::Blocks)
//
// Features:
//   * Mouse camera: left-drag = rotate, wheel = zoom
//   * Click a planet (or the Sun) to see an info panel; right-click to deselect
//   * Textures: loads textures/<name>.bmp (24-bit BMP) if present,
//     otherwise generates a procedural texture automatically
//   * Follow mode (F), planet labels (N), orbit lines (O), lighting (L)
//
// Link order in Code::Blocks: freeglut, opengl32, glu32, winmm, gdi32

#ifdef __EMSCRIPTEN__
  #include <GL/glut.h>
#else
  #include <GL/freeglut.h>
#endif

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

const float PI = 3.14159265f;

enum { K_ROCKY, K_EARTH, K_GAS, K_ICE, K_SUN, K_MOON };

struct Body {
    const char* name;
    const char* file;           // textures/<file>.bmp
    float dist, size, orbitSpeed, spinSpeed, tilt;
    float r, g, b;              // fallback color (no texture)
    int kind;                   // procedural texture type
    const char* diameter;
    const char* distance;
    const char* period;
    const char* moons;
    const char* fact;
    float angle, spin;
};

// index 0 = Sun, 1..8 = planets
Body B[9] = {
    {"Sun",     "sun",     0,  4.0f, 0.0f,    0.2f,  0.0f, 1.00f,0.85f,0.10f, K_SUN,
        "1,392,700 km", "0 (center)", "n/a (spins in ~25 days)", "n/a",
        "Holds 99.8% of the Solar System's mass", 0, 0},
    {"Mercury", "mercury", 7,  0.5f, 4.15f,   0.5f,  0.0f, 0.70f,0.70f,0.70f, K_ROCKY,
        "4,879 km", "57.9 million km", "88 days", "0",
        "Smallest planet; extreme day/night swings", 0, 0},
    {"Venus",   "venus",  10,  0.9f, 1.62f,  -0.3f,  0.0f, 1.00f,0.80f,0.40f, K_ROCKY,
        "12,104 km", "108.2 million km", "225 days", "0",
        "Hottest planet (~465 C) and spins backwards", 60, 0},
    {"Earth",   "earth",  14,  1.0f, 1.00f,   3.0f, 23.5f, 0.20f,0.50f,1.00f, K_EARTH,
        "12,742 km", "149.6 million km", "365 days", "1",
        "The only known planet with life", 120, 0},
    {"Mars",    "mars",   18,  0.7f, 0.53f,   2.9f, 25.0f, 1.00f,0.30f,0.20f, K_ROCKY,
        "6,779 km", "227.9 million km", "687 days", "2",
        "Home of Olympus Mons, the tallest volcano", 200, 0},
    {"Jupiter", "jupiter",25,  2.2f, 0.084f,  7.0f,  3.0f, 0.85f,0.65f,0.45f, K_GAS,
        "139,820 km", "778.5 million km", "11.9 years", "90+",
        "Great Red Spot is a storm bigger than Earth", 250, 0},
    {"Saturn",  "saturn", 33,  1.9f, 0.034f,  6.5f, 27.0f, 0.90f,0.80f,0.55f, K_GAS,
        "116,460 km", "1.43 billion km", "29.5 years", "100+",
        "Its rings are made of ice and rock", 300, 0},
    {"Uranus",  "uranus", 40,  1.4f, 0.012f, -4.0f, 98.0f, 0.50f,0.85f,0.90f, K_ICE,
        "50,724 km", "2.87 billion km", "84 years", "27",
        "Rotates on its side (axial tilt ~98 deg)", 20, 0},
    {"Neptune", "neptune",46,  1.4f, 0.006f,  4.5f, 28.0f, 0.25f,0.35f,1.00f, K_ICE,
        "49,244 km", "4.5 billion km", "165 years", "14",
        "Winds reach about 2,000 km/h", 90, 0}
};

// ---------- state ----------
float camYaw = 0, camPitch = 25, camDist = 80;
float speedMul = 1.0f, moonAngle = 0;
bool paused = false, lighting = true, useTex = true;
bool showLabels = true, showOrbits = true, follow = false;
int selected = -1;                       // -1 none, 0 sun, 1..8 planets
int winW = 1000, winH = 700;

// mouse
int lastX = 0, lastY = 0, pressX = 0, pressY = 0;
bool leftDown = false, moved = false;

// screen-space info for picking (filled every frame)
float scrX[9], scrY[9], scrR[9];
bool  scrVis[9];

// textures: 0..8 bodies, 9 = moon
GLuint texId[10];
GLUquadric* quad;

const int STARS = 500;
float stars[STARS][3];

// ---------- BMP loader (24-bit, uncompressed) ----------
unsigned char* loadBMP(const char* fn, int& w, int& h) {
    FILE* f = fopen(fn, "rb");
    if (!f) return NULL;
    unsigned char hdr[54];
    if (fread(hdr, 1, 54, f) != 54 || hdr[0] != 'B' || hdr[1] != 'M') { fclose(f); return NULL; }
    int dataPos, comp; short bpp;
    memcpy(&dataPos, &hdr[10], 4);
    memcpy(&w, &hdr[18], 4);
    memcpy(&h, &hdr[22], 4);
    memcpy(&bpp, &hdr[28], 2);
    memcpy(&comp, &hdr[30], 4);
    if (bpp != 24 || comp != 0 || w <= 0 || h <= 0) { fclose(f); return NULL; }
    if (dataPos < 54) dataPos = 54;

    int rowSize = ((w * 3 + 3) / 4) * 4;
    size_t rawSize = (size_t)rowSize * h;
    unsigned char* raw = (unsigned char*)malloc(rawSize);
    unsigned char* out = (unsigned char*)malloc((size_t)w * h * 3);
    if (!raw || !out) { free(raw); free(out); fclose(f); return NULL; }

    fseek(f, dataPos, SEEK_SET);
    size_t got = fread(raw, 1, rawSize, f);
    fclose(f);
    if (got != rawSize) { free(raw); free(out); return NULL; }

    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) {
            unsigned char* s = &raw[y * rowSize + x * 3];
            unsigned char* d = &out[(y * w + x) * 3];
            d[0] = s[2]; d[1] = s[1]; d[2] = s[0];   // BGR -> RGB
        }
    free(raw);
    return out;
}

// ---------- procedural textures (tileable noise) ----------
float hash2(int x, int y) {
    unsigned int n = (unsigned int)x * 374761393u + (unsigned int)y * 668265263u;
    n = (n ^ (n >> 13)) * 1274126177u;
    n ^= (n >> 16);
    return (n & 0xFFFF) / 65535.0f;
}

float vnoise(float x, float y, int px) {
    int x0 = (int)floorf(x), y0 = (int)floorf(y);
    float fx = x - x0, fy = y - y0;
    fx = fx * fx * (3 - 2 * fx);
    fy = fy * fy * (3 - 2 * fy);
    int xa = ((x0 % px) + px) % px;
    int xb = (((x0 + 1) % px) + px) % px;
    float a = hash2(xa, y0), b = hash2(xb, y0);
    float c = hash2(xa, y0 + 1), d = hash2(xb, y0 + 1);
    return a + (b - a) * fx + (c - a) * fy + (a - b - c + d) * fx * fy;
}

float fbm(float u, float v) {
    float sum = 0, amp = 0.5f, tot = 0;
    for (int o = 0; o < 5; o++) {
        int f = 1 << o;
        sum += amp * vnoise(u * 8 * f, v * 4 * f, 8 * f);
        tot += amp;
        amp *= 0.5f;
    }
    return sum / tot;
}

float clamp01(float v) { return v < 0 ? 0 : (v > 1 ? 1 : v); }

void uploadTexture(int idx, unsigned char* data, int w, int h) {
    glBindTexture(GL_TEXTURE_2D, texId[idx]);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
    gluBuild2DMipmaps(GL_TEXTURE_2D, 3, w, h, GL_RGB, GL_UNSIGNED_BYTE, data);
}

void makeProcedural(int idx, int kind, float br, float bg, float bb) {
    const int W = 256, H = 128;
    static unsigned char buf[W * H * 3];
    for (int j = 0; j < H; j++) {
        for (int i = 0; i < W; i++) {
            float u = (float)i / W, v = (float)j / (H - 1);
            float n = fbm(u, v);
            float cr, cg, cb;
            switch (kind) {
                case K_EARTH: {
                    if (v < 0.07f || v > 0.93f) { cr = cg = cb = 0.95f; }
                    else if (n > 0.52f) {
                        float t = (n - 0.52f) * 4.0f;
                        cr = 0.20f + 0.35f * t; cg = 0.50f - 0.15f * t; cb = 0.15f + 0.05f * t;
                    } else {
                        cr = 0.05f; cg = 0.25f + 0.2f * n; cb = 0.60f + 0.3f * n;
                    }
                    break;
                }
                case K_GAS: {
                    float band = 0.5f + 0.5f * sinf(v * 38.0f + n * 7.0f);
                    float s = 0.65f + 0.5f * band;
                    cr = br * s; cg = bg * s; cb = bb * s;
                    break;
                }
                case K_ICE: {
                    float band = 0.5f + 0.5f * sinf(v * 14.0f + n * 3.0f);
                    float s = 0.85f + 0.2f * band;
                    cr = br * s; cg = bg * s; cb = bb * s;
                    break;
                }
                case K_SUN: {
                    float s = 0.75f + 0.6f * n;
                    cr = br * s * 1.1f; cg = bg * s; cb = bb * s * 0.6f;
                    break;
                }
                default: {   // rocky / moon
                    float s = 0.5f + 0.8f * n;
                    cr = br * s; cg = bg * s; cb = bb * s;
                    break;
                }
            }
            unsigned char* p = &buf[(j * W + i) * 3];
            p[0] = (unsigned char)(clamp01(cr) * 255);
            p[1] = (unsigned char)(clamp01(cg) * 255);
            p[2] = (unsigned char)(clamp01(cb) * 255);
        }
    }
    uploadTexture(idx, buf, W, H);
}

void loadTextures() {
    glGenTextures(10, texId);
    for (int i = 0; i < 10; i++) {
        const char* file; int kind; float r, g, b;
        if (i < 9) { file = B[i].file; kind = B[i].kind; r = B[i].r; g = B[i].g; b = B[i].b; }
        else       { file = "moon";    kind = K_MOON;    r = g = b = 0.8f; }

        char path[128];
        sprintf(path, "textures/%s.bmp", file);
        int w, h;
        unsigned char* data = loadBMP(path, w, h);
        if (data) {
            uploadTexture(i, data, w, h);
            free(data);
            printf("Loaded %s\n", path);
        } else {
            makeProcedural(i, kind, r, g, b);
            printf("%s not found -> using procedural texture\n", path);
        }
    }
}

// ---------- drawing helpers ----------
void setLighting(bool on) {
    if (on && lighting) glEnable(GL_LIGHTING); else glDisable(GL_LIGHTING);
}

void drawOrbit(float r) {
    glBegin(GL_LINE_LOOP);
    for (int i = 0; i < 120; i++) {
        float a = 2 * PI * i / 120;
        glVertex3f(r * cosf(a), 0, r * sinf(a));
    }
    glEnd();
}

void drawSphere(float radius, int texIdx, float r, float g, float b, float tilt, float spin) {
    glPushMatrix();
    glRotatef(tilt, 0, 0, 1);
    glRotatef(-90, 1, 0, 0);       // poles point up (+y)
    glRotatef(spin, 0, 0, 1);
    if (useTex) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, texId[texIdx]);
        glColor3f(1, 1, 1);
    } else {
        glDisable(GL_TEXTURE_2D);
        glColor3f(r, g, b);
    }
    gluSphere(quad, radius, 48, 48);
    glDisable(GL_TEXTURE_2D);
    glPopMatrix();
}

void drawRing(float inner, float outer, float tilt) {
    glPushMatrix();
    glRotatef(tilt, 0, 0, 1);
    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glColor4f(0.85f, 0.75f, 0.55f, 0.75f);
    glBegin(GL_QUAD_STRIP);
    for (int i = 0; i <= 72; i++) {
        float a = 2 * PI * i / 72;
        glVertex3f(inner * cosf(a), 0, inner * sinf(a));
        glVertex3f(outer * cosf(a), 0, outer * sinf(a));
    }
    glEnd();
    glDisable(GL_BLEND);
    setLighting(true);
    glPopMatrix();
}

void drawHighlight(float r) {
    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);
    glColor3f(0.2f, 1.0f, 1.0f);
    glutWireSphere(r * 1.3f, 14, 14);
    setLighting(true);
}

// remember where the current body appears on screen (for mouse picking + labels)
void storeScreen(int idx, float size) {
    GLdouble mv[16], pr[16];
    GLint vp[4];
    glGetDoublev(GL_MODELVIEW_MATRIX, mv);
    glGetDoublev(GL_PROJECTION_MATRIX, pr);
    glGetIntegerv(GL_VIEWPORT, vp);
    GLdouble sx, sy, sz;
    double d = -mv[14];                      // distance in front of the camera
    if (d > 0.1 && gluProject(0, 0, 0, mv, pr, vp, &sx, &sy, &sz) == GL_TRUE) {
        scrX[idx] = (float)sx;
        scrY[idx] = (float)sy;
        scrR[idx] = (float)(size * pr[5] / d * vp[3] / 2.0);
        scrVis[idx] = true;
    } else {
        scrVis[idx] = false;
    }
}

// ---------- 2D overlay (labels, HUD, info panel) ----------
void beginOverlay() {
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    gluOrtho2D(0, winW, 0, winH);
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_TEXTURE_2D);
}

void endOverlay() {
    glEnable(GL_DEPTH_TEST);
    setLighting(true);
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
    glPopMatrix();
}

void drawText(float x, float y, const char* s, void* font = GLUT_BITMAP_HELVETICA_12) {
    glRasterPos2f(x, y);
  for (const char* c = s; *c != '\0'; c++) {
    glutBitmapCharacter(font, *c);
}

}

void drawLabels() {
    for (int i = 0; i < 9; i++) {
        if (!scrVis[i]) continue;
        if (i == selected) glColor3f(0.3f, 1.0f, 1.0f); else glColor3f(0.9f, 0.9f, 0.9f);
        int len = glutBitmapLength(GLUT_BITMAP_HELVETICA_12, (const unsigned char*)B[i].name);
        float r = scrR[i] < 3 ? 3 : scrR[i];
        drawText(scrX[i] - len / 2.0f, scrY[i] + r + 6, B[i].name);
    }
}

void drawHUD() {
    glColor3f(0.8f, 0.8f, 0.8f);
    drawText(10, winH - 18, "Left-drag: rotate | Wheel: zoom | Click planet: info | Right-click: deselect");
    drawText(10, winH - 36, "F: follow | T: textures | N: labels | O: orbits | L: light | +/-: speed | SPACE: pause | R: reset");

    /* 1. Live Earth-Days & Years Counter calculated directly from Earth's orbital angle B[3].angle */
    float earthDays = (B[3].angle / 360.0f) * 365.25f;
    int earthYears  = (int)(earthDays / 365.25f);
    int remDays     = (int)earthDays % 365;

    char timeHUD[128];
    sprintf(timeHUD, "Elapsed Time: %.1f Earth Days (%d Yr, %d Days)", earthDays, earthYears, remDays);
    glColor3f(0.4f, 0.95f, 1.0f); /* Cyan */
    drawText(10, winH - 56, timeHUD);

    /* 2. 2D Student Name Overlay (Bottom-Right so it never overlaps the planet info box) */
    glColor3f(1.0f, 0.85f, 0.3f); /* Gold */
    drawText(winW - 360, 15, "3D Solar System | By: Samira Siddique Ishpa");
}

void drawPanel() {
    if (selected < 0) return;
    Body& b = B[selected];
    float x = 15, y = 15, w = 460, h = 165;

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glColor4f(0.0f, 0.02f, 0.12f, 0.80f);
    glBegin(GL_QUADS);
    glVertex2f(x, y); glVertex2f(x + w, y); glVertex2f(x + w, y + h); glVertex2f(x, y + h);
    glEnd();
    glDisable(GL_BLEND);

    glColor3f(0.3f, 0.8f, 1.0f);
    glBegin(GL_LINE_LOOP);
    glVertex2f(x, y); glVertex2f(x + w, y); glVertex2f(x + w, y + h); glVertex2f(x, y + h);
    glEnd();

    char line[160];
    glColor3f(1.0f, 0.9f, 0.3f);
    drawText(x + 15, y + h - 28, b.name, GLUT_BITMAP_HELVETICA_18);

    glColor3f(1, 1, 1);
    sprintf(line, "Diameter: %s", b.diameter);            drawText(x + 15, y + h - 55, line);
    sprintf(line, "Distance from Sun: %s", b.distance);    drawText(x + 15, y + h - 75, line);
    sprintf(line, "Year length: %s", b.period);            drawText(x + 15, y + h - 95, line);
    sprintf(line, "Moons: %s", b.moons);                   drawText(x + 15, y + h - 115, line);
    glColor3f(0.6f, 1.0f, 0.7f);
    sprintf(line, "Fact: %s", b.fact);                     drawText(x + 15, y + h - 140, line);
}

// ---------- main drawing ----------
void display() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    gluLookAt(0, 0, camDist, 0, 0, 0, 0, 1, 0);
    glRotatef(camPitch, 1, 0, 0);
    glRotatef(camYaw, 0, 1, 0);

    // stars (drawn before follow-translation so they stay far away)
    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);
    glColor3f(1, 1, 1);
    glPointSize(1.5f);
    glBegin(GL_POINTS);
    for (int i = 0; i < STARS; i++) glVertex3fv(stars[i]);
    glEnd();

    // follow the selected planet
    if (follow && selected > 0) {
        float a = B[selected].angle * PI / 180.0f;
        glTranslatef(-B[selected].dist * cosf(a), 0, B[selected].dist * sinf(a));
    }

    // the Sun is the light source
    GLfloat lp[] = {0, 0, 0, 1};
    glLightfv(GL_LIGHT0, GL_POSITION, lp);

    if (showOrbits) {
        glColor3f(0.3f, 0.3f, 0.35f);
        for (int i = 1; i < 9; i++) drawOrbit(B[i].dist);
    }

    // Sun (unlit, textured)
    glPushMatrix();
    storeScreen(0, B[0].size);
    drawSphere(B[0].size, 0, B[0].r, B[0].g, B[0].b, 0, B[0].spin);
    if (selected == 0) drawHighlight(B[0].size);
    glPopMatrix();

    setLighting(true);

    // planets
    for (int i = 1; i < 9; i++) {
        glPushMatrix();
        glRotatef(B[i].angle, 0, 1, 0);
        glTranslatef(B[i].dist, 0, 0);
        storeScreen(i, B[i].size);

        drawSphere(B[i].size, i, B[i].r, B[i].g, B[i].b, B[i].tilt, B[i].spin);

        if (i == 6) drawRing(B[i].size * 1.4f, B[i].size * 2.3f, B[i].tilt);   // Saturn

        if (i == 3) {                                                          // Earth's moon
            glPushMatrix();
            glRotatef(moonAngle, 0, 1, 0);
            glTranslatef(2.0f, 0, 0);
            drawSphere(0.27f, 9, 0.8f, 0.8f, 0.8f, 0, 0);
            glPopMatrix();
        }

        if (selected == i) drawHighlight(B[i].size);
        glPopMatrix();
    }

    // 2D overlay
    beginOverlay();
    if (showLabels) drawLabels();
    drawHUD();
    drawPanel();
    endOverlay();

    glutSwapBuffers();
}

// ---------- animation ----------
void update(int) {
    if (!paused) {
        for (int i = 0; i < 9; i++) {
            B[i].angle += B[i].orbitSpeed * speedMul * 0.5f;
            if (B[i].angle > 360) B[i].angle -= 360;
            B[i].spin += B[i].spinSpeed * speedMul;
            if (B[i].spin > 360) B[i].spin -= 360;
        }
        moonAngle += 6.0f * speedMul;
    }
    glutPostRedisplay();
    glutTimerFunc(16, update, 0);
}

void reshape(int w, int h) {
    if (h == 0) h = 1;
    winW = w; winH = h;
    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(45.0, (double)w / h, 0.1, 1000.0);
    glMatrixMode(GL_MODELVIEW);
}

// ---------- input ----------
void pickAt(int mx, int my) {
    float x = (float)mx, y = (float)(winH - my);
    int best = -1;
    float bestD = 1e9f;
    for (int i = 0; i < 9; i++) {
        if (!scrVis[i]) continue;
        float dx = x - scrX[i], dy = y - scrY[i];
        float d = sqrtf(dx * dx + dy * dy);
        float rad = scrR[i] < 12 ? 12 : scrR[i];     // easier to click small planets
        if (d <= rad && d < bestD) { bestD = d; best = i; }
    }
    selected = best;
    if (selected <= 0) follow = false;
}

void mouse(int button, int state, int x, int y) {
    if (button == GLUT_LEFT_BUTTON) {
        if (state == GLUT_DOWN) {
            leftDown = true; moved = false;
            lastX = pressX = x; lastY = pressY = y;
        } else {
            leftDown = false;
            if (!moved) pickAt(x, y);        // a click, not a drag
        }
    } else if (button == GLUT_RIGHT_BUTTON && state == GLUT_DOWN) {
        selected = -1;
        follow = false;
    }
}

void motion(int x, int y) {
    if (!leftDown) return;
    if (abs(x - pressX) + abs(y - pressY) > 4) moved = true;
    if (moved) {
        camYaw   += (x - lastX) * 0.4f;
        camPitch += (y - lastY) * 0.4f;
        if (camPitch > 89) camPitch = 89;
        if (camPitch < -89) camPitch = -89;
    }
    lastX = x; lastY = y;
}

void wheel(int, int dir, int, int) {
    camDist -= dir * 3.0f;
    if (camDist < 3) camDist = 3;
    if (camDist > 250) camDist = 250;
}

void keyboard(unsigned char key, int, int) {
    switch (key) {
        case 'w': case 'W': camDist -= 3; if (camDist < 3) camDist = 3; break;
        case 's': case 'S': camDist += 3; if (camDist > 250) camDist = 250; break;
        case '+': case '=': speedMul += 0.5f; break;
        case '-': case '_': speedMul -= 0.5f; if (speedMul < 0.1f) speedMul = 0.1f; break;
        case ' ': paused = !paused; break;
        case 'l': case 'L': lighting = !lighting; break;
        case 't': case 'T': useTex = !useTex; break;
        case 'n': case 'N': showLabels = !showLabels; break;
        case 'o': case 'O': showOrbits = !showOrbits; break;
        case 'f': case 'F': if (selected > 0) follow = !follow; break;
        case 'r': case 'R': camYaw = 0; camPitch = 25; camDist = 80; follow = false; break;
        case 27: exit(0);
    }
}

void special(int key, int, int) {
    switch (key) {
        case GLUT_KEY_LEFT:  camYaw -= 3; break;
        case GLUT_KEY_RIGHT: camYaw += 3; break;
        case GLUT_KEY_UP:    camPitch += 3; if (camPitch > 89) camPitch = 89; break;
        case GLUT_KEY_DOWN:  camPitch -= 3; if (camPitch < -89) camPitch = -89; break;
    }
}

// ---------- setup ----------
void init() {
    glClearColor(0.0f, 0.0f, 0.03f, 1.0f);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);
    glEnable(GL_NORMALIZE);
    glShadeModel(GL_SMOOTH);

    GLfloat amb[] = {0.12f, 0.12f, 0.12f, 1};
    glLightModelfv(GL_LIGHT_MODEL_AMBIENT, amb);

    quad = gluNewQuadric();
    gluQuadricNormals(quad, GLU_SMOOTH);
    gluQuadricTexture(quad, GL_TRUE);

    srand(5);
    for (int i = 0; i < STARS; i++) {
        float x = (rand() % 2000) - 1000.0f;
        float y = (rand() % 2000) - 1000.0f;
        float z = (rand() % 2000) - 1000.0f;
        float len = sqrtf(x * x + y * y + z * z);
        if (len < 1) len = 1;
        stars[i][0] = x / len * 400;
        stars[i][1] = y / len * 400;
        stars[i][2] = z / len * 400;
    }

    loadTextures();
}

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
    glutInitWindowSize(winW, winH);
    glutCreateWindow("3D Solar System - Advanced");
    init();
    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutKeyboardFunc(keyboard);
    glutSpecialFunc(special);
    glutMouseFunc(mouse);
    glutMotionFunc(motion);
   #ifndef __EMSCRIPTEN__
  glutMouseWheelFunc(wheel);
#endif

    glutTimerFunc(16, update, 0);
    glutMainLoop(); 
    return 0;
}
