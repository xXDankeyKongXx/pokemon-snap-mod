#include "common.h"
#include "app_level/app_level.h"
#include "venonat/venonat.h"
#include "beedrill/beedrill.h"
#include "added/voice.h"
#include "added/photos.h"
#include "assets/venonat/frames.h"

// Once all three Beedrill have been brought down with Pester Balls, a Venonat comes out of the hollow log at the end of the
// River, the one Pikachu hides in, and hops about in front of it.

#define LOG_BLOCK 5
#define COME_WITHIN 21.0f // metres from the log's mouth to the car
#define HOP_TICKS 16      // VENONAT_FRAMES_HOP
#define HOP_GROUND 3      // of them on the ground: it doesn't move on
#define HOP_LENGTH 0.85f  // metres, about

extern UnkEC64Arg3 venonat_model[];
extern AnimCmd* venonat_idle[];
extern AnimCmd* venonat_hop[];
extern AnimCmd* venonat_flip[];
extern AnimCmd* venonat_hurt[];
extern AnimCmd* venonat_faint[];

f32 Pokemon_GetGroundAt(f32 x, f32 z);
void Pokemon_CalcDistanceToPlayer(GObj* obj);

void venonatHide(GObj* obj);
void venonatComeOut(GObj* obj);
void venonatRest(GObj* obj);
void venonatFlip(GObj* obj);
void venonatHop(GObj* obj);
void venonatHopAlong(GObj* obj);
void venonatFacePlayer(GObj* obj);
void venonatHurt(GObj* obj);
void venonatFaint(GObj* obj);
void venonatGoToApple(GObj* obj);
void venonatHopToApple(GObj* obj);
void venonatEat(GObj* obj);

// Places are the level's own, in metres (tools/mod/test_venonat_places.py checks them against its ground)
typedef struct Place {
    f32 x;
    f32 z;
} Place;

// In the log; its mouth; out on the grass. The ground the game knows there is the log's top, so its floor is given here
static Place sOut[] = { { 61.0f, 36.8f }, { 59.4f, 35.45f }, { 57.8f, 34.0f } };
#define LOG_FLOOR 0.05f
#define GRASS 0.42f

// Where it hops about, all in sight of the car and clear of the log
static Place sPlaces[] = { { 57.0f, 33.6f }, { 55.8f, 31.8f }, { 58.3f, 32.6f }, { 57.2f, 30.8f } };
#define NUM_PLACES 4

static s32 sAt = 0; // the place it is at, or on its way to

static AnimationHeader sIdleAnim = { 1.0f, VENONAT_FRAMES_IDLE, venonat_idle, NULL, NULL };
static AnimationHeader sHopAnim = { 1.0f, VENONAT_FRAMES_HOP, venonat_hop, NULL, NULL };
static AnimationHeader sFlipAnim = { 1.0f, VENONAT_FRAMES_FLIP, venonat_flip, NULL, NULL };
static AnimationHeader sHurtAnim = { 1.6f, VENONAT_FRAMES_HURT, venonat_hurt, NULL, NULL };
static AnimationHeader sFaintAnim = { 1.4f, VENONAT_FRAMES_FAINT, venonat_faint, NULL, NULL };

static InteractionHandler sAbout[] = {
    { POKEMON_CMD_9, venonatFaint, 0.0f, NULL },
    { POKEMON_CMD_10, venonatHurt, 0.0f, NULL },
    { POKEMON_CMD_13, venonatHurt, 0.0f, NULL },
    { POKEMON_CMD_14, venonatGoToApple, 0.0f, NULL },
    { POKEMON_CMD_15, venonatGoToApple, 0.0f, NULL },
    { POKEMON_CMD_58, NULL, 0.0f, NULL },
};

static InteractionHandler sToApple[] = {
    { POKEMON_CMD_9, venonatFaint, 0.0f, NULL },
    { POKEMON_CMD_13, venonatHurt, 0.0f, NULL },
    { POKEMON_CMD_21, venonatRest, 0.0f, NULL },
    { POKEMON_CMD_22, venonatRest, 0.0f, NULL },
    { POKEMON_CMD_58, NULL, 0.0f, NULL },
};

static PokemonAnimationSetup sSetup = { &sIdleAnim, venonatHide, 0, { 0 }, NULL, NULL };

static PokemonInitData sData = {
    venonat_model, NULL, renderPokemonModelTypeIFogged, &sSetup,
    { VENONAT_SCALE, VENONAT_SCALE, VENONAT_SCALE }, { 0.0f, 30.0f * VENONAT_SCALE, 0.0f }, 30.0f, POKEMON_FLAG_4, 0, 0, 0,
};

