#include "common.h"
#include "app_level/app_level.h"
#include "krabby/krabby.h"
#include "tentacruel/tentacruel.h"
#include "pidgeotto/pidgeotto.h"
#include "added/voice.h"
#include "assets/krabby/frames.h"

// Two heaps of sand lie along the first stretch of shore, a Krabby under each. Now and then a heap trembles. A Pester Ball
// that hits it makes it burst, and its Krabby digs itself out, claws first, and scuttles sideways about the beach.

#define NUM_KRABBYS 2
#define CMD_DIG_OUT POKEMON_CMD_39

#define ROAM 300.0f        // how far from his heap he goes
#define WALK_SPEED 0.75f   // of the walk's own pace
#define WALK_PACE 104.0f   // units a second at that pace: two strides of 90 every 16 frames, at his size
#define TURN 0.04f

extern UnkEC64Arg3 krabby_model[];
extern AnimCmd* krabby_idle[];
extern AnimCmd* krabby_claws[];
extern AnimCmd* krabby_faint[];
extern AnimCmd* krabby_hurt[];
extern AnimCmd* krabby_walk_left[];
extern AnimCmd* krabby_walk_right[];
extern AnimCmd* krabby_dig[];
extern UnkEC64Arg3 mound_model[];
extern AnimCmd* mound_quake[];
extern AnimCmd* mound_burst[];

f32 Pokemon_WrapAngleSum(f32 angle1, f32 angle2);
s32 Pokemon_StepWalk(GObj* obj, f32 velX, f32 velZ, u32 flags);

void krabbyStart(GObj* obj);
void krabbyDigOut(GObj* obj);
void krabbyIdle(GObj* obj);
void krabbyWalkLeft(GObj* obj);
void krabbyWalkRight(GObj* obj);
void krabbyScuttle(GObj* obj);
void krabbyClaws(GObj* obj);
void krabbyHurt(GObj* obj);
void krabbyFaint(GObj* obj);
void krabbyGoToApple(GObj* obj);
void krabbyScuttleToTarget(GObj* obj);
void krabbyEat(GObj* obj);
void moundStart(GObj* obj);
void moundBurst(GObj* obj);

static GObj* sKrabbys[NUM_KRABBYS] = { NULL, NULL };

static AnimationHeader sIdleAnim = { 0.6f, KRABBY_FRAMES_IDLE, krabby_idle, NULL, NULL };
static AnimationHeader sClawsAnim = { 0.8f, KRABBY_FRAMES_CLAWS, krabby_claws, NULL, NULL };
static AnimationHeader sFaintAnim = { 0.8f, KRABBY_FRAMES_FAINT, krabby_faint, NULL, NULL };
static AnimationHeader sHurtAnim = { 0.8f, KRABBY_FRAMES_HURT, krabby_hurt, NULL, NULL };
static AnimationHeader sWalkLeftAnim = { WALK_SPEED, KRABBY_FRAMES_WALK_LEFT, krabby_walk_left, NULL, NULL };
static AnimationHeader sWalkRightAnim = { WALK_SPEED, KRABBY_FRAMES_WALK_RIGHT, krabby_walk_right, NULL, NULL };
static AnimationHeader sDigAnim = { 0.7f, KRABBY_FRAMES_DIG, krabby_dig, NULL, NULL };
static AnimationHeader sQuakeAnim = { 0.7f, MOUND_FRAMES_QUAKE, mound_quake, NULL, NULL };
static AnimationHeader sBurstAnim = { 0.7f, MOUND_FRAMES_BURST, mound_burst, NULL, NULL };

static InteractionHandler sBuried[] = {
    { CMD_DIG_OUT, krabbyDigOut, 0.0f, NULL },
    { POKEMON_CMD_58, NULL, 0.0f, NULL },
};

