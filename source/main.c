#include <math.h>
#include <string.h>
#include <sysutil/sysutil.h>
#include <io/pad.h>
#include <tiny3d.h>
#include <matrix.h>

#define PI 3.14159265f
#define N_PLATS 155
#define RAIO 14.0f
#define PLAYER_H 1.7f
#define PLAYER_R 0.35f
#define GRAV 28.0f
#define PULO 10.5f
#define STEP (1.0f / 60.0f)

static volatile int running = 1;
static void sys_cb(u64 status, u64 param, void *userdata) {
    (void)param; (void)userdata;
    if (status == SYSUTIL_EXIT_GAME) running = 0;
}

typedef struct {
    float x, y, z;
    float hw, hh, hl;
    float rotY, cosY, sinY;
    float dx, dy, dz;
    int moving, moveType;
    float amp, vel, phase, prevOff;
    u32 col, topCol;
    int tipo;
} Plat;

static Plat plats[N_PLATS];
static float treeX[50], treeZ[50], treeH[50];
static float bldX[32], bldZ[32], bldW[32], bldH[32], bldA[32];
static u32 bldCol[32];
static float starX[300], starY[300], starZ[300];
static MATRIX gView;

static unsigned int seed = 7;
static float rnd(void) {
    seed = (seed * 16807U) % 2147483647U;
    return (float)seed / 2147483647.0f;
}

static float clampf(float v, float a, float b) {
    return v < a ? a : (v > b ? b : v);
}

static u32 shade_color(u32 rgba, float f) {
    u32 r = (u32)(((rgba >> 24) & 0xFF) * f);
    u32 g = (u32)(((rgba >> 16) & 0xFF) * f);
    u32 b = (u32)(((rgba >> 8) & 0xFF) * f);
    u32 a = rgba & 0xFF;
    if (r > 255) r = 255;
    if (g > 255) g = 255;
    if (b > 255) b = 255;
    return (r << 24) | (g << 16) | (b << 8) | a;
}

static u32 lerp_color(u32 c1, u32 c2, float t) {
    t = clampf(t, 0.0f, 1.0f);
    int r1 = (c1 >> 24) & 0xFF, g1 = (c1 >> 16) & 0xFF, b1 = (c1 >> 8) & 0xFF;
    int r2 = (c2 >> 24) & 0xFF, g2 = (c2 >> 16) & 0xFF, b2 = (c2 >> 8) & 0xFF;
    u32 r = (u32)(r1 + (r2 - r1) * t);
    u32 g = (u32)(g1 + (g2 - g1) * t);
    u32 b = (u32)(b1 + (b2 - b1) * t);
    return (r << 24) | (g << 16) | (b << 8) | 0xFF;
}

static MATRIX make_look_at(float ex, float ey, float ez, float ax, float ay, float az) {
    float fx = ax - ex, fy = ay - ey, fz = az - ez;
    float fl = sqrtf(fx * fx + fy * fy + fz * fz);
    if (fl < 1e-6f) fl = 1.0f;
    fx /= fl; fy /= fl; fz /= fl;

    float sx = -fz, sy = 0.0f, sz = fx;
    float sl = sqrtf(sx * sx + sz * sz);
    if (sl < 1e-6f) { sx = 1.0f; sz = 0.0f; sl = 1.0f; }
    sx /= sl; sz /= sl;

    float ux = sy * fz - sz * fy;
    float uy = sz * fx - sx * fz;
    float uz = sx * fy - sy * fx;

    MATRIX m = MatrixIdentity();
    m.data[0][0] = sx;  m.data[1][0] = sy;  m.data[2][0] = sz;  m.data[3][0] = -(sx * ex + sy * ey + sz * ez);
    m.data[0][1] = ux;  m.data[1][1] = uy;  m.data[2][1] = uz;  m.data[3][1] = -(ux * ex + uy * ey + uz * ez);
    m.data[0][2] = -fx; m.data[1][2] = -fy; m.data[2][2] = -fz; m.data[3][2] =  (fx * ex + fy * ey + fz * ez);
    return m;
}