static void say(GObj* obj, u8 pitch) {
    EnvSound_PlaySoundInt(obj, 1, VENONAT_CALL, pitch, 40);
}

static Vec3f* origin(void) {
    return &getCurrentWorldBlock()->descriptor->worldPos;
}

static f32 headingTo(GObj* obj, f32 x, f32 z) {
    PokemonTransform* transform = GET_TRANSFORM(obj->data.dobj);
    f32 yaw = atan2f(x - transform->pos.v.x, z - transform->pos.v.z);

    return yaw < 0.0f ? yaw + TAU : yaw;
}

static void pathDone(GObj* obj) {
    Pokemon* pokemon = GET_POKEMON(obj);

    pokemon->pathProc = NULL;
    pokemon->processFlags |= POKEMON_PROCESS_FLAG_PATH_ENDED;
    omEndProcess(NULL);
}

// Whole hops to a place. from, to: the ground's height on the way, metres; or both 0: as the game knows it
static void hopTo(GObj* obj, Place* place, f32 from, f32 to) {
    PokemonTransform* transform = GET_TRANSFORM(obj->data.dobj);
    f32 dx = (place->x - origin()->x) * 100.0f - transform->pos.v.x;
    f32 dz = (place->z - origin()->z) * 100.0f - transform->pos.v.z;
    f32 yaw = headingTo(obj, transform->pos.v.x + dx, transform->pos.v.z + dz);
    s32 hops = (s32) (sqrtf(SQ(dx) + SQ(dz)) / (HOP_LENGTH * 100.0f) + 0.5f);
    s32 steps;
    s32 step = 0;
    s32 i;

    hops = MAX(hops, 1);
    steps = hops * (HOP_TICKS - HOP_GROUND);
    for (i = 0; i < hops * HOP_TICKS; i++) {
        Pokemon_Turn(obj->data.dobj, yaw, 0.25f);
        if (i % HOP_TICKS >= HOP_GROUND) {
            step++;
            transform->pos.v.x += dx / steps; // the blocks move it along with them, so no place is kept
            transform->pos.v.z += dz / steps;
        }
        if (to != 0.0f) {
            transform->pos.v.y = (from + (to - from) * step / steps - origin()->y) * 100.0f;
        } else {
            transform->pos.v.y = Pokemon_GetGroundAt(transform->pos.v.x, transform->pos.v.z);
        }
        ohWait(1);
    }
}

static f32 carFromLog(void) {
    PokemonTransform* car = GET_TRANSFORM(gPlayerDObj);
    f32 dx = car->pos.v.x / 100.0f + origin()->x - sOut[1].x;
    f32 dz = car->pos.v.z / 100.0f + origin()->z - sOut[1].z;

    return sqrtf(SQ(dx) + SQ(dz));
}

POKEMON_FUNC(venonatHide)
    HIDE_POKEMON();
    while (!beedrillAllHit() || carFromLog() > COME_WITHIN) {
        ohWait(1);
    }
    Pokemon_SetState(obj, venonatComeOut);
}

// Nothing reaches it in the log
POKEMON_FUNC(venonatComeOut)
    pokemon->transitionGraph = NULL;
    position->v.x = (sOut[0].x - origin()->x) * 100.0f;
    position->v.z = (sOut[0].z - origin()->z) * 100.0f;
    position->v.y = (LOG_FLOOR - origin()->y) * 100.0f;
    rotation->v.y = headingTo(obj, (sOut[1].x - origin()->x) * 100.0f, (sOut[1].z - origin()->z) * 100.0f);
    Pokemon_CalcDistanceToPlayer(obj); // not kept up while it is hidden: it would be out of earshot
    SHOW_POKEMON();
    say(obj, PITCH_MOD_0);
    Pokemon_ForceAnimation(obj, &sHopAnim);
    hopTo(obj, &sOut[1], LOG_FLOOR, GRASS);
    hopTo(obj, &sOut[2], GRASS, GRASS);
    sAt = 0;
    Pokemon_SetState(obj, venonatFlip);
}

POKEMON_FUNC(venonatFacePlayer)
    while (!Pokemon_Turn(model, headingTo(obj, GET_TRANSFORM(gPlayerDObj)->pos.v.x, GET_TRANSFORM(gPlayerDObj)->pos.v.z), 0.15f)) {
        ohWait(1);
    }
    pathDone(obj);
}