static InteractionHandler sAbout[] = {
    { POKEMON_CMD_9, krabbyFaint, 0.0f, NULL },
    { POKEMON_CMD_10, krabbyHurt, 0.0f, NULL },
    { POKEMON_CMD_13, krabbyHurt, 0.0f, NULL },
    { POKEMON_CMD_14, krabbyGoToApple, 0.0f, NULL },
    { POKEMON_CMD_15, krabbyGoToApple, 0.0f, NULL },
    { POKEMON_CMD_58, NULL, 0.0f, NULL },
};

static InteractionHandler sToApple[] = {
    { POKEMON_CMD_9, krabbyFaint, 0.0f, NULL },
    { POKEMON_CMD_13, krabbyHurt, 0.0f, NULL },
    { POKEMON_CMD_21, krabbyIdle, 0.0f, NULL },
    { POKEMON_CMD_22, krabbyIdle, 0.0f, NULL },
    { POKEMON_CMD_58, NULL, 0.0f, NULL },
};

static InteractionHandler sHeap[] = {
    { POKEMON_CMD_9, moundBurst, 0.0f, NULL },
    { POKEMON_CMD_10, moundBurst, 0.0f, NULL }, // or bursts right beside it
    { POKEMON_CMD_58, NULL, 0.0f, NULL },
};

static RandomState sNext[] = {
    { 40, krabbyWalkLeft }, { 40, krabbyWalkRight }, { 20, krabbyClaws }, { 0, NULL }
};

static PokemonAnimationSetup sKrabbySetup = { &sIdleAnim, krabbyStart, 0, { 0 }, NULL, NULL };
static PokemonAnimationSetup sMoundSetup = { &sQuakeAnim, moundStart, 0, { 0 }, NULL, NULL };

static PokemonInitData sKrabbyData = {
    krabby_model, NULL, renderPokemonModelTypeIFogged, &sKrabbySetup,
    { 3.2f, 3.2f, 3.2f }, { 0.0f, 45.0f * 3.2f, 0.0f }, 17.0f, POKEMON_FLAG_4, 0, 0, 0, // 4: the camera counts him
};
static PokemonInitData sMoundData = {
    mound_model, NULL, renderPokemonModelTypeIFogged, &sMoundSetup,
    { 1.0f, 1.0f, 1.0f }, { 0.0f, 25.0f, 0.0f }, 95.0f, 0, 0, 0, 0,
};

static void say(GObj* obj, s32 soundID, u8 pitch) {
    EnvSound_PlaySoundInt(obj, 0, soundID, pitch, 20);
}

POKEMON_FUNC(krabbyStart)
    pokemon->tangible = false;
    obj->flags |= GOBJ_FLAG_2 | GOBJ_FLAG_HIDDEN;
    pokemon->transitionGraph = sBuried;
    Pokemon_WaitForFlag(obj, 0);
    Pokemon_SetState(obj, NULL);
}

POKEMON_FUNC(krabbyDigOut)
    pokemon->transitionGraph = NULL;
    ohWait(14); // the heap swells first
    Pokemon_SetAnimation(obj, &sDigAnim);
    say(obj, KRABBY_CALL, PITCH_MOD_0);
    obj->flags = 0;
    pokemon->tangible = true; // a photo shows him from here on
    Pokemon_WaitForFlag(obj, POKEMON_PROCESS_FLAG_ANIMATION_ENDED);
    Pokemon_SetState(obj, krabbyClaws);
}

POKEMON_FUNC(krabbyIdle)
    Pokemon_StartPathProc(obj, NULL);
    Pokemon_SetAnimation(obj, &sIdleAnim);
    pokemon->transitionGraph = sAbout;
    Pokemon_WaitForFlag(obj, POKEMON_PROCESS_FLAG_ANIMATION_ENDED);
    Pokemon_SetStateRandom(obj, sNext);
}

