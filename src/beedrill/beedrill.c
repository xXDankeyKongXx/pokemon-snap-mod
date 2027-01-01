#include "common.h"
#include "app_level/app_level.h"
#include "beedrill/beedrill.h"
#include "added/voice.h"
#include "added/photos.h"
#include "assets/beedrill/frames.h"

// Three Beedrill fly through under the leaves the Metapod hang from, as the car gets there: from the far end towards it, past it,
// round, and by it again on their way out.

#define NUM_BEEDRILL 3
#define METAPOD_BLOCK 3
#define COME_AT 35.8f      // metres: the car comes along the river from x 42 to 26; before, a rock hides them
#define FLY_SPEED 0.15f    // metres a tick: 4.5 a second, over three times the car's
#define BUZZ_TICKS 19      // a buzz is 0.65 s: the next one as it ends
#define SWAY 0.35f         // metres
#define SINK 5.0f         // units a tick, once in the water
#define SUNK 170.0f       // units: nothing of it is left to see
#define TUMBLE 0.25f       // of its speed, while it is struck

extern UnkEC64Arg3 beedrill_model[];
extern AnimCmd* beedrill_fly[];
extern AnimCmd* beedrill_hurt[];
extern AnimCmd* beedrill_faint[];

f32 Pokemon_GetGroundAt(f32 x, f32 z);
void Pokemon_CalcDistanceToPlayer(GObj* obj);
void EnvSound_StopSounds(GObj* obj);
GObj* func_8035E1D4_4FE5E4(GObj* obj); // the splash a Magikarp makes

void beedrillWait(GObj* obj);
void beedrillFly(GObj* obj);
void beedrillTumble(GObj* obj);
void beedrillFall(GObj* obj);
void beedrillGone(GObj* obj);
void beedrillMove(GObj* obj);

static AnimationHeader sFlyAnim = { 1.0f, BEEDRILL_FRAMES_FLY, beedrill_fly, NULL, NULL };
static AnimationHeader sHurtAnim = { 1.2f, BEEDRILL_FRAMES_HURT, beedrill_hurt, NULL, NULL };
static AnimationHeader sFaintAnim = { 1.4f, BEEDRILL_FRAMES_FAINT, beedrill_faint, NULL, NULL };

// Their way, in the level's metres; the first and last only give it its direction. The water is at 0, the car's eyes at 1,
// the Metapod at 4.4 (tools/mod/test_beedrill_way.py)
Vec3f beedrillWay[] = {
    { 22.0f, 6.0f, 33.0f },
    { 24.0f, 5.0f, 27.0f },
    { 27.5f, 3.3f, 16.0f },
    { 29.0f, 2.7f, 8.0f },
    { 27.0f, 2.8f, 0.5f },
    { 30.0f, 2.6f, -5.5f }, // here the car is, or soon will be
    { 35.5f, 2.9f, -8.7f },
    { 41.0f, 3.7f, -11.0f },
    { 45.5f, 4.3f, -12.5f },
    { 47.5f, 4.4f, -10.5f },
    { 45.0f, 4.0f, -8.8f },
    { 40.0f, 3.2f, -9.3f },
    { 34.0f, 2.8f, -7.6f },
    { 28.8f, 2.7f, -3.5f },
    { 26.5f, 2.9f, 2.0f },
    { 28.8f, 3.2f, 9.0f },
    { 28.3f, 4.2f, 18.0f },
    { 24.0f, 7.5f, 30.0f },
    { 20.0f, 11.0f, 40.0f },
};
s32 beedrillWayEnd = sizeof(beedrillWay) / sizeof(beedrillWay[0]) - 2; // the last place they reach

// Each one's place among them, metres: to the side, above, and behind
static Vec3f sPlaces[NUM_BEEDRILL] = { { 0.0f, 0.15f, 0.0f }, { -1.1f, -0.25f, 1.5f }, { 1.15f, 0.4f, 2.6f } };
static f32 sAlong[NUM_BEEDRILL] = { 0 }; // which stretch of the way, and how far along it
static f32 sSpeed[NUM_BEEDRILL] = { 0 };
static f32 sDown[NUM_BEEDRILL] = { 0 }; // 0: at its height; 1: on the ground
static s32 sHit[NUM_BEEDRILL] = { 0 }; // by a Pester Ball itself, this time round
static s32 sTicks[NUM_BEEDRILL] = { 0 };
static f32 sFalls[NUM_BEEDRILL] = { 0 };
static f32 sSunk[NUM_BEEDRILL] = { 0 }; // units below the water

static InteractionHandler sAbout[] = {
    { POKEMON_CMD_9, beedrillFall, 0.0f, NULL },
    { POKEMON_CMD_10, beedrillTumble, 0.0f, NULL },
    { POKEMON_CMD_13, beedrillTumble, 0.0f, NULL },
    { POKEMON_CMD_58, NULL, 0.0f, NULL },
};

static InteractionHandler sTumbling[] = {
    { POKEMON_CMD_9, beedrillFall, 0.0f, NULL },
    { POKEMON_CMD_58, NULL, 0.0f, NULL },
};