static void draw_box(float cx, float cy, float cz, float hw, float hh, float hl, float ry, u32 col, u32 topCol) {
    MATRIX mRot = MatrixRotationY(ry);
    MATRIX mTrans = MatrixTranslation(cx, cy, cz);
    MATRIX mModel = MatrixMultiply(mRot, mTrans);
    MATRIX mFinal = MatrixMultiply(mModel, gView);
    tiny3d_SetMatrixModelView(&mFinal);

    u32 cFront = shade_color(col, 0.90f);
    u32 cBack  = shade_color(col, 0.72f);
    u32 cSide  = shade_color(col, 0.80f);
    u32 cBot   = shade_color(col, 0.55f);

    tiny3d_SetPolygon(TINY3D_QUADS);

    tiny3d_VertexColor(topCol);
    tiny3d_VertexPos(-hw,  hh, -hl);
    tiny3d_VertexPos( hw,  hh, -hl);
    tiny3d_VertexPos( hw,  hh,  hl);
    tiny3d_VertexPos(-hw,  hh,  hl);

    tiny3d_VertexColor(cBot);
    tiny3d_VertexPos(-hw, -hh,  hl);
    tiny3d_VertexPos( hw, -hh,  hl);
    tiny3d_VertexPos( hw, -hh, -hl);
    tiny3d_VertexPos(-hw, -hh, -hl);

    tiny3d_VertexColor(cFront);
    tiny3d_VertexPos(-hw, -hh,  hl);
    tiny3d_VertexPos(-hw,  hh,  hl);
    tiny3d_VertexPos( hw,  hh,  hl);
    tiny3d_VertexPos( hw, -hh,  hl);

    tiny3d_VertexColor(cBack);
    tiny3d_VertexPos( hw, -hh, -hl);
    tiny3d_VertexPos( hw,  hh, -hl);
    tiny3d_VertexPos(-hw,  hh, -hl);
    tiny3d_VertexPos(-hw, -hh, -hl);

    tiny3d_VertexColor(cSide);
    tiny3d_VertexPos(-hw, -hh, -hl);
    tiny3d_VertexPos(-hw,  hh, -hl);
    tiny3d_VertexPos(-hw,  hh,  hl);
    tiny3d_VertexPos(-hw, -hh,  hl);

    tiny3d_VertexColor(cSide);
    tiny3d_VertexPos( hw, -hh,  hl);
    tiny3d_VertexPos( hw,  hh,  hl);
    tiny3d_VertexPos( hw,  hh, -hl);
    tiny3d_VertexPos( hw, -hh, -hl);

    tiny3d_End();
}

