#include "common.h"
#include "app_level/app_level.h"
#include "pidgeotto/pidgeotto.h"
#include "added/voice.h"
#include "assets/pidgeotto/frames.h"

// Near the end of the Beach two Pidgey fly at a Meowth and blow it over, unless both are knocked out first: then it dances
// for joy (src/beach/560620.c, 55DCD0.c). Here their bigger sister sees to that. As soon as the car has the dancing Meowth in
// sight, a Pidgeotto comes down from over the cliff and uses the same Gust on it.

#define MEOWTH_BLOCK 7
#define MEOWTH_BEHAVIOR 4     // the one in that block
#define MEOWTH_X 114.27f      // metres, the level's own, as all places here
#define MEOWTH_Z 43.2f
#define COME_WITHIN 7.5f      // metres from the car to the Meowth: round the bend, which hides it until then
#define DANCE_TICKS 10        // it is left that long to its joy

#define FROM_X 121.0f         // over the cliff behind the Meowth
#define FROM_Y 14.0f
#define FROM_Z 53.0f
#define HOVER_X 115.6f        // and then in front of it
#define HOVER_Y 6.9f
#define HOVER_Z 45.2f
#define COME_TICKS 42

#define GUSTS 2
#define GUST_SPEED 1.3f
#define GUST_FROM 20          // ticks into the clip: its wings are spread, ...
#define GUST_BLOWS 52         // they beat forward, ...
#define GUST_TO 88            // and the wind is over

extern UnkEC64Arg3 pidgeotto_model[];
extern AnimCmd* pidgeotto_fly[];
extern AnimCmd* pidgeotto_gust[];
extern AnimCmd* pidgeotto_hurt[];
extern AnimCmd* pidgeotto_faint[];

extern InteractionHandler D_beach_802CC934[]; // the dancing Meowth's

void Pokemon_CalcDistanceToPlayer(GObj* obj);
f32 Pokemon_GetGroundAt(f32 x, f32 z);
void func_beach_802C7050(GObj* obj); // a Meowth in a gust: the wind about it, and it is knocked down
void func_beach_802CBDD8(GObj* obj); // the wind alone

void pidgeottoHide(GObj* obj);
void pidgeottoWait(GObj* obj);
void pidgeottoCome(GObj* obj);
void pidgeottoHover(GObj* obj);
void pidgeottoGust(GObj* obj);
void pidgeottoStay(GObj* obj);
void pidgeottoHurt(GObj* obj);
void pidgeottoFaint(GObj* obj);

static s32 sGusts = 0;

static AnimationHeader sFlyAnim = { 1.0f, PIDGEOTTO_FRAMES_FLY, pidgeotto_fly, NULL, NULL };
static AnimationHeader sComeAnim = { 1.8f, PIDGEOTTO_FRAMES_FLY, pidgeotto_fly, NULL, NULL };
static AnimationHeader sGustAnim = { GUST_SPEED, PIDGEOTTO_FRAMES_GUST, pidgeotto_gust, NULL, NULL };
static AnimationHeader sHurtAnim = { 1.5f, PIDGEOTTO_FRAMES_HURT, pidgeotto_hurt, NULL, NULL };
static AnimationHeader sFaintAnim = { 1.4f, PIDGEOTTO_FRAMES_FAINT, pidgeotto_faint, NULL, NULL };

static InteractionHandler sHidden[] = {
    { POKEMON_CMD_36, pidgeottoWait, 0.0f, NULL }, // the second Pidgey is out: what the Meowth dances to
    { POKEMON_CMD_58, NULL, 0.0f, NULL },
};
static InteractionHandler sAbout[] = {
    { POKEMON_CMD_9, pidgeottoFaint, 0.0f, NULL },
    { POKEMON_CMD_10, pidgeottoHurt, 0.0f, NULL },
    { POKEMON_CMD_13, pidgeottoHurt, 0.0f, NULL },
    { POKEMON_CMD_58, NULL, 0.0f, NULL },
};
static InteractionHandler sBlown[] = {
    { POKEMON_CMD_29, func_beach_802C7050, 0.0f, NULL },
    { POKEMON_CMD_58, NULL, 0.0f, NULL },
};

static PokemonAnimationSetup sSetup = { &sFlyAnim, pidgeottoHide, 0, { 0 }, NULL, NULL };

static PokemonInitData sData = {
    pidgeotto_model, NULL, renderPokemonModelTypeIFogged, &sSetup,
    { PIDGEOTTO_SCALE, PIDGEOTTO_SCALE, PIDGEOTTO_SCALE }, { 0.0f, 170.0f * PIDGEOTTO_SCALE, 0.0f }, 33.0f, POKEMON_FLAG_4, 0, 0, 0,
};