static PokemonAnimationSetup sSetup = { &sFlyAnim, beedrillWait, 0, { 0 }, NULL, NULL };

static PokemonInitData sData = {
    beedrill_model, NULL, renderPokemonModelTypeIFogged, &sSetup,
    { BEEDRILL_SCALE, BEEDRILL_SCALE, BEEDRILL_SCALE }, { 0.0f, 0.0f, 0.0f }, 34.0f, POKEMON_FLAG_4, 0, 0, 0,
};

static Vec3f* origin(void) {
    return &getCurrentWorldBlock()->descriptor->worldPos;
}

static f32 blend(f32 a, f32 b, f32 c, f32 d, f32 t) {
    return 0.5f * (2.0f * b + (c - a) * t + (2.0f * a - 5.0f * b + 4.0f * c - d) * t * t + (3.0f * b - a - 3.0f * c + d) * t * t * t);
}

static f32 slope(f32 a, f32 b, f32 c, f32 d, f32 t) {
    return 0.5f * ((c - a) + 2.0f * (2.0f * a - 5.0f * b + 4.0f * c - d) * t + 3.0f * (3.0f * b - a - 3.0f * c + d) * t * t);
}

// Through every place of the way (Catmull-Rom)
static void onWay(f32 along, Vec3f* at, Vec3f* ahead) {
    s32 i = (s32) along;
    Vec3f* p = &beedrillWay[i];
    f32 t = along - i;

    at->x = blend(p[0].x, p[1].x, p[2].x, p[3].x, t);
    at->y = blend(p[0].y, p[1].y, p[2].y, p[3].y, t);
    at->z = blend(p[0].z, p[1].z, p[2].z, p[3].z, t);
    ahead->x = slope(p[0].x, p[1].x, p[2].x, p[3].x, t);
    ahead->y = slope(p[0].y, p[1].y, p[2].y, p[3].y, t);
    ahead->z = slope(p[0].z, p[1].z, p[2].z, p[3].z, t);
}

// Moves on by its speed; ends once it has gone the whole way
static s32 place(GObj* obj, s32 turns) {
    PokemonTransform* transform = GET_TRANSFORM(obj->data.dobj);
    s32 i = GET_POKEMON(obj)->behavior;
    Vec3f at;
    Vec3f ahead;
    f32 flat;
    f32 side;
    f32 yaw;
    f32 ground;

    onWay(sAlong[i], &at, &ahead);
    sAlong[i] += sSpeed[i] / sqrtf(SQ(ahead.x) + SQ(ahead.y) + SQ(ahead.z));
    if (sAlong[i] >= beedrillWayEnd - 1) {
        return false;
    }
    flat = sqrtf(SQ(ahead.x) + SQ(ahead.z));
    side = sPlaces[i].x + SWAY * sinf(sTicks[i] * 0.07f + i * 2.1f);
    at.x -= side * ahead.z / flat; // its right is the player's left as it comes
    at.z += side * ahead.x / flat;
    at.y += sPlaces[i].y + 0.6f * SWAY * sinf(sTicks[i] * 0.11f + i * 1.3f);

    transform->pos.v.x = (at.x - origin()->x) * 100.0f;
    transform->pos.v.z = (at.z - origin()->z) * 100.0f;
    ground = Pokemon_GetGroundAt(transform->pos.v.x, transform->pos.v.z) + 25.0f;
    transform->pos.v.y = (at.y - origin()->y) * 100.0f;
    transform->pos.v.y += (ground - transform->pos.v.y) * sDown[i];
    if (turns) {
        yaw = atan2f(ahead.x, ahead.z);
        Pokemon_Turn(obj->data.dobj, yaw < 0.0f ? yaw + TAU : yaw, 0.2f);
    }
    sTicks[i]++;
    return true;
}

static s32 overWater(GObj* obj) {
    PokemonTransform* transform = GET_TRANSFORM(obj->data.dobj);
    GroundResult ground;

    return getGroundAt(transform->pos.v.x, transform->pos.v.z, &ground) &&
           (ground.surfaceType == SURFACE_TYPE_337FB2 || ground.surfaceType == SURFACE_TYPE_007F66); // the second is the deep one
}

// Into the water and under
static void sink(GObj* obj) {
    PokemonTransform* transform = GET_TRANSFORM(obj->data.dobj);
    s32 i = GET_POKEMON(obj)->behavior;

    func_8035E1D4_4FE5E4(obj);
    EnvSound_PlaySound(obj, 1, SOUND_ID_26);
    while (sSunk[i] < SUNK) {
        sSunk[i] += SINK;
        transform->pos.v.y -= SINK;
        ohWait(1);
    }
}

