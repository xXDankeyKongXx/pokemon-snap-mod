#include "common.h"
#include "app_level/app_level.h"
#include "spearow/spearow.h"
#include "added/voice.h"
#include "assets/spearow/frames.h"

// As the car goes down the waterfall into the Cave, three Spearow come down the shaft with it, wheeling in front of it. Near
// the bottom they leave the circle one after the other and fly off down the side tunnel the Zubat come out of.

#define NUM_SPEAROW 3
#define WATERFALL_BLOCK 0
#define TUNNEL_STARTS 20.0f // metres, z: beyond here it is low

// The circle: in metres, the level's own; its height and how far in it is go with the car's
#define CENTRE_X -7.0f
#define HIGH 55.0f // the car's height while the circle is as at the top of the shaft, where the rock in front is near, ...
#define LOW 45.0f  // and from here down it is as further down
#define HIGH_AHEAD 4.25f // from the car
#define HIGH_RADIUS 1.7f
#define LOW_AHEAD 6.6f
#define LOW_RADIUS 2.1f
#define ROUND_TICKS 130
#define FROM_ABOVE 9.0f    // it starts that far above the car, out of sight, ...
#define DOWN_TICKS 110     // and takes this long to come level
#define BELOW_EYES 0.6f
#define COME_AT 58.3f      // the car's height as the ride's first view opens
#define LEAVE_AT 22.5f     // and from which they go, each as it comes round to face the cave

#define OFF_SPEED 0.2f     // metres a tick: 6 a second
#define SETTLE 0.05f       // how soon it is in its place again after it was thrown out of it
#define KNOCK 0.09f        // metres a tick
#define FALL 0.012f        // metres a tick, each tick
#define FALL_MOST 0.6f
#define LIE_TICKS 50
#define SINK 0.05f         // metres a tick, once in the water
#define SUNK 1.2f

extern UnkEC64Arg3 spearow_model[];
extern AnimCmd* spearow_fly[];
extern AnimCmd* spearow_off[];
extern AnimCmd* spearow_hurt[];
extern AnimCmd* spearow_faint[];

f32 Pokemon_GetGroundAt(f32 x, f32 z);
void Pokemon_CalcDistanceToPlayer(GObj* obj);
void EnvSound_StopSounds(GObj* obj);
GObj* func_8035E1D4_4FE5E4(GObj* obj); // the splash a Magikarp makes

void spearowWait(GObj* obj);
void spearowFly(GObj* obj);
void spearowTumble(GObj* obj);
void spearowFaint(GObj* obj);
void spearowGone(GObj* obj);
void spearowMove(GObj* obj);

static AnimationHeader sFlyAnim = { 1.6f, SPEAROW_FRAMES_FLY, spearow_fly, NULL, NULL };
static AnimationHeader sOffAnim = { 2.2f, SPEAROW_FRAMES_OFF, spearow_off, NULL, NULL };
static AnimationHeader sHurtAnim = { 1.8f, SPEAROW_FRAMES_HURT, spearow_hurt, NULL, NULL };
static AnimationHeader sFaintAnim = { 1.8f, SPEAROW_FRAMES_FAINT, spearow_faint, NULL, NULL };

// Their way off, in the level's metres; the first and last only give it its direction. From z 30 on it is the tunnel, and past
// its bend nothing of them can be seen (tools/mod/test_spearow_way.py)
Vec3f spearowWay[] = {
    { -9.5f, 19.0f, -6.0f },
    { -8.0f, 18.0f, -1.0f },
    { -5.0f, 16.4f, 4.0f },
    { -1.0f, 14.6f, 9.0f },
    { 0.7f, 12.9f, 15.5f },
    { 1.4f, 12.0f, 22.5f },
    { 2.8f, 11.4f, 30.0f },
    { 6.5f, 11.3f, 36.5f },
    { 12.5f, 11.0f, 41.5f },
    { 20.0f, 11.1f, 43.6f },
    { 27.0f, 11.2f, 44.3f },
};
s32 spearowWayEnd = sizeof(spearowWay) / sizeof(spearowWay[0]) - 2; // the last place they reach