static void say(GObj* obj, u8 pitch) {
    EnvSound_PlaySoundInt(obj, 1, PIDGEOTTO_CALL, pitch, 120);
}

static Vec3f* origin(void) {
    return &getCurrentWorldBlock()->descriptor->worldPos;
}

// Positions count from the block the car is in, and change with it: so a place is worked out anew each time
static void put(GObj* obj, f32 x, f32 y, f32 z) {
    PokemonTransform* transform = GET_TRANSFORM(obj->data.dobj);

    transform->pos.v.x = (x - origin()->x) * 100.0f;
    transform->pos.v.y = (y - origin()->y) * 100.0f;
    transform->pos.v.z = (z - origin()->z) * 100.0f;
}

static f32 heading(f32 dx, f32 dz) {
    f32 yaw = atan2f(dx, dz);

    return yaw < 0.0f ? yaw + TAU : yaw;
}

static f32 carFromMeowth(void) {
    PokemonTransform* car = GET_TRANSFORM(gPlayerDObj);
    f32 dx = car->pos.v.x / 100.0f + origin()->x - MEOWTH_X;
    f32 dz = car->pos.v.z / 100.0f + origin()->z - MEOWTH_Z;

    return sqrtf(SQ(dx) + SQ(dz));
}

static GObj* meowth(void) {
    GObj* other;

    for (other = omGObjListHead[LINK_POKEMON]; other != NULL; other = other->next) {
        if (GET_POKEMON(other)->id == PokemonID_MEOWTH && GET_POKEMON(other)->behavior == MEOWTH_BEHAVIOR) {
            return other;
        }
    }
    return NULL;
}

static void blow(GObj* obj) {
    GObj* other = meowth();

    if (other == NULL) {
        return;
    }
    if (GET_POKEMON(other)->transitionGraph == D_beach_802CC934) {
        GET_POKEMON(other)->transitionGraph = sBlown;
        cmdSendCommand(other, POKEMON_CMD_29, obj);
    } else {
        func_beach_802CBDD8(other); // it is down already
    }
}

POKEMON_FUNC(pidgeottoHide)
    HIDE_POKEMON();
    sGusts = 0;
    pokemon->transitionGraph = sHidden;
    Pokemon_WaitForFlag(obj, 0);
    Pokemon_SetState(obj, NULL);
}

POKEMON_FUNC(pidgeottoWait)
    while (carFromMeowth() > COME_WITHIN) {
        ohWait(1);
    }
    ohWait(DANCE_TICKS);
    Pokemon_SetState(obj, pidgeottoCome);
}

// Down in a curve: steep at first, level at the end
POKEMON_FUNC(pidgeottoCome)
    s32 i;
    f32 t;
    f32 s;

    pokemon->transitionGraph = NULL;
    put(obj, FROM_X, FROM_Y, FROM_Z);
    rotation->v.y = heading(HOVER_X - FROM_X, HOVER_Z - FROM_Z);
    Pokemon_CalcDistanceToPlayer(obj); // not kept up while it is hidden: it would be out of earshot
    SHOW_POKEMON();
    say(obj, PITCH_MOD_0);
    Pokemon_ForceAnimation(obj, &sComeAnim);
    pokemon->transitionGraph = sAbout;
    for (i = 1; i <= COME_TICKS; i++) {
        t = (f32) i / COME_TICKS;
        s = sinf(t * PI / 2.0f);
        put(obj, FROM_X + (HOVER_X - FROM_X) * t, FROM_Y + (HOVER_Y - FROM_Y) * s, FROM_Z + (HOVER_Z - FROM_Z) * t);
        ohWait(1);
    }
    Pokemon_SetState(obj, pidgeottoGust);
}

POKEMON_FUNC(pidgeottoFaceMeowth)
    while (true) {
        Pokemon_Turn(model, heading(MEOWTH_X - HOVER_X, MEOWTH_Z - HOVER_Z), 0.15f);
        ohWait(1);
    }
}

POKEMON_FUNC(pidgeottoFacePlayer)
    while (true) {
        Pokemon_Turn(model, heading(GET_TRANSFORM(gPlayerDObj)->pos.v.x - position->v.x, GET_TRANSFORM(gPlayerDObj)->pos.v.z - position->v.z), 0.08f);
        ohWait(1);
    }
}

