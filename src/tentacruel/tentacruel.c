#include "common.h"
#include "app_level/app_level.h"
#include "tentacruel/tentacruel.h"
#include "added/voice.h"
#include "assets/tentacruel/frames.h"

// A whirlpool turns in the pool beside the Beach's gate. Three Pester Balls into it, and a Tentacruel bursts out.
// The pool is in sight for five seconds only, and a ball takes one and a half to come back to hand: so the pull of the
// whirlpool holds the car a while for the next ball, and then while Tentacruel shows itself.

#define POOL_BLOCK 7
#define POOL_X 124.0f // metres, the level's own (tools/mod/test_tentacruel_place.py)
#define POOL_Z 26.0f
#define BALLS 3
#define REACH 320.0f  // units from its middle that are still in it
#define ITEM_FLAG_COUNTED 0x80 // ours, free in Item.flags: a ball bounces, and comes here each time
#define HOLD_BALL 180 // ticks the car waits for another ball
#define HOLD_SHOW 330 // and from the third on
#define GATE_ID PokemonID_GATE

#define BELOW 260.0f  // units its middle is under the water before, ...
#define PEAK 420.0f   // over it as it bursts out, ...
#define FLOAT 235.0f  // and then: its tentacles trail in the water
#define HEARD 120 // metres: it is loudest at none, and has the music to drown
#define RISE_TICKS 16
#define SETTLE_TICKS 26

extern UnkEC64Arg3 tentacruel_model[];
extern AnimCmd* tentacruel_idle[];
extern AnimCmd* tentacruel_spread[];
extern AnimCmd* tentacruel_hurt[];
extern AnimCmd* tentacruel_faint[];
extern UnkEC64Arg3 whirlpool_model[];
extern AnimCmd* whirlpool_spin[];

extern s32 IsCartStopped;

void Pokemon_CalcDistanceToPlayer(GObj* obj);
void animSetModelAnimationSpeed(GObj* obj, f32 speed);
void ohPauseObjectProcesses(GObj* obj);
void ohResumeObjectProcesses(GObj* obj);
void func_beach_802C416C(GObj* obj, GroundResult* groundResult);

void whirlpoolStart(GObj* obj);
void tentacruelHide(GObj* obj);
void tentacruelBurst(GObj* obj);
void tentacruelFloat(GObj* obj);
void tentacruelSpread(GObj* obj);
void tentacruelBob(GObj* obj);
void tentacruelHurt(GObj* obj);
void tentacruelFaint(GObj* obj);

static GObj* sWhirlpool = NULL;
static s32 sBalls = 0;
static s32 sHold = 0;    // ticks the car still waits

// The pool's height. It changes with the block the car is in, as every position does
#define WATER (GET_TRANSFORM(sWhirlpool->data.dobj)->pos.v.y)

static AnimationHeader sSpinAnim = { 1.0f, WHIRLPOOL_FRAMES_SPIN, whirlpool_spin, NULL, NULL };
static AnimationHeader sIdleAnim = { 0.7f, TENTACRUEL_FRAMES_IDLE, tentacruel_idle, NULL, NULL };
static AnimationHeader sSpreadAnim = { 0.8f, TENTACRUEL_FRAMES_SPREAD, tentacruel_spread, NULL, NULL };
static AnimationHeader sHurtAnim = { 1.2f, TENTACRUEL_FRAMES_HURT, tentacruel_hurt, NULL, NULL };
static AnimationHeader sFaintAnim = { 1.0f, TENTACRUEL_FRAMES_FAINT, tentacruel_faint, NULL, NULL };

static InteractionHandler sAbout[] = {
    { POKEMON_CMD_9, tentacruelFaint, 0.0f, NULL },
    { POKEMON_CMD_10, tentacruelHurt, 0.0f, NULL },
    { POKEMON_CMD_13, tentacruelHurt, 0.0f, NULL },
    { POKEMON_CMD_58, NULL, 0.0f, NULL },
};

static PokemonAnimationSetup sWhirlpoolSetup = { &sSpinAnim, whirlpoolStart, 0, { 0 }, NULL, NULL };
static PokemonAnimationSetup sSetup = { &sIdleAnim, tentacruelHide, 0, { 0 }, NULL, NULL };

static PokemonInitData sWhirlpoolData = {
    whirlpool_model, NULL, renderPokemonModelTypeIFogged, &sWhirlpoolSetup,
    { 1.0f, 1.0f, 1.0f }, { 0.0f, 0.0f, 0.0f }, 0.0f, 0, 0, 0, 0,
};
static PokemonInitData sData = {
    tentacruel_model, NULL, renderPokemonModelTypeIFogged, &sSetup,
    { TENTACRUEL_SCALE, TENTACRUEL_SCALE, TENTACRUEL_SCALE }, { 0.0f, 0.0f, 0.0f }, 34.0f, POKEMON_FLAG_4, 0, 0, 0,
};

