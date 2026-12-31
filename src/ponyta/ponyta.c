#include "common.h"
#include "app_level/app_level.h"
#include "ponyta/ponyta.h"
#include "added/voice.h"
#include "added/photos.h"
#include "assets/ponyta/frames.h"

// A Ponyta waits beside each of two of the Volcano's Rapidash. When its Rapidash sets off along its path, it neighs and
// gallops with it, side by side, waiting when the Rapidash is stopped and catching up when it was stopped itself.

#define NUM_PONYTAS 2
#define PATH_SPEED 0.15f   // the Rapidash's own (rapidash_MoveRunAlongPath)
#define GALLOP_SPEED 0.86f // of the clip's: a stride is 253 units at its size, the path about 13.6 a tick

extern UnkEC64Arg3 ponyta_model[];
extern AnimCmd* ponyta_idle[];
extern AnimCmd* ponyta_buck[];
extern AnimCmd* ponyta_hurt[];
extern AnimCmd* ponyta_rear[];
extern AnimCmd* ponyta_run[];
extern InterpData volcano_rapidash_path1;
extern InterpData volcano_rapidash_path2;

void func_80361FBC_5023CC(Vec3f* pos, InterpData* path, f32 param);
f32 Pokemon_GetGroundAt(f32 x, f32 z);

void ponytaStart(GObj* obj);
void ponytaWait(GObj* obj);
void ponytaBuck(GObj* obj);
void ponytaRun(GObj* obj);
void ponytaFollow(GObj* obj);
void ponytaHurt(GObj* obj);
void ponytaRear(GObj* obj);

// How far to the side of the Rapidash's path: where there are no rocks to climb (tools/mod/test_ponyta_path.py)
static f32 sBeside[NUM_PONYTAS] = { -120.0f, 120.0f };
static u8 sHolding[NUM_PONYTAS] = { false, false }; // standing by, its Rapidash was stopped

static AnimationHeader sIdleAnim = { 0.6f, PONYTA_FRAMES_IDLE, ponyta_idle, NULL, NULL };
static AnimationHeader sBuckAnim = { 0.8f, PONYTA_FRAMES_BUCK, ponyta_buck, NULL, NULL };
static AnimationHeader sHurtAnim = { 0.8f, PONYTA_FRAMES_HURT, ponyta_hurt, NULL, NULL };
static AnimationHeader sRearAnim = { 0.9f, PONYTA_FRAMES_REAR, ponyta_rear, NULL, NULL };
static AnimationHeader sRunAnim = { GALLOP_SPEED, PONYTA_FRAMES_RUN, ponyta_run, NULL, NULL };

static InteractionHandler sAbout[] = {
    { POKEMON_CMD_9, ponytaHurt, 0.0f, NULL },
    { POKEMON_CMD_13, ponytaHurt, 0.0f, NULL },
    { POKEMON_CMD_10, ponytaRear, 0.0f, NULL },
    { POKEMON_CMD_14, ponytaRear, 0.0f, NULL },
    { POKEMON_CMD_58, NULL, 0.0f, NULL },
};

static PokemonAnimationSetup sSetup = { &sIdleAnim, ponytaStart, 0, { 0 }, NULL, NULL };

static PokemonInitData sData = {
    ponyta_model, NULL, renderPokemonModelTypeIFogged, &sSetup,
    { PONYTA_SCALE, PONYTA_SCALE, PONYTA_SCALE }, { 0.0f, 75.0f * PONYTA_SCALE, 0.0f }, 28.0f, POKEMON_FLAG_4, 0, 0, 0,
};

static void neigh(GObj* obj, u8 pitch) {
    EnvSound_PlaySoundInt(obj, 0, PONYTA_NEIGH, pitch, 22);
}

// The Rapidash on its path; NULL once it has gone
static Pokemon* rapidashOf(GObj* obj) {
    GObj* other;

    for (other = omGObjListHead[LINK_POKEMON]; other != NULL; other = other->next) {
        if (GET_POKEMON(other)->id == PokemonID_RAPIDASH && GET_POKEMON(other)->path == GET_POKEMON(obj)->path) {
            return GET_POKEMON(other);
        }
    }
    return NULL;
}