// All its moving about, and its buzzing
POKEMON_FUNC(beedrillMove)
    s32 i = pokemon->behavior;
    s32 struck;

    while (true) {
        struck = pokemon->animHeader != &sFlyAnim;
        if (pokemon->animHeader == &sFaintAnim) {
            sFalls[i] += 0.0012f;
            sDown[i] = MIN(sDown[i] + sFalls[i], 1.0f);
            sSpeed[i] = sSpeed[i] * 0.95f;
        } else {
            sFalls[i] = 0.0f;
            sDown[i] = sDown[i] < 0.01f ? 0.0f : sDown[i] * 0.96f;
            sSpeed[i] += (FLY_SPEED * (struck ? TUMBLE : 1.0f) - sSpeed[i]) * 0.1f;
        }
        if (!place(obj, !struck)) {
            break;
        }
        if (sDown[i] >= 1.0f && overWater(obj)) {
            sink(obj);
            break;
        }
        if (!struck && (sTicks[i] + 7 * i) % BUZZ_TICKS == 0) {
            EnvSound_PlaySoundInt(obj, 1, BEEDRILL_BUZZ, PITCH_MOD_0, 14);
        }
        ohWait(1);
    }
    Pokemon_SetState(obj, beedrillGone);
    pokemon->pathProc = NULL;
    omEndProcess(NULL);
}

POKEMON_FUNC(beedrillWait)
    s32 i = pokemon->behavior;
    Vec3f at;
    Vec3f ahead;

    HIDE_POKEMON();
    sHit[i] = false;
    while (getCurrentWorldBlock()->index != METAPOD_BLOCK ||
           GET_TRANSFORM(gPlayerDObj)->pos.v.x / 100.0f + origin()->x > COME_AT) {
        ohWait(1);
    }
    ohWait(1 + (s32) (sPlaces[i].z / FLY_SPEED)); // one behind the other
    sAlong[i] = 0.0f;
    sSpeed[i] = FLY_SPEED;
    sDown[i] = 0.0f;
    sTicks[i] = 0;
    sSunk[i] = 0.0f;
    onWay(0.0f, &at, &ahead);
    rotation->v.y = atan2f(ahead.x, ahead.z);
    if (rotation->v.y < 0.0f) {
        rotation->v.y += TAU;
    }
    place(obj, false);
    Pokemon_CalcDistanceToPlayer(obj); // not kept up while it is hidden: it would be out of earshot
    SHOW_POKEMON();
    Pokemon_StartPathProc(obj, beedrillMove);
    Pokemon_SetState(obj, beedrillFly);
}

POKEMON_FUNC(beedrillFly)
    Pokemon_SetAnimation(obj, &sFlyAnim);
    pokemon->transitionGraph = sAbout;
    Pokemon_WaitForFlag(obj, 0);
}

// It has flown off, past the last place, far up the river; or it is under the water
POKEMON_FUNC(beedrillGone)
    pokemon->transitionGraph = NULL;
    EnvSound_StopSounds(obj);
    HIDE_POKEMON();
    while (true) {
        ohWait(30);
    }
}

// Struck nearby, or by an apple: knocked about, and on
POKEMON_FUNC(beedrillTumble)
    pokemon->transitionGraph = sTumbling;
    Pokemon_ForceAnimation(obj, &sHurtAnim);
    EnvSound_PlaySoundInt(obj, 1, BEEDRILL_BUZZ, PITCH_MOD_1, 14);
    Pokemon_WaitForFlag(obj, POKEMON_PROCESS_FLAG_ANIMATION_ENDED);
    Pokemon_SetState(obj, beedrillFly);
}

// Struck itself: down it goes, into the water (beedrillMove). Over a bank it lies there, and after a while is up and off again
POKEMON_FUNC(beedrillFall)
    pokemon->transitionGraph = NULL;
    sHit[pokemon->behavior] = true;
    Pokemon_ForceAnimation(obj, &sFaintAnim);
    EnvSound_PlaySoundInt(obj, 1, BEEDRILL_BUZZ, PITCH_MOD_4, 14);
    Pokemon_WaitForFlag(obj, POKEMON_PROCESS_FLAG_ANIMATION_ENDED);
    ohWait(45);
    Pokemon_SetState(obj, beedrillFly);
}

// For Venonat, which comes out then
s32 beedrillAllHit(void) {
    return sHit[0] && sHit[1] && sHit[2];
}

GObj* beedrillInit(s32 objID, u16 id, WorldBlock* block, WorldBlock* blockB, ObjectSpawn* spawn) {
    return Pokemon_SpawnOnGround(objID, id, block, blockB, spawn, &sData);
}

// With the River's others (cubonePokemonAdd)
void beedrillAdd(WorldBlock* block, WorldBlock* blockB, PokemonDef* def) {
    ObjectSpawn spawn = { PokemonID_BEEDRILL, 0, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 1.0f, 1.0f, 1.0f }, NULL };
    s32 i;

    addedVoices(PokemonID_BEEDRILL);
    if (block == NULL || block->index != METAPOD_BLOCK) {
        return;
    }
    for (i = 0; i < NUM_BEEDRILL; i++) {
        spawn.behavior = i;
        spawn.translation.x = beedrillWay[1].x - block->descriptor->worldPos.x;
        spawn.translation.z = beedrillWay[1].z - block->descriptor->worldPos.z;
        pokemonAddOne(block, blockB, &spawn, def);
    }
}
