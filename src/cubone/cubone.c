#include "common.h"
#include "app_level/app_level.h"
#include "cubone/cubone.h"
#include "beedrill/beedrill.h"
#include "venonat/venonat.h"
#include "added/voice.h"
#include "added/photos.h"
#include "assets/cubone/frames.h"

// Two Cubone wait out of sight behind the hill Vileplume sleeps under. When the Poke Flute reaches Vileplume they run over the
// top, leap down to the grass and watch it dance; when the dance is over (or never starts) they walk about there.

#define NUM_CUBONES 2
#define WALK_SPEED 1.2f // of the clip's
#define RUN_SPEED 2.2f
#define PACE(advance, frames, speed) ((advance) * CUBONE_SCALE * 0.1f / (frames) * (speed)) // units a tick
#define WALK_PACE PACE(CUBONE_WALK_ADVANCE, CUBONE_FRAMES_WALK, WALK_SPEED)
#define RUN_PACE PACE(CUBONE_RUN_ADVANCE, CUBONE_FRAMES_RUN, RUN_SPEED)
#define CALL_TICK(cubone) (20 + 25 * (cubone)) // of a juggle: not both at once
#define LEAP_TICKS 17
#define LEAP_HEIGHT 60.0f

extern UnkEC64Arg3 cubone_model[];
extern AnimCmd* cubone_idle[];
extern AnimCmd* cubone_juggle[];
extern AnimCmd* cubone_hurt[];
extern AnimCmd* cubone_faint[];
extern AnimCmd* cubone_walk[];
extern AnimCmd* cubone_run[];
extern PokemonDef D_802E271C_6CA4FC[]; // the River's own
extern AnimationHeader D_802E3F08_6CBCE8; // Vileplume's dance to each of the flute's three songs
extern AnimationHeader D_802E3F1C_6CBCFC;
extern AnimationHeader D_802E3F30_6CBD10;

f32 Pokemon_GetGroundAt(f32 x, f32 z);
void Pokemon_RunInteractions(GObj* obj);

void cuboneHide(GObj* obj);
void cuboneEnter(GObj* obj);
void cuboneComeOver(GObj* obj);
void cuboneWatch(GObj* obj);
void cuboneFaceVileplume(GObj* obj);
void cuboneWalk(GObj* obj);
void cuboneStroll(GObj* obj);
void cuboneRest(GObj* obj);
void cuboneHurt(GObj* obj);
void cuboneFaint(GObj* obj);
void cuboneGoToApple(GObj* obj);
void cuboneRunToApple(GObj* obj);
void cuboneEat(GObj* obj);

// Places are the level's own, in metres (tools/mod/test_cubone_places.py checks them against its ground)
typedef struct Place {
    f32 x;
    f32 z;
} Place;

typedef struct Way {
    Place start; // behind the hill
    Place top;   // where it leaps
    Place grass; // where it lands
    Place on[3]; // then round Vileplume, to where it watches from
    f32 west;    // its part of the grass to walk about in
    f32 east;
} Way;

static Way sWays[NUM_CUBONES] = {
    { { 32.3f, -13.2f }, { 32.3f, -16.5f }, { 33.0f, -18.1f }, { { 33.6f, -19.4f }, { 33.3f, -21.0f }, { 32.0f, -21.9f } }, 33.6f, 37.2f },
    { { 30.9f, -13.4f }, { 30.9f, -16.4f }, { 32.2f, -18.0f }, { { 33.2f, -18.2f }, { 33.8f, -18.4f }, { 34.4f, -18.7f } }, 37.6f, 41.0f },
};
#define GRASS_SOUTH -22.2f
#define GRASS_NORTH -19.4f
#define HIDDEN_FROM -20.0f // north of this the car sees behind the hill