POKEMON_FUNC(pidgeottoGustTicks)
    s32 i;

    for (i = 0; i < GUST_TO; i++) {
        if (i == GUST_FROM) {
            pokemon->specialPoseID = SPECIAL_PIDGEOTTO; // for a photo (pidgeottoScore)
        } else if (i == GUST_BLOWS) {
            sGusts++;
            blow(obj);
        }
        Pokemon_Turn(model, heading(MEOWTH_X - HOVER_X, MEOWTH_Z - HOVER_Z), 0.3f);
        ohWait(1);
    }
    pokemon->specialPoseID = 0;
    pokemon->pathProc = NULL;
    pokemon->processFlags |= POKEMON_PROCESS_FLAG_PATH_ENDED;
    omEndProcess(NULL);
}

POKEMON_FUNC(pidgeottoGust)
    Pokemon_StartPathProc(obj, pidgeottoGustTicks);
    Pokemon_ForceAnimation(obj, &sGustAnim);
    say(obj, PITCH_MOD_1);
    pokemon->transitionGraph = sAbout;
    Pokemon_WaitForFlag(obj, POKEMON_PROCESS_FLAG_ANIMATION_ENDED);
    Pokemon_SetState(obj, pidgeottoHover);
}

// Beats its wings on the spot. With a gust left, just once
POKEMON_FUNC(pidgeottoHover)
    Pokemon_ForceAnimation(obj, sGusts < GUSTS ? &sComeAnim : &sFlyAnim);
    Pokemon_StartPathProc(obj, sGusts < GUSTS ? pidgeottoFaceMeowth : pidgeottoFacePlayer);
    pokemon->transitionGraph = sAbout;
    Pokemon_WaitForFlag(obj, POKEMON_PROCESS_FLAG_ANIMATION_ENDED);
    Pokemon_SetState(obj, sGusts < GUSTS ? pidgeottoGust : pidgeottoHover);
}

// Struck, it goes on from where it hovers. It may have been on its way there
static void struck(GObj* obj, AnimationHeader* anim, u8 pitch, s32 falls) {
    PokemonTransform* transform = GET_TRANSFORM(obj->data.dobj);
    Pokemon* pokemon = GET_POKEMON(obj);
    f32 x = transform->pos.v.x / 100.0f + origin()->x;
    f32 y = transform->pos.v.y / 100.0f + origin()->y;
    f32 z = transform->pos.v.z / 100.0f + origin()->z;
    f32 low = y;
    f32 t;
    s32 i;

    pokemon->transitionGraph = NULL;
    pokemon->specialPoseID = 0;
    Pokemon_StartPathProc(obj, NULL);
    Pokemon_ForceAnimation(obj, anim);
    say(obj, pitch);
    if (falls) {
        low = Pokemon_GetGroundAt(transform->pos.v.x, transform->pos.v.z) / 100.0f + origin()->y;
    }
    for (i = 0; !(pokemon->processFlags & POKEMON_PROCESS_FLAG_ANIMATION_ENDED); i++) {
        t = MIN(i / 40.0f, 1.0f);
        put(obj, x, y + (low - y) * t * t, z);
        ohWait(1);
    }
    if (falls) {
        ohWait(45);
    }
    Pokemon_ForceAnimation(obj, &sComeAnim);
    for (i = 1; i <= 30; i++) {
        t = 0.5f - 0.5f * cosf(i * PI / 30.0f);
        put(obj, x + (HOVER_X - x) * t, low + (HOVER_Y - low) * t, z + (HOVER_Z - z) * t);
        ohWait(1);
    }
    Pokemon_SetState(obj, pidgeottoHover);
}

void pidgeottoHurt(GObj* obj) {
    struck(obj, &sHurtAnim, PITCH_MOD_0, false);
}

void pidgeottoFaint(GObj* obj) {
    struck(obj, &sFaintAnim, PITCH_MOD_1, true);
}

GObj* pidgeottoInit(s32 objID, u16 id, WorldBlock* block, WorldBlock* blockB, ObjectSpawn* spawn) {
    return Pokemon_SpawnOnGround(objID, id, block, blockB, spawn, &sData);
}

// With the Beach's others (krabbyPokemonAdd)
void pidgeottoAdd(WorldBlock* block, WorldBlock* blockB, PokemonDef* def) {
    ObjectSpawn spawn = { PokemonID_PIDGEOTTO, 0, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 1.0f, 1.0f, 1.0f }, NULL };

    addedVoices(PokemonID_PIDGEOTTO);
    if (block == NULL || block->index != MEOWTH_BLOCK) {
        return;
    }
    spawn.translation.x = HOVER_X - block->descriptor->worldPos.x;
    spawn.translation.z = HOVER_Z - block->descriptor->worldPos.z;
    pokemonAddOne(block, blockB, &spawn, def);
}