static void say(GObj* obj, u8 pitch) {
    EnvSound_PlaySoundInt(obj, 1, TENTACRUEL_CALL, pitch, HEARD);
}

static void splash(GObj* obj, f32 x, f32 z) {
    PokemonTransform* transform = GET_TRANSFORM(obj->data.dobj);
    Vec3f at;

    at.x = transform->pos.v.x + x;
    at.y = WATER;
    at.z = transform->pos.v.z + z;
    func_8035E174_4FE584(obj, &at);
}

// The gate opens by the clock and then ends the ride, wherever the car is: it waits too
static void holdCar(s32 hold) {
    GObj* other;

    IsCartStopped = hold;
    for (other = omGObjListHead[LINK_POKEMON]; other != NULL; other = other->next) {
        if (GET_POKEMON(other)->id == GATE_ID) {
            if (hold) {
                ohPauseObjectProcesses(other);
            } else {
                ohResumeObjectProcesses(other);
            }
        }
    }
}

// Whatever a ball or an apple comes down on (src/beach/55C110.c). Into the whirlpool with it, before the level's own fish
void whirlpoolItem(GObj* item, GroundResult* ground) {
    DObj* ball = item->data.dobj;
    PokemonTransform* pool;
    Vec3f at;
    f32 dx;
    f32 dz;

    if (sWhirlpool != NULL && GET_ITEM(item)->itemID == ITEM_ID_PESTER_BALL && !(GET_ITEM(item)->flags & ITEM_FLAG_COUNTED)) {
        pool = GET_TRANSFORM(sWhirlpool->data.dobj);
        dx = ball->position.v.x - pool->pos.v.x;
        dz = ball->position.v.z - pool->pos.v.z;
        if (SQ(dx) + SQ(dz) < SQ(REACH)) {
            at.x = ball->position.v.x;
            at.y = ground->height;
            at.z = ball->position.v.z;
            func_8035E174_4FE584(sWhirlpool, &at);
            GET_ITEM(item)->flags |= ITEM_FLAG_COUNTED;
            if (sBalls < BALLS) {
                sBalls++;
                sHold = sBalls < BALLS ? HOLD_BALL : HOLD_SHOW;
                animSetModelAnimationSpeed(sWhirlpool, 1.0f + sBalls);
            }
            return;
        }
    }
    func_beach_802C416C(item, ground);
}

// It stays as it is, out of a ball's way, and minds the car
POKEMON_FUNC(whirlpoolStart)
    s32 held = false;

    sBalls = 0;
    sHold = 0;
    pokemon->tangible = false;
    pokemon->transitionGraph = NULL;
    Pokemon_SetAnimation(obj, &sSpinAnim);
    while (true) {
        if (sHold > 0) {
            sHold--;
        }
        if ((sHold > 0) != held) {
            held = !held;
            holdCar(held);
        }
        ohWait(1);
    }
}

POKEMON_FUNC(tentacruelHide)
    HIDE_POKEMON();
    pokemon->transitionGraph = NULL;
    while (sBalls < BALLS) {
        ohWait(1);
    }
    Pokemon_SetState(obj, tentacruelBurst);
}

static void facePlayer(GObj* obj, f32 speed) {
    PokemonTransform* transform = GET_TRANSFORM(obj->data.dobj);
    PokemonTransform* car = GET_TRANSFORM(gPlayerDObj);
    f32 yaw = atan2f(car->pos.v.x - transform->pos.v.x, car->pos.v.z - transform->pos.v.z);

    Pokemon_Turn(obj->data.dobj, yaw < 0.0f ? yaw + TAU : yaw, speed);
}

// Up through the whirlpool, high, and down to where it floats. Nothing reaches it until then: it may be the third ball of many
POKEMON_FUNC(tentacruelBurst)
    s32 i;
    f32 t;

    facePlayer(obj, 7.0f);
    for (i = 0; i < 20; i++) { // the water boils
        if (i % 7 == 0) {
            splash(obj, 130.0f * sinf(i * 1.9f), 130.0f * cosf(i * 1.9f));
        }
        ohWait(1);
    }
    cmdSendCommand(gObjPlayer, PLAYER_CMD_SHAKE_CAMERA, obj);
    Pokemon_CalcDistanceToPlayer(obj); // not kept up while it is hidden: it would be out of earshot
    position->v.y = WATER - BELOW;
    obj->flags = 0;
    for (i = 0; i < 5; i++) {
        splash(obj, 170.0f * sinf(i * TAU / 5.0f), 170.0f * cosf(i * TAU / 5.0f));
    }
    EnvSound_PlaySound(obj, 1, SOUND_ID_26);
    Pokemon_ForceAnimation(obj, &sSpreadAnim);
    for (i = 1; i <= RISE_TICKS; i++) {
        t = 1.0f - (f32) i / RISE_TICKS;
        position->v.y = WATER + PEAK - (PEAK + BELOW) * t * t;
        facePlayer(obj, 0.2f);
        ohWait(1);
    }
    say(obj, PITCH_MOD_0);
    for (i = 1; i <= SETTLE_TICKS; i++) {
        t = 0.5f - 0.5f * cosf(i * PI / SETTLE_TICKS);
        position->v.y = WATER + PEAK + (FLOAT - PEAK) * t;
        facePlayer(obj, 0.2f);
        ohWait(1);
    }
    splash(obj, 0.0f, 0.0f);
    pokemon->tangible = true;
    Pokemon_StartPathProc(obj, tentacruelBob);
    Pokemon_WaitForFlag(obj, POKEMON_PROCESS_FLAG_ANIMATION_ENDED);
    Pokemon_SetState(obj, tentacruelFloat);
}