static AnimationHeader sIdleAnim = { 0.6f, CUBONE_FRAMES_IDLE, cubone_idle, NULL, NULL };
static AnimationHeader sJuggleAnim = { 0.8f, CUBONE_FRAMES_JUGGLE, cubone_juggle, NULL, NULL };
static AnimationHeader sHurtAnim = { 1.0f, CUBONE_FRAMES_HURT, cubone_hurt, NULL, NULL };
static AnimationHeader sFaintAnim = { 1.0f, CUBONE_FRAMES_FAINT, cubone_faint, NULL, NULL };
static AnimationHeader sWalkAnim = { WALK_SPEED, CUBONE_FRAMES_WALK, cubone_walk, NULL, NULL };
static AnimationHeader sRunAnim = { RUN_SPEED, CUBONE_FRAMES_RUN, cubone_run, NULL, NULL };

static InteractionHandler sAbout[] = {
    { POKEMON_CMD_9, cuboneFaint, 0.0f, NULL },
    { POKEMON_CMD_10, cuboneHurt, 0.0f, NULL },
    { POKEMON_CMD_13, cuboneHurt, 0.0f, NULL },
    { POKEMON_CMD_14, cuboneGoToApple, 0.0f, NULL },
    { POKEMON_CMD_15, cuboneGoToApple, 0.0f, NULL },
    { POKEMON_CMD_58, NULL, 0.0f, NULL },
};

static InteractionHandler sToApple[] = {
    { POKEMON_CMD_9, cuboneFaint, 0.0f, NULL },
    { POKEMON_CMD_13, cuboneHurt, 0.0f, NULL },
    { POKEMON_CMD_21, cuboneRest, 0.0f, NULL },
    { POKEMON_CMD_22, cuboneRest, 0.0f, NULL },
    { POKEMON_CMD_58, NULL, 0.0f, NULL },
};

static PokemonAnimationSetup sSetup = { &sIdleAnim, cuboneHide, 0, { 0 }, NULL, NULL };

static PokemonInitData sData = {
    cubone_model, NULL, renderPokemonModelTypeIFogged, &sSetup,
    { CUBONE_SCALE, CUBONE_SCALE, CUBONE_SCALE }, { 0.0f, 42.0f * CUBONE_SCALE, 0.0f }, 9.0f, POKEMON_FLAG_4, 0, 0, 0,
};

static void say(GObj* obj, u8 pitch) {
    EnvSound_PlaySoundInt(obj, 0, CUBONE_CALL, pitch, 14);
}

static GObj* vileplume(void) {
    GObj* other;

    for (other = omGObjListHead[LINK_POKEMON]; other != NULL; other = other->next) {
        if (GET_POKEMON(other)->id == PokemonID_VILEPLUME) {
            return other;
        }
    }
    return NULL;
}

static s32 itDances(void) {
    GObj* other = vileplume();
    AnimationHeader* anim;

    if (other == NULL) {
        return false;
    }
    anim = GET_POKEMON(other)->animHeader;
    return anim == &D_802E3F08_6CBCE8 || anim == &D_802E3F1C_6CBCFC || anim == &D_802E3F30_6CBD10;
}

// Vileplume dances, or is waking up to the flute
static s32 somethingToWatch(void) {
    GObj* other = vileplume();

    return other != NULL && (itDances() || Pokemon_HearsPokeFlute(other));
}

// For a photo: juggling its bone to the dance is a special picture (cuboneScore). Watching is fine from behind
static void pose(GObj* obj, s32 watching) {
    Pokemon* pokemon = GET_POKEMON(obj);

    pokemon->specialPoseID = watching && pokemon->animHeader == &sJuggleAnim ? SPECIAL_CUBONE : 0;
    pokemon->poseID = watching && pokemon->animHeader == &sIdleAnim ? 34 : 0; // "It sure is happy!"
}

// Where a place is now, in units: they count from the block the car is in
static void here(Place* place, Vec3f* at) {
    Vec3f* origin = &getCurrentWorldBlock()->descriptor->worldPos;

    at->x = (place->x - origin->x) * 100.0f;
    at->z = (place->z - origin->z) * 100.0f;
}

static f32 headingTo(GObj* obj, f32 x, f32 z) {
    PokemonTransform* transform = GET_TRANSFORM(obj->data.dobj);
    f32 yaw = atan2f(x - transform->pos.v.x, z - transform->pos.v.z);

    return yaw < 0.0f ? yaw + TAU : yaw;
}