enum { ROUND, OFF, FALLING, LYING, SINKING };

typedef struct Bird {
    s32 how;
    s32 ticks;
    f32 angle;  // in the circle; 0 is the cave's side of it, and it goes by the player's right to the left
    f32 along;  // which stretch of the way off, and how far along it
    Vec3f at;   // where it is, in the level's metres
    Vec3f was;
    Vec3f off;  // how far from its place, ...
    Vec3f drift; // and how fast that changes
    f32 fall;
} Bird;

static Bird sBirds[NUM_SPEAROW] = { { 0 } };
static Vec3f sPlaces[NUM_SPEAROW] = { { 0.0f, 0.1f, 0.0f }, { -0.5f, 0.5f, 0.0f }, { 0.5f, -0.3f, 0.0f } }; // to the side, and above

static InteractionHandler sAbout[] = {
    { POKEMON_CMD_9, spearowFaint, 0.0f, NULL },
    { POKEMON_CMD_10, spearowTumble, 0.0f, NULL },
    { POKEMON_CMD_13, spearowTumble, 0.0f, NULL },
    { POKEMON_CMD_58, NULL, 0.0f, NULL },
};
static InteractionHandler sTumbling[] = {
    { POKEMON_CMD_9, spearowFaint, 0.0f, NULL },
    { POKEMON_CMD_58, NULL, 0.0f, NULL },
};

static PokemonAnimationSetup sSetup = { &sFlyAnim, spearowWait, 0, { 0 }, NULL, NULL };

static PokemonInitData sData = {
    spearow_model, NULL, renderPokemonModelTypeIFogged, &sSetup,
    { SPEAROW_SCALE, SPEAROW_SCALE, SPEAROW_SCALE }, { 0.0f, 40.0f * SPEAROW_SCALE, 0.0f }, 34.0f, POKEMON_FLAG_4, 0, 0, 0,
};

static Vec3f* origin(void) {
    return &getCurrentWorldBlock()->descriptor->worldPos;
}

static f32 carHeight(void) {
    return GET_TRANSFORM(gPlayerDObj)->pos.v.y / 100.0f + origin()->y;
}

static f32 carIn(void) {
    return GET_TRANSFORM(gPlayerDObj)->pos.v.z / 100.0f + origin()->z;
}

static f32 blend(f32 a, f32 b, f32 c, f32 d, f32 t) {
    return 0.5f * (2.0f * b + (c - a) * t + (2.0f * a - 5.0f * b + 4.0f * c - d) * t * t + (3.0f * b - a - 3.0f * c + d) * t * t * t);
}

static f32 slope(f32 a, f32 b, f32 c, f32 d, f32 t) {
    return 0.5f * ((c - a) + 2.0f * (2.0f * a - 5.0f * b + 4.0f * c - d) * t + 3.0f * (3.0f * b - a - 3.0f * c + d) * t * t);
}

// Its place in the circle, which it goes round in
static void inCircle(Bird* bird, s32 i, Vec3f* at) {
    f32 car = carHeight();
    f32 k = (HIGH - car) / (HIGH - LOW);
    f32 radius;
    f32 down;

    k = MAX(0.0f, MIN(k, 1.0f));
    radius = HIGH_RADIUS + (LOW_RADIUS - HIGH_RADIUS) * k;
    down = MIN(bird->ticks / (f32) DOWN_TICKS, 1.0f);
    at->x = CENTRE_X - radius * sinf(bird->angle);
    at->y = car - BELOW_EYES + sPlaces[i].y + FROM_ABOVE * (1.0f - down) * (1.0f - down);
    at->z = carIn() + HIGH_AHEAD + (LOW_AHEAD - HIGH_AHEAD) * k + radius * cosf(bird->angle);
}