// A somersault, for the car to see
POKEMON_FUNC(venonatFlip)
    pokemon->poseID = 0;
    Pokemon_SetAnimation(obj, &sIdleAnim);
    Pokemon_StartPathProc(obj, venonatFacePlayer);
    pokemon->transitionGraph = sAbout;
    Pokemon_WaitForFlag(obj, POKEMON_PROCESS_FLAG_PATH_ENDED);
    say(obj, PITCH_MOD_1);
    Pokemon_ForceAnimation(obj, &sFlipAnim);
    Pokemon_WaitForFlag(obj, POKEMON_PROCESS_FLAG_ANIMATION_ENDED);
    Pokemon_SetState(obj, venonatHop);
}

POKEMON_FUNC(venonatRest)
    pokemon->poseID = 0;
    Pokemon_ForceAnimation(obj, &sIdleAnim);
    Pokemon_StartPathProc(obj, venonatFacePlayer);
    pokemon->transitionGraph = sAbout;
    Pokemon_WaitForFlag(obj, POKEMON_PROCESS_FLAG_ANIMATION_ENDED);
    Pokemon_SetState(obj, randRange(2) == 0 ? venonatFlip : venonatHop);
}

POKEMON_FUNC(venonatHop)
    Pokemon_ForceAnimation(obj, &sHopAnim);
    Pokemon_StartPathProc(obj, venonatHopAlong);
    pokemon->transitionGraph = sAbout;
    Pokemon_WaitForFlag(obj, POKEMON_PROCESS_FLAG_PATH_ENDED);
    Pokemon_SetState(obj, venonatRest);
}

POKEMON_FUNC(venonatHopAlong)
    sAt = (sAt + 1 + randRange(NUM_PLACES - 1)) % NUM_PLACES; // another one
    hopTo(obj, &sPlaces[sAt], 0.0f, 0.0f);
    pathDone(obj);
}

static void struck(GObj* obj, AnimationHeader* anim, u8 pitch, s32 down) {
    GET_POKEMON(obj)->poseID = 0;
    GET_POKEMON(obj)->transitionGraph = NULL;
    Pokemon_StartPathProc(obj, NULL);
    Pokemon_ForceAnimation(obj, anim);
    say(obj, pitch);
    Pokemon_WaitForFlag(obj, POKEMON_PROCESS_FLAG_ANIMATION_ENDED);
    ohWait(down);
    Pokemon_SetState(obj, venonatRest);
}

void venonatHurt(GObj* obj) {
    struck(obj, &sHurtAnim, PITCH_MOD_0, 1);
}

void venonatFaint(GObj* obj) {
    struck(obj, &sFaintAnim, PITCH_MOD_1, 60);
}

POKEMON_FUNC(venonatGoToApple)
    Pokemon_SetAnimation(obj, &sHopAnim);
    Pokemon_StartPathProc(obj, venonatHopToApple);
    pokemon->transitionGraph = sToApple;
    Pokemon_WaitForFlag(obj, POKEMON_PROCESS_FLAG_PATH_ENDED);
    Pokemon_SetState(obj, pokemon->processFlags & POKEMON_PROCESS_TARGET_REACHED ? venonatEat : venonatRest);
}

POKEMON_FUNC(venonatHopToApple)
    pokemon->hSpeed = HOP_LENGTH * 100.0f / HOP_TICKS / 0.033f;
    Pokemon_RunToTarget(obj, 60.0f, 0.2f, MOVEMENT_FLAG_UPDATE_TARGET_POS);
    pathDone(obj);
}

POKEMON_FUNC(venonatEat)
    Pokemon_StartPathProc(obj, NULL);
    pokemon->transitionGraph = NULL;
    pokemon->poseID = 11; // "Oh! It's enjoying the food."
    Pokemon_SetAnimation(obj, &sIdleAnim);
    Pokemon_WaitForFlag(obj, POKEMON_PROCESS_FLAG_ANIMATION_ENDED);
    Pokemon_EatApple(obj);
    Pokemon_SetState(obj, venonatFlip);
}

GObj* venonatInit(s32 objID, u16 id, WorldBlock* block, WorldBlock* blockB, ObjectSpawn* spawn) {
    return Pokemon_SpawnOnGround(objID, id, block, blockB, spawn, &sData);
}

// With the River's others (cubonePokemonAdd)
void venonatAdd(WorldBlock* block, WorldBlock* blockB, PokemonDef* def) {
    ObjectSpawn spawn = { PokemonID_VENONAT, 0, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 1.0f, 1.0f, 1.0f }, NULL };

    addedVoices(PokemonID_VENONAT);
    if (block == NULL || block->index != LOG_BLOCK) {
        return;
    }
    spawn.translation.x = sOut[0].x - block->descriptor->worldPos.x;
    spawn.translation.z = sOut[0].z - block->descriptor->worldPos.z;
    pokemonAddOne(block, blockB, &spawn, def);
}