// A tick's run straight to a place, whatever the slope. TRUE: there.
static s32 runTo(GObj* obj, Place* place) {
    PokemonTransform* transform = GET_TRANSFORM(obj->data.dobj);
    Vec3f to;
    f32 dx;
    f32 dz;
    f32 left;

    here(place, &to);
    dx = to.x - transform->pos.v.x;
    dz = to.z - transform->pos.v.z;
    left = sqrtf(SQ(dx) + SQ(dz));
    if (left <= RUN_PACE) {
        return true;
    }
    Pokemon_Turn(obj->data.dobj, headingTo(obj, to.x, to.z), 0.3f);
    transform->pos.v.x += dx * RUN_PACE / left;
    transform->pos.v.z += dz * RUN_PACE / left;
    transform->pos.v.y = Pokemon_GetGroundAt(transform->pos.v.x, transform->pos.v.z);
    return false;
}

static void pathDone(GObj* obj) {
    Pokemon* pokemon = GET_POKEMON(obj);

    pokemon->pathProc = NULL;
    pokemon->processFlags |= POKEMON_PROCESS_FLAG_PATH_ENDED;
    omEndProcess(NULL);
}

POKEMON_FUNC(cuboneHide)
    GObj* other;

    HIDE_POKEMON();
    while (true) {
        other = vileplume();
        if (other != NULL && Pokemon_HearsPokeFlute(other) &&
            GET_TRANSFORM(gPlayerDObj)->pos.v.z / 100.0f + getCurrentWorldBlock()->descriptor->worldPos.z < HIDDEN_FROM) {
            break;
        }
        ohWait(1);
    }
    Pokemon_SetState(obj, cuboneEnter);
}

// Nothing stops them here, the flute falling silent neither
POKEMON_FUNC(cuboneEnter)
    pokemon->transitionGraph = NULL;
    ohWait(1 + 13 * pokemon->behavior);
    SHOW_POKEMON();
    Pokemon_SetAnimation(obj, &sRunAnim);
    Pokemon_StartPathProc(obj, cuboneComeOver);
    Pokemon_WaitForFlag(obj, POKEMON_PROCESS_FLAG_PATH_ENDED);
    Pokemon_SetState(obj, somethingToWatch() ? cuboneWatch : cuboneRest);
}

POKEMON_FUNC(cuboneComeOver)
    Way* way = &sWays[pokemon->behavior];
    Vec3f from;
    Vec3f to;
    f32 t;
    s32 i;

    while (!runTo(obj, &way->top)) {
        ohWait(1);
    }
    say(obj, pokemon->behavior == 0 ? PITCH_MOD_0 : PITCH_MOD_1);
    pokemon->poseID = 52; // "Nice jump."
    for (i = 1; i <= LEAP_TICKS; i++) {
        t = (f32) i / LEAP_TICKS;
        here(&way->top, &from);
        here(&way->grass, &to);
        from.y = Pokemon_GetGroundAt(from.x, from.z);
        to.y = Pokemon_GetGroundAt(to.x, to.z);
        position->v.x = from.x + (to.x - from.x) * t;
        position->v.z = from.z + (to.z - from.z) * t;
        position->v.y = from.y + (to.y - from.y) * t + 4.0f * LEAP_HEIGHT * t * (1.0f - t);
        Pokemon_Turn(model, headingTo(obj, to.x, to.z), 0.2f);
        ohWait(1);
    }
    pokemon->poseID = 0;
    for (i = 0; i < 3; i++) {
        while (!runTo(obj, &way->on[i])) {
            ohWait(1);
        }
    }
    pathDone(obj);
}