// Its place on the way off (Catmull-Rom); false past the end
static s32 onWay(Bird* bird, s32 i, Vec3f* at, f32 speed) {
    s32 n = (s32) bird->along;
    Vec3f* p = &spearowWay[n];
    f32 t = bird->along - n;
    Vec3f ahead;
    f32 flat;

    at->x = blend(p[0].x, p[1].x, p[2].x, p[3].x, t);
    at->y = blend(p[0].y, p[1].y, p[2].y, p[3].y, t);
    at->z = blend(p[0].z, p[1].z, p[2].z, p[3].z, t);
    ahead.x = slope(p[0].x, p[1].x, p[2].x, p[3].x, t);
    ahead.y = slope(p[0].y, p[1].y, p[2].y, p[3].y, t);
    ahead.z = slope(p[0].z, p[1].z, p[2].z, p[3].z, t);
    flat = sqrtf(SQ(ahead.x) + SQ(ahead.z));
    at->x -= sPlaces[i].x * ahead.z / flat;
    at->z += sPlaces[i].x * ahead.x / flat;
    at->y += sPlaces[i].y;
    bird->along += speed / sqrtf(SQ(ahead.x) + SQ(ahead.y) + SQ(ahead.z));
    return bird->along < spearowWayEnd - 1;
}

// From wherever it is it comes into its new place by and by, without a jerk
static void settle(Bird* bird, Vec3f* at) {
    bird->drift.x += -2.0f * SETTLE * bird->drift.x - SQ(SETTLE) * bird->off.x;
    bird->drift.y += -2.0f * SETTLE * bird->drift.y - SQ(SETTLE) * bird->off.y;
    bird->drift.z += -2.0f * SETTLE * bird->drift.z - SQ(SETTLE) * bird->off.z;
    bird->off.x += bird->drift.x;
    bird->off.y += bird->drift.y;
    bird->off.z += bird->drift.z;
    bird->at.x = at->x + bird->off.x;
    bird->at.y = at->y + bird->off.y;
    bird->at.z = at->z + bird->off.z;
}

static void goOff(Bird* bird, s32 i) {
    f32 along = bird->along;
    Vec3f now;
    Vec3f next;

    onWay(bird, i, &now, OFF_SPEED);
    onWay(bird, i, &next, OFF_SPEED);
    bird->along = along;
    bird->drift.x = (bird->at.x - bird->was.x) - (next.x - now.x);
    bird->drift.y = (bird->at.y - bird->was.y) - (next.y - now.y);
    bird->drift.z = (bird->at.z - bird->was.z) - (next.z - now.z);
    bird->off.x = bird->at.x - now.x;
    bird->off.y = bird->at.y - now.y;
    bird->off.z = bird->at.z - now.z;
    bird->how = OFF;
}

// Where it is, for the game; the ground there, in the level's metres
static f32 put(GObj* obj, Bird* bird) {
    PokemonTransform* transform = GET_TRANSFORM(obj->data.dobj);

    transform->pos.v.x = (bird->at.x - origin()->x) * 100.0f;
    transform->pos.v.y = (bird->at.y - origin()->y) * 100.0f;
    transform->pos.v.z = (bird->at.z - origin()->z) * 100.0f;
    return Pokemon_GetGroundAt(transform->pos.v.x, transform->pos.v.z) / 100.0f + origin()->y;
}

static s32 overWater(GObj* obj) {
    PokemonTransform* transform = GET_TRANSFORM(obj->data.dobj);
    GroundResult ground;

    return getGroundAt(transform->pos.v.x, transform->pos.v.z, &ground) &&
           (ground.surfaceType == SURFACE_TYPE_337FB2 || ground.surfaceType == SURFACE_TYPE_007F66); // the second is the deep one
}