static void init_world(void) {
    const u32 cores[8] = {
        0xe63946ff, 0x3a86ffff, 0xffb703ff, 0x2dc653ff,
        0x9d4eddff, 0xff70a6ff, 0x00b4d8ff, 0xfb5607ff
    };
    const u32 bldCols[6] = {
        0xf4a261ff, 0xe76f51ff, 0x8ecae6ff,
        0xf1faeeff, 0xa7c957ff, 0xcdb4dbff
    };

    float ang = 0.0f, ant = 0.0f;
    for (int i = 0; i < N_PLATS; i++) {
        float t = i / 119.0f;
        if (t > 1.0f) t = 1.0f;
        int fim = (i == N_PLATS - 1);
        float esc = fim ? 1.8f : (1.05f - 0.33f * t);

        float baseW = (i % 3 == 0) ? 1.15f : 0.95f;
        float baseL = (i % 2 == 0) ? 1.65f : 1.35f;
        if (fim) { baseW = 1.5f; baseL = 1.5f; }

        float hw = baseW * esc;
        float hl = baseL * esc;
        float hh = 0.32f * esc;

        if (i > 0) {
            ang += (ant + hl + 1.0f + 1.5f * t + rnd() * 0.2f) / RAIO;
        }
        ant = hl;

        float r = RAIO + rnd() - 0.5f;
        float px = sinf(ang) * r;
        float pz = cosf(ang) * r;
        float py = 1.55f + (float)i;
        float giro = ang + PI * 0.5f;

        plats[i].x = px;
        plats[i].y = py;
        plats[i].z = pz;
        plats[i].hw = hw;
        plats[i].hh = hh;
        plats[i].hl = hl;
        plats[i].rotY = giro;
        plats[i].cosY = cosf(giro);
        plats[i].sinY = sinf(giro);
        plats[i].dx = plats[i].dy = plats[i].dz = 0.0f;

        int zona = i / 30;
        if (zona > 3) zona = 3;
        plats[i].tipo = fim ? 4 : zona;
        plats[i].col = fim ? 0xffd60aff : cores[(i * 3) % 8];
        plats[i].topCol = (zona == 2 && !fim) ? 0xffffffff : shade_color(plats[i].col, 1.15f);

        int lateral = (i > 6 && (i % 10) == 3);
        int vertical = (i > 6 && (i % 10) == 8);
        if (lateral || vertical) {
            plats[i].moving = 1;
            plats[i].moveType = lateral ? 1 : 2;
            plats[i].amp = lateral ? (1.2f + t) : 0.5f;
            plats[i].vel = 0.8f + 0.5f * t;
            plats[i].phase = rnd() * 6.28f;
            plats[i].prevOff = 0.0f;
        } else {
            plats[i].moving = 0;
        }
    }

    for (int k = 0; k < 50; k++) {
        float a = rnd() * 6.283f;
        float r = (k < 15) ? (3.0f + rnd() * 6.0f) : (19.0f + rnd() * 7.0f);
        treeX[k] = sinf(a) * r;
        treeZ[k] = cosf(a) * r;
        treeH[k] = 1.6f + rnd() * 1.2f;
    }

    for (int k = 0; k < 32; k++) {
        float a = (k / 32.0f) * 6.283f;
        float r = 34.0f + rnd() * 12.0f;
        bldW[k] = 2.2f + rnd() * 1.6f;
        bldH[k] = 10.0f + rnd() * 34.0f;
        bldX[k] = sinf(a) * r;
        bldZ[k] = cosf(a) * r;
        bldA[k] = a;
        bldCol[k] = bldCols[k % 6];
    }

    for (int k = 0; k < 300; k++) {
        float a = rnd() * 6.283f;
        float v = rnd() * 2.0f - 1.0f;
        float q = sqrtf(1.0f - v * v) * 160.0f;
        starX[k] = cosf(a) * q;
        starY[k] = 100.0f + v * 160.0f;
        starZ[k] = sinf(a) * q;
    }
}

static int resolve_box_xz(float px, float pz, const Plat *p, float *ox, float *oz) {
    float dx = px - p->x;
    float dz = pz - p->z;
    float lx = dx * p->cosY - dz * p->sinY;
    float lz = dx * p->sinY + dz * p->cosY;

    float cx = clampf(lx, -p->hw, p->hw);
    float cz = clampf(lz, -p->hl, p->hl);
    float ex = lx - cx;
    float ez = lz - cz;
    float d = sqrtf(ex * ex + ez * ez);

    float lox = 0.0f, loz = 0.0f;
    if (d > 1e-5f) {
        if (d >= PLAYER_R) return 0;
        lox = (ex / d) * (PLAYER_R - d);
        loz = (ez / d) * (PLAYER_R - d);
    } else {
        float penX = p->hw + PLAYER_R - fabsf(lx);
        float penZ = p->hl + PLAYER_R - fabsf(lz);
        if (penX < penZ) lox = (lx >= 0.0f ? 1.0f : -1.0f) * penX;
        else loz = (lz >= 0.0f ? 1.0f : -1.0f) * penZ;
    }
    *ox = lox * p->cosY + loz * p->sinY;
    *oz = -lox * p->sinY + loz * p->cosY;
    return 1;
}

static u32 get_sky_color(float y) {
    if (y < 24.0f) return 0x63bdfbff;
    if (y < 45.0f) return lerp_color(0x63bdfbff, 0xff9447ff, (y - 24.0f) / 21.0f);
    if (y < 75.0f) return lerp_color(0xff9447ff, 0xc0609fff, (y - 45.0f) / 30.0f);
    if (y < 105.0f) return lerp_color(0xc0609fff, 0x0c1438ff, (y - 75.0f) / 30.0f);
    if (y < 135.0f) return lerp_color(0x0c1438ff, 0x02040cff, (y - 105.0f) / 30.0f);
    return 0x02040cff;
}