static void walk(GObj* obj, AnimationHeader* anim, s32 way) {
    Pokemon* pokemon = GET_POKEMON(obj);

    Pokemon_SetAnimation(obj, anim);
    pokemon->pokemonLoopTarget = 4 + randRange(5);
    pokemon->miscVars[0].field1 = way;
    Pokemon_StartPathProc(obj, krabbyScuttle);
    pokemon->transitionGraph = sAbout;
    Pokemon_WaitForFlag(obj, POKEMON_PROCESS_FLAG_ANIMATION_ENDED | POKEMON_PROCESS_FLAG_PATH_ENDED);
    if (pokemon->processFlags & POKEMON_PROCESS_FLAG_PATH_ENDED) {
        // something is in the way: back the way he came
        Pokemon_SetState(obj, way > 0 ? krabbyWalkRight : krabbyWalkLeft);
    }
    Pokemon_SetState(obj, krabbyIdle);
}

void krabbyWalkLeft(GObj* obj) {
    walk(obj, &sWalkLeftAnim, 1);
}

void krabbyWalkRight(GObj* obj) {
    walk(obj, &sWalkRightAnim, -1);
}

// One step along his own left (way 1) or right (-1), turned a little so that he drifts towards (x, z). TRUE: blocked.
static s32 sidestep(GObj* obj, s32 way, f32 x, f32 z, f32 turn) {
    PokemonTransform* transform = GET_TRANSFORM(obj->data.dobj);
    Pokemon* pokemon = GET_POKEMON(obj);
    f32 yaw = transform->rot.v.y;
    f32 speed = WALK_PACE * WALK_SPEED * 0.033f * way;
    f32 dx = cosf(yaw);
    f32 dz = -sinf(yaw);
    f32 side = way * (dz * (x - transform->pos.v.x) - dx * (z - transform->pos.v.z));

    if (pokemon->processFlags & POKEMON_PROCESS_FLAG_MOVEMENT_PAUSED) {
        return false;
    }
    if (ABS(side) > 10.0f || way * (dx * (x - transform->pos.v.x) + dz * (z - transform->pos.v.z)) < 0.0f) {
        transform->rot.v.y = Pokemon_WrapAngleSum(yaw, side > 0.0f ? turn : -turn);
    }
    return Pokemon_StepWalk(obj, dx * speed, dz * speed, MOVEMENT_FLAG_ON_GROUND);
}

static f32 distanceTo(GObj* obj, f32 x, f32 z) {
    PokemonTransform* transform = GET_TRANSFORM(obj->data.dobj);

    return sqrtf(SQ(x - transform->pos.v.x) + SQ(z - transform->pos.v.z));
}

POKEMON_FUNC(krabbyScuttle)
    f32 turn;
    s32 way = pokemon->miscVars[0].field1;

    while (true) {
        turn = distanceTo(obj, pokemon->pos1.x, pokemon->pos1.z) > ROAM ? TURN : 0.0f;
        if (sidestep(obj, way, pokemon->pos1.x, pokemon->pos1.z, turn)) {
            break;
        }
        ohWait(1);
    }
    pokemon->pathProc = NULL;
    pokemon->processFlags |= POKEMON_PROCESS_FLAG_PATH_ENDED;
    omEndProcess(NULL);
}

POKEMON_FUNC(krabbyClaws)
    Pokemon_StartPathProc(obj, NULL);
    Pokemon_SetAnimation(obj, &sClawsAnim);
    if (EnvSound_GetSoundHandle(KRABBY_CALL) == -1) { // still calling, just dug out
        say(obj, KRABBY_WORD, PITCH_MOD_0);
    }
    pokemon->transitionGraph = sAbout;
    Pokemon_WaitForFlag(obj, POKEMON_PROCESS_FLAG_ANIMATION_ENDED);
    Pokemon_SetState(obj, krabbyIdle);
}