POKEMON_FUNC(cuboneWatch)
    s32 ticks = 0;

    Pokemon_ForceAnimation(obj, randRange(2) == 0 ? &sJuggleAnim : &sIdleAnim); // also twice the same
    Pokemon_StartPathProc(obj, cuboneFaceVileplume);
    pokemon->transitionGraph = sAbout;
    while (!(pokemon->processFlags & POKEMON_PROCESS_FLAG_ANIMATION_ENDED)) {
        if (!somethingToWatch()) {
            Pokemon_SetState(obj, cuboneWalk);
        }
        pose(obj, itDances());
        if (pokemon->animHeader == &sJuggleAnim && ++ticks == CALL_TICK(pokemon->behavior)) {
            say(obj, pokemon->behavior == 0 ? PITCH_MOD_0 : PITCH_MOD_1);
        }
        Pokemon_RunInteractions(obj);
        ohWait(1);
    }
    Pokemon_SetState(obj, somethingToWatch() ? cuboneWatch : cuboneWalk);
}

POKEMON_FUNC(cuboneFaceVileplume)
    GObj* other;

    while ((other = vileplume()) != NULL) {
        Mtx3Float* at = &GET_TRANSFORM(other->data.dobj)->pos;

        if (Pokemon_Turn(model, headingTo(obj, at->v.x, at->v.z), 0.15f)) {
            break;
        }
        ohWait(1);
    }
    pathDone(obj);
}

// Waits for the flags; off to watch if Vileplume dances again
static void about(GObj* obj, u32 flags) {
    Pokemon* pokemon = GET_POKEMON(obj);

    pokemon->transitionGraph = sAbout;
    while (!(pokemon->processFlags & flags)) {
        if (somethingToWatch()) {
            Pokemon_SetState(obj, cuboneWatch);
        }
        Pokemon_RunInteractions(obj);
        ohWait(1);
    }
}

POKEMON_FUNC(cuboneWalk)
    Way* way = &sWays[pokemon->behavior];
    Place place;
    Vec3f at;

    pose(obj, false);
    place.x = way->west + (way->east - way->west) * randRange(100) / 100.0f;
    place.z = GRASS_SOUTH + (GRASS_NORTH - GRASS_SOUTH) * randRange(100) / 100.0f;
    here(&place, &at);
    Pokemon_SetTargetPos(obj, at.x, at.z); // moves with the blocks by itself
    Pokemon_SetAnimation(obj, &sWalkAnim);
    Pokemon_StartPathProc(obj, cuboneStroll);
    about(obj, POKEMON_PROCESS_FLAG_PATH_ENDED);
    Pokemon_SetState(obj, cuboneRest);
}

POKEMON_FUNC(cuboneStroll)
    pokemon->hSpeed = WALK_PACE / 0.033f;
    while (!Pokemon_Turn(model, headingTo(obj, pokemon->targetPos.x, pokemon->targetPos.z), 0.12f)) {
        ohWait(1);
    }
    Pokemon_RunToTargetPos(obj, 0.1f);
    pathDone(obj);
}

POKEMON_FUNC(cuboneRest)
    pose(obj, false);
    Pokemon_StartPathProc(obj, NULL);
    Pokemon_SetAnimation(obj, &sIdleAnim);
    about(obj, POKEMON_PROCESS_FLAG_ANIMATION_ENDED);
    Pokemon_SetState(obj, cuboneWalk);
}

static void struck(GObj* obj, AnimationHeader* anim, u8 pitch, s32 down) {
    pose(obj, false);
    Pokemon_StartPathProc(obj, NULL);
    Pokemon_ForceAnimation(obj, anim);
    say(obj, pitch);
    GET_POKEMON(obj)->transitionGraph = NULL;
    Pokemon_WaitForFlag(obj, POKEMON_PROCESS_FLAG_ANIMATION_ENDED);
    ohWait(down);
    Pokemon_SetState(obj, cuboneRest);
}

void cuboneHurt(GObj* obj) {
    struck(obj, &sHurtAnim, PITCH_MOD_0, 1);
}

void cuboneFaint(GObj* obj) {
    struck(obj, &sFaintAnim, PITCH_MOD_1, 60);
}