int main(void) {
    sysUtilRegisterCallback(SYSUTIL_EVENT_SLOT0, sys_cb, NULL);
    ioPadInit(7);
    tiny3d_Init(1024 * 1024);

    init_world();

    float a0 = -0.3f;
    float px = sinf(a0) * RAIO, py = 0.0f, pz = cosf(a0) * RAIO;
    float vx = 0.0f, vy = 0.0f, vz = 0.0f;
    float yaw = a0 - PI * 0.5f, pitch = 0.35f;
    float heroRotY = a0 + PI * 0.5f;
    float coyote = 0.0f, jumpBuf = 0.0f, simT = 0.0f, walkPhase = 0.0f;
    int groundIdx = -2;
    int prevX = 0, prevSelect = 0;

    while (running) {
        sysUtilCheckCallback();

        padInfo info;
        padData pad;
        memset(&pad, 0, sizeof(pad));
        ioPadGetInfo(&info);
        if (info.status[0]) ioPadGetData(0, &pad);

        if (pad.BTN_SELECT && !prevSelect) {
            px = sinf(a0) * RAIO; py = 0.0f; pz = cosf(a0) * RAIO;
            vx = vy = vz = 0.0f;
            yaw = a0 - PI * 0.5f; pitch = 0.35f;
            groundIdx = -2;
        }
        prevSelect = pad.BTN_SELECT;

        float rx = ((float)pad.ANA_R_H - 127.5f) / 127.5f;
        float ry = ((float)pad.ANA_R_V - 127.5f) / 127.5f;
        if (fabsf(rx) > 0.15f) yaw -= rx * 2.4f * STEP;
        if (fabsf(ry) > 0.15f) pitch = clampf(pitch + ry * 1.8f * STEP, -0.45f, 1.25f);

        float ix = 0.0f, iz = 0.0f;
        if (pad.BTN_LEFT) ix -= 1.0f;
        if (pad.BTN_RIGHT) ix += 1.0f;
        if (pad.BTN_UP) iz += 1.0f;
        if (pad.BTN_DOWN) iz -= 1.0f;

        float lx = ((float)pad.ANA_L_H - 127.5f) / 127.5f;
        float ly = ((float)pad.ANA_L_V - 127.5f) / 127.5f;
        if (fabsf(lx) > 0.18f) ix = lx;
        if (fabsf(ly) > 0.18f) iz = -ly;

        float speed = pad.BTN_R2 ? 8.5f : 5.0f;
        simT += STEP;
        for (int i = 0; i < N_PLATS; i++) {
            if (!plats[i].moving) continue;
            float off = sinf(simT * plats[i].vel + plats[i].phase) * plats[i].amp;
            float diff = off - plats[i].prevOff;
            plats[i].prevOff = off;
            if (plats[i].moveType == 1) {
                plats[i].dx = sinf(plats[i].rotY - PI * 0.5f) * diff;
                plats[i].dy = 0.0f;
                plats[i].dz = cosf(plats[i].rotY - PI * 0.5f) * diff;
            } else {
                plats[i].dx = 0.0f;
                plats[i].dy = diff;
                plats[i].dz = 0.0f;
            }
            plats[i].x += plats[i].dx;
            plats[i].y += plats[i].dy;
            plats[i].z += plats[i].dz;
        }

        if (groundIdx >= 0 && plats[groundIdx].moving) {
            px += plats[groundIdx].dx;
            py += plats[groundIdx].dy;
            pz += plats[groundIdx].dz;
        }

        float mx = -sinf(yaw) * iz + cosf(yaw) * ix;
        float mz = -cosf(yaw) * iz - sinf(yaw) * ix;
        float len = sqrtf(mx * mx + mz * mz);
        if (len > 1.0f) { mx /= len; mz /= len; }

        float accel = ((groundIdx != -1) ? 70.0f : ((fabsf(ix) > 0.01f || fabsf(iz) > 0.01f) ? 28.0f : 8.0f)) * STEP;
        vx += clampf(mx * speed - vx, -accel, accel);
        vz += clampf(mz * speed - vz, -accel, accel);

        coyote = (groundIdx != -1) ? 0.12f : (coyote - STEP);
        if (pad.BTN_CROSS && !prevX) jumpBuf = 0.14f;
        prevX = pad.BTN_CROSS;
        jumpBuf -= STEP;

        if (jumpBuf > 0.0f && coyote > 0.0f) {
            vy = PULO;
            groundIdx = -1;
            coyote = 0.0f;
            jumpBuf = 0.0f;
        }

        vy -= GRAV * STEP;
        if (vy < -40.0f) vy = -40.0f;
        float prevY = py;
        py += vy * STEP;
        groundIdx = -1;

        for (int i = 0; i < N_PLATS; i++) {
            float top = plats[i].y + plats[i].hh;
            float bot = plats[i].y - plats[i].hh;
            if (py > top || py + PLAYER_H < bot) continue;
            float ox, oz;
            if (!resolve_box_xz(px, pz, &plats[i], &ox, &oz)) continue;
            if (vy <= 0.0f && prevY >= top - plats[i].dy - 0.05f) {
                py = top;
                vy = 0.0f;
                groundIdx = i;
            } else if (vy > 0.0f && prevY + PLAYER_H <= bot - plats[i].dy + 0.05f) {
                py = bot - PLAYER_H;
                vy = 0.0f;
            }
        }
        if (py <= 0.0f) {
            py = 0.0f;
            vy = 0.0f;
            groundIdx = -2;
        }

        px += vx * STEP;
        pz += vz * STEP;
        for (int i = 0; i < N_PLATS; i++) {
            float top = plats[i].y + plats[i].hh;
            float bot = plats[i].y - plats[i].hh;
            if (py >= top - 0.01f || py + PLAYER_H <= bot + 0.01f) continue;
            float ox, oz;
            if (!resolve_box_xz(px, pz, &plats[i], &ox, &oz)) continue;
            if (top - py < 0.22f && vy <= 0.0f) {
                py = top;
                vy = 0.0f;
                groundIdx = i;
            } else {
                px += ox;
                pz += oz;
            }
        }

        float hSpeed = sqrtf(vx * vx + vz * vz);
        if (hSpeed > 0.4f) {
            float targetRot = atan2f(vx, vz);
            float diff = targetRot - heroRotY;
            heroRotY += atan2f(sinf(diff), cosf(diff)) * 0.25f;
            walkPhase += hSpeed * STEP * 2.2f;
        }

        u32 sky = get_sky_color(py);
        tiny3d_Clear(sky, TINY3D_CLEAR_ALL);
        tiny3d_AlphaTest(1, 0x10, TINY3D_ALPHA_FUNC_GEQUAL);

        MATRIX proj = MatrixProjPerspective(65.0f, 848.0f / 512.0f, 0.2f, 350.0f);
        tiny3d_SetProjectionMatrix(&proj);

        float targetX = px, targetY = py + 1.35f, targetZ = pz;
        float camX = targetX + sinf(yaw) * cosf(pitch) * 6.8f;
        float camY = targetY + sinf(pitch) * 6.8f;
        float camZ = targetZ + cosf(yaw) * cosf(pitch) * 6.8f;
        if (camY < 0.35f) camY = 0.35f;

        gView = make_look_at(camX, camY, camZ, targetX, targetY, targetZ);

        if (py < 95.0f) {
            draw_box(0.0f, -0.5f, 0.0f, 180.0f, 0.5f, 180.0f, 0.0f, 0x4b8b3bff, 0x5a9e4bff);
            for (int k = 0; k < 36; k++) {
                float a = (k / 36.0f) * 6.283f;
                draw_box(sinf(a) * RAIO, 0.02f, cosf(a) * RAIO, 1.8f, 0.02f, 1.4f, a, 0x3b404aff, 0x4a4f5aff);
                draw_box(sinf(a) * RAIO, 0.04f, cosf(a) * RAIO, 0.14f, 0.02f, 0.6f, a, 0xffd60aff, 0xffd60aff);
            }
            for (int k = 0; k < 50; k++) {
                draw_box(treeX[k], treeH[k] * 0.5f, treeZ[k], 0.22f, treeH[k] * 0.5f, 0.22f, 0.0f, 0x6b3e1eff, 0x7a4a26ff);
                draw_box(treeX[k], treeH[k] + 0.7f, treeZ[k], 1.1f, 0.8f, 1.1f, 0.3f, 0x26873aff, 0x2f9e44ff);
            }
            for (int k = 0; k < 32; k++) {
                draw_box(bldX[k], bldH[k] * 0.5f, bldZ[k], bldW[k], bldH[k] * 0.5f, bldW[k], bldA[k], bldCol[k], 0x6d597aff);
            }
        }

        if (py > 10.0f && py < 95.0f) {
            for (int k = 0; k < 14; k++) {
                float a = PI * 0.5f + (k / 13.0f) * PI;
                draw_box(sinf(a) * 26.5f, 45.0f, cosf(a) * 26.5f, 3.2f, 15.0f, 0.25f, a, 0xf7d9a8ff, 0xe9a178ff);
            }
        }

        if (py > 82.0f) {
            for (int k = 0; k < 300; k++) {
                draw_box(starX[k], starY[k], starZ[k], 0.35f, 0.35f, 0.35f, 0.0f, 0xffffffff, 0xffffffff);
            }
        }

        for (int i = 0; i < N_PLATS; i++) {
            if (fabsf(plats[i].y - py) > 42.0f) continue;
            draw_box(plats[i].x, plats[i].y, plats[i].z,
                     plats[i].hw, plats[i].hh, plats[i].hl,
                     plats[i].rotY, plats[i].col, plats[i].topCol);

            if (plats[i].tipo == 0 && (i % 2 == 0)) {
                draw_box(plats[i].x, plats[i].y + plats[i].hh + 0.18f, plats[i].z,
                         plats[i].hw * 0.85f, 0.18f, plats[i].hl * 0.55f,
                         plats[i].rotY, 0x9fd8ffff, plats[i].topCol);
            } else if (plats[i].tipo == 4) {
                draw_box(plats[i].x, plats[i].y + plats[i].hh + 0.35f, plats[i].z,
                         0.8f, 0.35f, 0.8f, plats[i].rotY + 0.78f, 0xffb703ff, 0xffe066ff);
            }
        }

        float legSwing = (groundIdx != -1 && hSpeed > 0.4f) ? sinf(walkPhase) * 0.22f : 0.0f;
        float armSwing = -legSwing;
        float cH = cosf(heroRotY), sH = sinf(heroRotY);

        draw_box(px, py + 1.12f, pz, 0.22f, 0.28f, 0.14f, heroRotY, 0xff5a36ff, 0xff785aff);
        draw_box(px, py + 0.78f, pz, 0.20f, 0.12f, 0.14f, heroRotY, 0x2d4a7cff, 0x3b5d99ff);

        draw_box(px, py + 1.56f, pz, 0.15f, 0.15f, 0.15f, heroRotY, 0xe8b08aff, 0x4a2a15ff);
        draw_box(px, py + 1.68f, pz, 0.16f, 0.05f, 0.16f, heroRotY, 0x4a2a15ff, 0x5c361dff);

        float lxOff = -0.10f * cH + legSwing * sH;
        float lzOff =  0.10f * sH + legSwing * cH;
        float rxOff =  0.10f * cH - legSwing * sH;
        float rzOff = -0.10f * sH - legSwing * cH;
        draw_box(px + lxOff, py + 0.38f, pz + lzOff, 0.07f, 0.32f, 0.07f, heroRotY, 0xe8b08aff, 0x2d4a7cff);
        draw_box(px + rxOff, py + 0.38f, pz + rzOff, 0.07f, 0.32f, 0.07f, heroRotY, 0xe8b08aff, 0x2d4a7cff);
        draw_box(px + lxOff, py + 0.06f, pz + lzOff, 0.08f, 0.06f, 0.12f, heroRotY, 0x16a596ff, 0xffffffff);
        draw_box(px + rxOff, py + 0.06f, pz + rzOff, 0.08f, 0.06f, 0.12f, heroRotY, 0x16a596ff, 0xffffffff);

        float lax = -0.29f * cH + armSwing * sH;
        float laz =  0.29f * sH + armSwing * cH;
        float rax =  0.29f * cH - armSwing * sH;
        float raz = -0.29f * sH - armSwing * cH;
        draw_box(px + lax, py + 1.10f, pz + laz, 0.06f, 0.25f, 0.06f, heroRotY, 0xe8b08aff, 0xff5a36ff);
        draw_box(px + rax, py + 1.10f, pz + raz, 0.06f, 0.25f, 0.06f, heroRotY, 0xe8b08aff, 0xff5a36ff);

        tiny3d_Flip();
    }
    return 0;
}