POKEMON_FUNC(krabbyHurt)
    Pokemon_StartPathProc(obj, NULL);
    Pokemon_ForceAnimation(obj, &sHurtAnim);
    say(obj, KRABBY_WORD, PITCH_MOD_0);
    pokemon->transitionGraph = NULL;
    Pokemon_WaitForFlag(obj, POKEMON_PROCESS_FLAG_ANIMATION_ENDED);
    Pokemon_SetState(obj, krabbyIdle);
}

POKEMON_FUNC(krabbyFaint)
    Pokemon_StartPathProc(obj, NULL);
    Pokemon_ForceAnimation(obj, &sFaintAnim);
    say(obj, KRABBY_WORD, PITCH_MOD_1);
    pokemon->transitionGraph = NULL;
    Pokemon_WaitForFlag(obj, POKEMON_PROCESS_FLAG_ANIMATION_ENDED);
    ohWait(60); // flat out
    Pokemon_SetState(obj, krabbyIdle);
}

POKEMON_FUNC(krabbyGoToApple)
    Pokemon_SetAnimation(obj, &sWalkLeftAnim);
    pokemon->pokemonLoopTarget = 60;
    Pokemon_StartPathProc(obj, krabbyScuttleToTarget);
    pokemon->transitionGraph = sToApple;
    Pokemon_WaitForFlag(obj, POKEMON_PROCESS_FLAG_ANIMATION_ENDED | POKEMON_PROCESS_FLAG_PATH_ENDED);
    if (pokemon->processFlags & POKEMON_PROCESS_TARGET_REACHED) {
        Pokemon_SetState(obj, krabbyEat);
    }
    Pokemon_SetState(obj, krabbyIdle);
}

POKEMON_FUNC(krabbyScuttleToTarget)
    pokemon->processFlags &= ~POKEMON_PROCESS_TARGET_REACHED;
    while (pokemon->interactionTarget != NULL) {
        Mtx3Float* at = &pokemon->interactionTarget->data.dobj->position; // apples have no transform of their own

        if (distanceTo(obj, at->v.x, at->v.z) < 60.0f) {
            pokemon->processFlags |= POKEMON_PROCESS_TARGET_REACHED;
            break;
        }
        if (sidestep(obj, 1, at->v.x, at->v.z, 0.12f)) {
            break;
        }
        ohWait(1);
    }
    pokemon->pathProc = NULL;
    pokemon->processFlags |= POKEMON_PROCESS_FLAG_PATH_ENDED;
    omEndProcess(NULL);
}

POKEMON_FUNC(krabbyEat)
    Pokemon_StartPathProc(obj, NULL);
    pokemon->transitionGraph = NULL;
    pokemon->poseID = 11; // "Oh! It's enjoying the food."
    Pokemon_SetAnimation(obj, &sClawsAnim); // time for a photo of it
    Pokemon_WaitForFlag(obj, POKEMON_PROCESS_FLAG_ANIMATION_ENDED);
    Pokemon_EatApple(obj);
    pokemon->poseID = 0;
    Pokemon_SetState(obj, krabbyIdle);
}

POKEMON_FUNC(moundStart)
    Pokemon_SetAnimation(obj, &sQuakeAnim);
    pokemon->transitionGraph = sHeap;
    Pokemon_WaitForFlag(obj, 0);
    Pokemon_SetState(obj, NULL);
}

POKEMON_FUNC(moundBurst)
    pokemon->transitionGraph = NULL;
    pokemon->tangible = false;
    EnvSound_PlaySoundInt(obj, 1, SOUND_ID_30, 128, 20);
    if (sKrabbys[pokemon->behavior] != NULL) {
        cmdSendCommand(sKrabbys[pokemon->behavior], CMD_DIG_OUT, obj);
    }
    Pokemon_SetAnimation(obj, &sBurstAnim);
    Pokemon_WaitForFlag(obj, POKEMON_PROCESS_FLAG_ANIMATION_ENDED);
    Pokemon_SetState(obj, NULL);
}