// Moves it by where the path is now less where it was (the level moves everything when its first block changes)
static void standBeside(GObj* obj, f32 param, Vec3f* was) {
    PokemonTransform* transform = GET_TRANSFORM(obj->data.dobj);
    Pokemon* pokemon = GET_POKEMON(obj);
    Vec3f ahead;
    Vec3f at;
    f32 yaw;

    GetInterpolatedVelocity(&ahead, pokemon->path, param);
    yaw = atan2f(ahead.x, ahead.z);
    if (yaw < 0.0f) {
        yaw += TAU;
    }
    func_80361FBC_5023CC(&at, pokemon->path, param);
    at.x = at.x * 100.0f + cosf(yaw) * sBeside[pokemon->behavior];
    at.z = at.z * 100.0f - sinf(yaw) * sBeside[pokemon->behavior];
    transform->pos.v.x += at.x - was->x;
    transform->pos.v.z += at.z - was->z;
    transform->pos.v.y = Pokemon_GetGroundAt(transform->pos.v.x, transform->pos.v.z);
    transform->rot.v.y = yaw;
    was->x = at.x;
    was->z = at.z;
}

POKEMON_FUNC(ponytaStart)
    Vec3f was = { 0, 0, 0 };

    Pokemon_ResetPathPos(obj);
    standBeside(obj, 0.0f, &was);
    Pokemon_SetState(obj, ponytaWait);
}

// Waits for the clip to end, or for its Rapidash to be off
static void waitForRapidash(GObj* obj) {
    Pokemon* pokemon = GET_POKEMON(obj);
    Pokemon* rapidash;

    while (!(pokemon->processFlags & POKEMON_PROCESS_FLAG_ANIMATION_ENDED)) {
        rapidash = rapidashOf(obj);
        if (rapidash == NULL || rapidash->pathParam > 0.0f) {
            Pokemon_SetAnimation(obj, &sRunAnim); // before the call: a new clip cuts it off
            neigh(obj, PITCH_MOD_0);
            Pokemon_StartPathProc(obj, ponytaFollow);
            Pokemon_SetState(obj, ponytaRun);
        }
        ohWait(1);
    }
}

POKEMON_FUNC(ponytaWait)
    Pokemon_SetAnimation(obj, &sIdleAnim);
    pokemon->transitionGraph = sAbout;
    waitForRapidash(obj);
    Pokemon_SetState(obj, randRange(3) == 0 ? ponytaBuck : ponytaWait);
}

POKEMON_FUNC(ponytaBuck)
    Pokemon_SetAnimation(obj, &sBuckAnim);
    pokemon->transitionGraph = sAbout;
    waitForRapidash(obj);
    Pokemon_SetState(obj, ponytaWait);
}

POKEMON_FUNC(ponytaRun)
    s32 holding = false;

    Pokemon_SetAnimation(obj, &sRunAnim);
    pokemon->transitionGraph = sAbout;
    while (!(pokemon->processFlags & POKEMON_PROCESS_FLAG_PATH_ENDED)) {
        if (holding != sHolding[pokemon->behavior]) {
            holding = sHolding[pokemon->behavior];
            Pokemon_SetAnimation(obj, holding ? &sIdleAnim : &sRunAnim);
        }
        ohWait(1);
    }
    Pokemon_RunCleanup(obj);
    Pokemon_SetState(obj, NULL);
}

// The four hooves, as the clip sets them down (tools/stadium_import/ponyta_run.py's FIRST)
static f32 hooves(GObj* obj, f32 beat) {
    static f32 sFirst[] = { 0.12f, 0.44f, 0.56f, 1.0f };
    f32 next = beat + GALLOP_SPEED / PONYTA_FRAMES_RUN;
    s32 i;

    for (i = 0; i < 4; i++) {
        if (beat < sFirst[i] && next >= sFirst[i]) {
            EnvSound_PlaySoundInt(obj, 1, SOUND_ID_128 + i, PITCH_MOD_1, 8);
        }
    }
    return next >= 1.0f ? next - 1.0f : next;
}