POKEMON_FUNC(cuboneGoToApple)
    pose(obj, false);
    Pokemon_SetAnimation(obj, &sRunAnim);
    Pokemon_StartPathProc(obj, cuboneRunToApple);
    pokemon->transitionGraph = sToApple;
    Pokemon_WaitForFlag(obj, POKEMON_PROCESS_FLAG_PATH_ENDED);
    Pokemon_SetState(obj, pokemon->processFlags & POKEMON_PROCESS_TARGET_REACHED ? cuboneEat : cuboneRest);
}

POKEMON_FUNC(cuboneRunToApple)
    pokemon->hSpeed = RUN_PACE / 0.033f;
    Pokemon_RunToTarget(obj, 50.0f, 0.2f, MOVEMENT_FLAG_UPDATE_TARGET_POS);
    pathDone(obj);
}

POKEMON_FUNC(cuboneEat)
    Pokemon_StartPathProc(obj, NULL);
    pokemon->transitionGraph = NULL;
    pokemon->poseID = 11; // "Oh! It's enjoying the food."
    Pokemon_SetAnimation(obj, &sIdleAnim);
    Pokemon_WaitForFlag(obj, POKEMON_PROCESS_FLAG_ANIMATION_ENDED);
    Pokemon_EatApple(obj);
    pokemon->poseID = 0;
    Pokemon_SetState(obj, cuboneRest);
}

static GObj* cuboneInit(s32 objID, u16 id, WorldBlock* block, WorldBlock* blockB, ObjectSpawn* spawn) {
    return Pokemon_SpawnOnGround(objID, id, block, blockB, spawn, &sData);
}

// The River's own table (24 species) with ours after it
#define RIVER_POKEMON 24
#define RIVER_BLOCK 2 // Vileplume's

PokemonDef cuboneRiverPokemon[RIVER_POKEMON + 4] = { { 0, NULL, NULL, NULL } };

static PokemonDef sOurs[] = {
    { PokemonID_CUBONE, cuboneInit, pokemonChangeBlockOnGround, pokemonRemoveOne },
    { PokemonID_BEEDRILL, beedrillInit, pokemonChangeBlock, pokemonRemoveOne },
    { PokemonID_VENONAT, venonatInit, pokemonChangeBlock, pokemonRemoveOne },
    { 0, NULL, NULL, NULL },
};

// In place of the River's call to pokemonAdd (src/river/6C05E0.c): the level's own Pokemon, then ours
void cubonePokemonAdd(WorldBlock* block, WorldBlock* blockB, PokemonDef* def) {
    ObjectSpawn spawn = { PokemonID_CUBONE, 0, { 0.0f, 0.0f, 0.0f }, { 0.0f, PI, 0.0f }, { 1.0f, 1.0f, 1.0f }, NULL };
    s32 i;

    if (cuboneRiverPokemon[0].id == 0) {
        for (i = 0; i < RIVER_POKEMON; i++) {
            cuboneRiverPokemon[i] = D_802E271C_6CA4FC[i];
        }
        cuboneRiverPokemon[RIVER_POKEMON] = sOurs[0];
        cuboneRiverPokemon[RIVER_POKEMON + 1] = sOurs[1];
        cuboneRiverPokemon[RIVER_POKEMON + 2] = sOurs[2];
        cuboneRiverPokemon[RIVER_POKEMON + 3] = sOurs[3];
    }
    addedVoices(PokemonID_CUBONE);
    addedMakeRoom();
    pokemonAdd(block, blockB, def);
    beedrillAdd(block, blockB, &cuboneRiverPokemon[RIVER_POKEMON + 1]);
    venonatAdd(block, blockB, &cuboneRiverPokemon[RIVER_POKEMON + 2]);
    if (block == NULL || block->index != RIVER_BLOCK) {
        return;
    }
    for (i = 0; i < NUM_CUBONES; i++) {
        spawn.behavior = i;
        spawn.translation.x = sWays[i].start.x - block->descriptor->worldPos.x;
        spawn.translation.z = sWays[i].start.z - block->descriptor->worldPos.z;
        pokemonAddOne(block, blockB, &spawn, &cuboneRiverPokemon[RIVER_POKEMON]);
    }
}