static void face(GObj* obj, Bird* bird) {
    f32 x = bird->at.x - bird->was.x;
    f32 z = bird->at.z - bird->was.z;
    f32 yaw;

    if (SQ(x) + SQ(z) > SQ(0.02f)) {
        yaw = atan2f(x, z);
        Pokemon_Turn(obj->data.dobj, yaw < 0.0f ? yaw + TAU : yaw, 0.2f);
    }
}

// All its moving about
POKEMON_FUNC(spearowMove)
    s32 i = pokemon->behavior;
    Bird* bird = &sBirds[i];
    Vec3f at;
    f32 ground;
    s32 rest = 0;

    while (true) {
        bird->was = bird->at;
        bird->ticks++;
        if (bird->how == ROUND) {
            bird->angle += TAU / ROUND_TICKS;
            if (bird->angle > TAU) {
                bird->angle -= TAU;
            }
            inCircle(bird, i, &at);
            settle(bird, &at);
            // on the player's right and going away: the way it will go
            if (carHeight() < LEAVE_AT && bird->angle > 0.55f * TAU && bird->angle < 0.8f * TAU) {
                goOff(bird, i);
                if (pokemon->animHeader == &sFlyAnim) {
                    Pokemon_SetState(obj, spearowFly);
                }
            }
        } else if (bird->how == OFF) {
            if (!onWay(bird, i, &at, OFF_SPEED)) {
                break;
            }
            settle(bird, &at);
        } else if (bird->how == FALLING) {
            bird->fall = MIN(bird->fall + FALL, FALL_MOST);
            bird->drift.x *= 0.95f;
            bird->drift.z *= 0.95f;
            bird->at.x += bird->drift.x;
            bird->at.z += bird->drift.z;
            bird->at.y -= bird->fall;
        } else if (bird->how == SINKING) {
            bird->at.y -= SINK;
        }

        ground = put(obj, bird);
        if (bird->how == FALLING && bird->at.y <= ground + 0.15f) {
            bird->at.y = ground + 0.15f;
            put(obj, bird);
            rest = 0;
            if (overWater(obj)) {
                func_8035E1D4_4FE5E4(obj);
                EnvSound_PlaySound(obj, 1, SOUND_ID_26);
                bird->how = SINKING;
            } else {
                bird->how = LYING;
            }
        } else if (bird->how == SINKING && ++rest * SINK > SUNK) {
            break;
        } else if (bird->how == LYING && ++rest > LIE_TICKS) {
            goOff(bird, i);
            Pokemon_SetState(obj, spearowFly);
        }
        if (bird->how == ROUND || bird->how == OFF) {
            face(obj, bird);
        }
        ohWait(1);
    }
    Pokemon_SetState(obj, spearowGone);
    pokemon->pathProc = NULL;
    omEndProcess(NULL);
}

POKEMON_FUNC(spearowWait)
    s32 i = pokemon->behavior;
    Bird* bird = &sBirds[i];

    HIDE_POKEMON();
    bzero(bird, sizeof(Bird));
    ohWait(1);
    while (carHeight() > COME_AT) {
        ohWait(1);
    }
    bird->how = ROUND;
    bird->angle = i * TAU / NUM_SPEAROW + 0.3f;
    bird->along = 0.0f;
    inCircle(bird, i, &bird->at);
    bird->was = bird->at;
    put(obj, bird);
    rotation->v.y = 1.5f * PI - bird->angle;
    if (rotation->v.y < 0.0f) {
        rotation->v.y += TAU;
    }
    Pokemon_CalcDistanceToPlayer(obj); // not kept up while it is hidden: it would be out of earshot
    SHOW_POKEMON();
    Pokemon_StartPathProc(obj, spearowMove);
    Pokemon_SetState(obj, spearowFly);
}

POKEMON_FUNC(spearowFly)
    s32 i = pokemon->behavior;

    pokemon->transitionGraph = sAbout;
    Pokemon_SetAnimation(obj, sBirds[i].how == OFF ? &sOffAnim : &sFlyAnim);
    ohWait(sBirds[i].how == OFF ? 5 : 60 + 75 * i); // one calls after the other
    EnvSound_PlaySoundInt(obj, 1, SPEAROW_CALL, PITCH_MOD_0, 110);
    Pokemon_WaitForFlag(obj, 0);
}