POKEMON_FUNC(ponytaFollow)
    Vec3f was = { 0, 0, 0 };
    Pokemon* rapidash;
    f32 beat = 0.0f;
    f32 step = PATH_SPEED / pokemon->path->duration;
    f32 pace;
    f32 behind;

    sHolding[pokemon->behavior] = false;
    pokemon->pathParam = 0.0f;
    Pokemon_ResetPathPos(obj);
    while (pokemon->pathParam < 1.0f) {
        rapidash = rapidashOf(obj);
        behind = rapidash != NULL ? (rapidash->pathParam - pokemon->pathParam) / step : 0.0f; // in ticks
        sHolding[pokemon->behavior] =
            rapidash != NULL && (rapidash->processFlags & POKEMON_PROCESS_FLAG_MOVEMENT_PAUSED) && behind < 2.0f;
        if (!sHolding[pokemon->behavior] && !(pokemon->processFlags & POKEMON_PROCESS_FLAG_MOVEMENT_PAUSED)) {
            standBeside(obj, pokemon->pathParam, &was);
            pace = 1.0f + 0.02f * behind;
            pokemon->pathParam += step * (pace < 0.7f ? 0.7f : pace > 1.4f ? 1.4f : pace);
            beat = hooves(obj, beat);
        }
        ohWait(1);
    }
    pokemon->pathProc = NULL;
    pokemon->processFlags |= POKEMON_PROCESS_FLAG_PATH_ENDED;
    omEndProcess(NULL);
}

static void startled(GObj* obj, AnimationHeader* anim, u8 pitch) {
    Pokemon* pokemon = GET_POKEMON(obj);

    pokemon->processFlags |= POKEMON_PROCESS_FLAG_MOVEMENT_PAUSED;
    Pokemon_ForceAnimation(obj, anim);
    neigh(obj, pitch);
    pokemon->transitionGraph = NULL;
    Pokemon_WaitForFlag(obj, POKEMON_PROCESS_FLAG_ANIMATION_ENDED);
    pokemon->processFlags &= ~POKEMON_PROCESS_FLAG_MOVEMENT_PAUSED;
    Pokemon_SetState(obj, pokemon->pathProc != NULL ? ponytaRun : ponytaWait);
}

void ponytaHurt(GObj* obj) {
    startled(obj, &sHurtAnim, PITCH_MOD_1);
}

void ponytaRear(GObj* obj) {
    startled(obj, &sRearAnim, PITCH_MOD_0);
}

static GObj* ponytaInit(s32 objID, u16 id, WorldBlock* block, WorldBlock* blockB, ObjectSpawn* spawn) {
    GObj* obj = Pokemon_SpawnOnGround(objID, id, block, blockB, spawn, &sData);

    omCreateProcess(obj, ponytaFlames, 1, 3);
    return obj;
}

// The Volcano's own table (volcano_PokemonDefs, 20 species) with ours after it
#define VOLCANO_POKEMON 20

PokemonDef ponytaVolcanoPokemon[VOLCANO_POKEMON + 2] = { { 0, NULL, NULL, NULL } };

static PokemonDef sOurs[] = {
    { PokemonID_PONYTA, ponytaInit, pokemonChangeBlockOnGround, pokemonRemoveOne },
    { 0, NULL, NULL, NULL },
};

// where their Rapidash stand (src/volcano/world/blocks.c); each then takes its own place beside it
static ObjectSpawn sSpawns[NUM_PONYTAS] = {
    { PokemonID_PONYTA, 0, { -22.7f, -1.6f, 7.8f }, { 0.0f, 1.0f, 0.0f }, { 1.0f, 1.0f, 1.0f }, &volcano_rapidash_path1 },
    { PokemonID_PONYTA, 1, { -4.3f, 0.7f, 11.3f }, { 0.0f, 0.0f, 0.0f }, { 1.0f, 1.0f, 1.0f }, &volcano_rapidash_path2 },
};

// In place of the Volcano's call to pokemonAdd (src/volcano/main.c): the level's own Pokemon, then ours
void ponytaPokemonAdd(WorldBlock* block, WorldBlock* blockB, PokemonDef* def) {
    s32 i;

    if (ponytaVolcanoPokemon[0].id == 0) {
        for (i = 0; i < VOLCANO_POKEMON; i++) {
            ponytaVolcanoPokemon[i] = volcano_PokemonDefs[i];
        }
        ponytaVolcanoPokemon[VOLCANO_POKEMON] = sOurs[0];
        ponytaVolcanoPokemon[VOLCANO_POKEMON + 1] = sOurs[1];
    }
    addedVoices(PokemonID_PONYTA);
    addedMakeRoom();
    pokemonAdd(block, blockB, def);
    if (block == NULL || block->index != 1) {
        return;
    }
    for (i = 0; i < NUM_PONYTAS; i++) {
        pokemonAddOne(block, blockB, &sSpawns[i], &ponytaVolcanoPokemon[VOLCANO_POKEMON]);
    }
}