POKEMON_FUNC(tentacruelBob)
    s32 i;

    for (i = 0;; i++) {
        position->v.y = WATER + FLOAT + 14.0f * sinf(i * TAU / 70.0f);
        facePlayer(obj, 0.05f);
        ohWait(1);
    }
}

POKEMON_FUNC(tentacruelFloat)
    Pokemon_ForceAnimation(obj, &sIdleAnim);
    pokemon->transitionGraph = sAbout;
    Pokemon_WaitForFlag(obj, POKEMON_PROCESS_FLAG_ANIMATION_ENDED);
    Pokemon_SetState(obj, tentacruelSpread);
}

POKEMON_FUNC(tentacruelSpread)
    Pokemon_ForceAnimation(obj, &sSpreadAnim);
    say(obj, PITCH_MOD_1);
    pokemon->transitionGraph = sAbout;
    Pokemon_WaitForFlag(obj, POKEMON_PROCESS_FLAG_ANIMATION_ENDED);
    Pokemon_SetState(obj, tentacruelFloat);
}

static void struck(GObj* obj, AnimationHeader* anim, u8 pitch, s32 down) {
    GET_POKEMON(obj)->transitionGraph = NULL;
    Pokemon_ForceAnimation(obj, anim);
    say(obj, pitch);
    Pokemon_WaitForFlag(obj, POKEMON_PROCESS_FLAG_ANIMATION_ENDED);
    ohWait(down);
    Pokemon_SetState(obj, tentacruelFloat);
}

void tentacruelHurt(GObj* obj) {
    struck(obj, &sHurtAnim, PITCH_MOD_0, 1);
}

void tentacruelFaint(GObj* obj) {
    struck(obj, &sFaintAnim, PITCH_MOD_1, 40);
}

GObj* whirlpoolInit(s32 objID, u16 id, WorldBlock* block, WorldBlock* blockB, ObjectSpawn* spawn) {
    return sWhirlpool = Pokemon_SpawnOnGround(objID, id, block, blockB, spawn, &sWhirlpoolData);
}

void whirlpoolRemove(GObj* obj) {
    if (obj == sWhirlpool) {
        sWhirlpool = NULL;
    }
    pokemonRemoveOne(obj);
}

GObj* tentacruelInit(s32 objID, u16 id, WorldBlock* block, WorldBlock* blockB, ObjectSpawn* spawn) {
    return Pokemon_SpawnOnGround(objID, id, block, blockB, spawn, &sData);
}

// In place of the Beach's omSetupScene (src/beach/55C110.c). Its list for what is seen through holds six splashes at
// most, and then runs over: the game stops. So it is made larger
void beachSetupScene(SceneSetup* setup) {
    setup->gtlSetup.dlBufferSize1 = 0x2000;
    omSetupScene(setup);
}

// With the Beach's others (krabbyPokemonAdd). def: Tentacruel's row, its whirlpool's after it
void tentacruelAdd(WorldBlock* block, WorldBlock* blockB, PokemonDef* def) {
    ObjectSpawn spawn = { PokemonID_TENTACRUEL, 0, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 1.0f, 1.0f, 1.0f }, NULL };

    addedVoices(PokemonID_TENTACRUEL);
    if (block != NULL && block->index == 0) { // a new ride
        sWhirlpool = NULL;
        IsCartStopped = false;
    }
    if (block == NULL || block->index != POOL_BLOCK) {
        return;
    }
    spawn.translation.x = POOL_X - block->descriptor->worldPos.x;
    spawn.translation.z = POOL_Z - block->descriptor->worldPos.z;
    pokemonAddOne(block, blockB, &spawn, def);
    spawn.id = WHIRLPOOL_ID;
    pokemonAddOne(block, blockB, &spawn, def + 1);
}