static GObj* krabbyInit(s32 objID, u16 id, WorldBlock* block, WorldBlock* blockB, ObjectSpawn* spawn) {
    return sKrabbys[spawn->behavior] = Pokemon_SpawnOnGround(objID, id, block, blockB, spawn, &sKrabbyData);
}

static GObj* moundInit(s32 objID, u16 id, WorldBlock* block, WorldBlock* blockB, ObjectSpawn* spawn) {
    return Pokemon_SpawnOnGround(objID, id, block, blockB, spawn, &sMoundData);
}

static void krabbyRemove(GObj* obj) {
    s32 i;

    for (i = 0; i < NUM_KRABBYS; i++) {
        if (sKrabbys[i] == obj) {
            sKrabbys[i] = NULL;
        }
    }
    pokemonRemoveOne(obj);
}

// The Beach's own table (beachPokemonData, 16 species) with ours after it
#define BEACH_POKEMON 16
#define KRABBY_ROW BEACH_POKEMON
#define TENTACRUEL_ROW (BEACH_POKEMON + 2)
#define PIDGEOTTO_ROW (BEACH_POKEMON + 4)
#define NUM_OURS 6 // with the 0 that ends it

PokemonDef krabbyBeachPokemon[BEACH_POKEMON + NUM_OURS] = { { 0, NULL, NULL, NULL } };

static PokemonDef sOurs[] = {
    { PokemonID_KRABBY, krabbyInit, pokemonChangeBlockOnGround, krabbyRemove },
    { MOUND_ID, moundInit, pokemonChangeBlockOnGround, pokemonRemoveOne },
    { PokemonID_TENTACRUEL, tentacruelInit, pokemonChangeBlock, pokemonRemoveOne },
    { WHIRLPOOL_ID, whirlpoolInit, pokemonChangeBlock, whirlpoolRemove },
    { PokemonID_PIDGEOTTO, pidgeottoInit, pokemonChangeBlock, pokemonRemoveOne },
    { 0, NULL, NULL, NULL },
};

// metres from the first block's middle; the rail runs along x = 1.5 there and then x = -4
static ObjectSpawn sSpawns[NUM_KRABBYS] = {
    { PokemonID_KRABBY, 0, { -5.0f, 0.0f, 12.0f }, { 0.0f, 1.9f, 0.0f }, { 1.0f, 1.0f, 1.0f }, NULL },
    { PokemonID_KRABBY, 1, { -10.5f, 0.0f, 21.5f }, { 0.0f, 2.2f, 0.0f }, { 1.0f, 1.0f, 1.0f }, NULL },
};

// In place of the Beach's call to pokemonAdd (src/beach/55C110.c): the level's own Pokemon, then ours
void krabbyPokemonAdd(WorldBlock* block, WorldBlock* blockB, PokemonDef* def) {
    ObjectSpawn mound;
    s32 i;

    if (krabbyBeachPokemon[0].id == 0) {
        for (i = 0; i < BEACH_POKEMON; i++) {
            krabbyBeachPokemon[i] = beachPokemonData[i];
        }
        for (i = 0; i < NUM_OURS; i++) {
            krabbyBeachPokemon[BEACH_POKEMON + i] = sOurs[i];
        }
    }
    addedVoices(PokemonID_KRABBY);
    pokemonAdd(block, blockB, def);
    tentacruelAdd(block, blockB, &krabbyBeachPokemon[TENTACRUEL_ROW]);
    pidgeottoAdd(block, blockB, &krabbyBeachPokemon[PIDGEOTTO_ROW]);
    if (block == NULL || block->index != 0) {
        return;
    }
    for (i = 0; i < NUM_KRABBYS; i++) {
        pokemonAddOne(block, blockB, &sSpawns[i], &krabbyBeachPokemon[KRABBY_ROW]);
        mound = sSpawns[i];
        mound.id = MOUND_ID;
        pokemonAddOne(block, blockB, &mound, &krabbyBeachPokemon[KRABBY_ROW + 1]);
    }
}