// It is off down the tunnel, past the bend; or it is under the water
POKEMON_FUNC(spearowGone)
    pokemon->transitionGraph = NULL;
    HIDE_POKEMON();
    while (true) {
        ohWait(30);
    }
}

// Struck nearby, or by an apple: knocked out of its place, and back into it
POKEMON_FUNC(spearowTumble)
    Bird* bird = &sBirds[pokemon->behavior];

    pokemon->transitionGraph = sTumbling;
    bird->drift.y -= KNOCK;
    Pokemon_ForceAnimation(obj, &sHurtAnim);
    EnvSound_PlaySoundInt(obj, 1, SPEAROW_CALL, PITCH_MOD_1, 110);
    Pokemon_WaitForFlag(obj, POKEMON_PROCESS_FLAG_ANIMATION_ENDED);
    Pokemon_SetState(obj, spearowFly);
}

// Struck itself: down it goes. Into the water it is gone; on a bank it lies a while, and then is off the same way (spearowMove)
POKEMON_FUNC(spearowFaint)
    Bird* bird = &sBirds[pokemon->behavior];

    pokemon->transitionGraph = NULL;
    bird->drift.x = bird->at.x - bird->was.x;
    bird->drift.z = bird->at.z - bird->was.z;
    bird->fall = 0.0f;
    bird->how = FALLING;
    Pokemon_ForceAnimation(obj, &sFaintAnim);
    EnvSound_PlaySoundInt(obj, 1, SPEAROW_CALL, PITCH_MOD_4, 110);
    Pokemon_WaitForFlag(obj, 0);
}

static GObj* spearowInit(s32 objID, u16 id, WorldBlock* block, WorldBlock* blockB, ObjectSpawn* spawn) {
    return Pokemon_SpawnOnGround(objID, id, block, blockB, spawn, &sData);
}

// The Cave's own table (17 species) with ours after it
#define CAVE_POKEMON 17

extern PokemonDef D_802C6234_6486E4[];

PokemonDef spearowCavePokemon[CAVE_POKEMON + 2] = { { 0, NULL, NULL, NULL } };

static PokemonDef sOurs[] = {
    { PokemonID_SPEAROW, spearowInit, pokemonChangeBlock, pokemonRemoveOne },
    { 0, NULL, NULL, NULL },
};

// In place of the Cave's call to pokemonAdd (src/cave/6401B0.c): the level's own Pokemon, then ours
void spearowPokemonAdd(WorldBlock* block, WorldBlock* blockB, PokemonDef* def) {
    ObjectSpawn spawn = { PokemonID_SPEAROW, 0, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 1.0f, 1.0f, 1.0f }, NULL };
    s32 i;

    if (spearowCavePokemon[0].id == 0) {
        for (i = 0; i < CAVE_POKEMON; i++) {
            spearowCavePokemon[i] = D_802C6234_6486E4[i];
        }
        spearowCavePokemon[CAVE_POKEMON] = sOurs[0];
        spearowCavePokemon[CAVE_POKEMON + 1] = sOurs[1];
    }
    addedVoices(PokemonID_SPEAROW);
    addedMakeRoom();
    pokemonAdd(block, blockB, def);
    if (block == NULL || block->index != WATERFALL_BLOCK) {
        return;
    }
    for (i = 0; i < NUM_SPEAROW; i++) {
        spawn.behavior = i;
        spawn.translation.x = CENTRE_X - block->descriptor->worldPos.x;
        spawn.translation.z = -1.5f - block->descriptor->worldPos.z;
        pokemonAddOne(block, blockB, &spawn, &spearowCavePokemon[CAVE_POKEMON]);
    }
}
