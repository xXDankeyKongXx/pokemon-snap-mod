#include "common.h"
#include "sys/render.h"
#include "app_level/app_level.h"
#include "raichu/raichu.h"
#include "abra/abra.h"
#include "added/voice.h"
#include "assets/raichu/frames.h"

// Near the end of the Tunnel a Pikachu follows the Diglett, one to the next as they are photographed, and after the third a
// Dugtrio comes up (src/tunnel/diglett, dugtrio, pikachu). From then on a Pester Ball that gets that Pikachu makes it evolve:
// it glows, and there is a Raichu in its place, which walks about there. The Dugtrio turn to it and watch.

#define PIKACHU_BEHAVIOR 6 // the one that follows the Diglett
#define PIKACHU_BLOCK 4    // where it is listed

#define HURT_TICKS 35  // Pikachu is that long about the ball
#define GLOW_TICKS 30  // then grows white
#define TURNS 9        // its shape and Raichu's in turn, quicker and quicker
#define FADE_TICKS 30

#define WALK_SPEED 0.55f // of the clip's: Stadium's Raichu hurries back to its place
#define WALK_PACE (RAICHU_WALK_ADVANCE * RAICHU_SCALE * 0.1f / RAICHU_FRAMES_WALK * WALK_SPEED) // units a tick
#define ROAM 4.0f        // metres, at once
#define NEAR_PLAYER 2.5f // it keeps out of the car's way by this much
#define FAR_PLAYER 9.0f  // further off it only comes nearer
#define TRACK 2.0f       // and off the track ahead: the car stops for what is on it
#define TRIES 40
#define STEP 0.4f        // the ground is felt out every so far
#define UNEVEN 0.5f

extern UnkEC64Arg3 raichu_model[];
extern AnimCmd* raichu_idle[];
extern AnimCmd* raichu_walk[];
extern AnimCmd* raichu_hurt[];
extern AnimCmd* raichu_faint[];

// The Tunnel's own
extern AnimationHeader D_802EEDBC_5EBE8C; // Pikachu, standing
extern AnimationHeader dugtrio_animation_look_around;
extern AnimationHeader dugtrio_animation_turn;
extern AnimationHeader dugtrio_animation_unburrow;
extern AnimationHeader dugtrio_animation_rise;
extern InteractionHandler dugtrio_tg_ReadyForPhoto[];
extern InteractionHandler dugtrio_tg_First[];
extern InteractionHandler dugtrio_tg_Second[];
extern InteractionHandler dugtrio_tg_Third[];
extern Gfx DListRMFogOpaSet[];
extern Gfx DListRMFogXluSet[];

f32 Pokemon_GetGroundAt(f32 x, f32 z);
void Pokemon_CalcDistanceToPlayer(GObj* obj);
void disableFog(GObj* obj);
void disableFogTransparent(GObj* obj);
void renderModelTypeIFogged(GObj* obj);

void raichuHide(GObj* obj);
void raichuEvolve(GObj* obj);
void raichuRest(GObj* obj);
void raichuWalk(GObj* obj);
void raichuStroll(GObj* obj);
void raichuFacePlayer(GObj* obj);
void raichuHurt(GObj* obj);
void raichuFaint(GObj* obj);
void raichuGoToApple(GObj* obj);
void raichuRunToApple(GObj* obj);
void raichuEat(GObj* obj);
void raichuDugtrio(GObj* obj);
void raichuPikachuGlows(GObj* obj);
void raichuDugtrioWatches(GObj* obj);
void raichuDugtrioTurns(GObj* obj);

typedef struct Place { // the level's own, in metres
    f32 x;
    f32 z;
} Place;

static s32 sGlow = 0; // of 255: how white they are drawn
static GObj* sRaichu = NULL;
static Place sTo = { 0.0f, 0.0f };

// What it must not walk into: x, z, how near (metres). The crates and machines are not in the level's ground
static f32 sInTheWay[][3] = {
    { 57.9f, 87.0f, 2.3f }, { 52.7f, 76.0f, 1.5f }, { 56.9f, 83.9f, 1.6f }, { 58.1f, 90.2f, 1.6f },
    { 56.1f, 91.4f, 1.6f }, { 53.3f, 94.9f, 1.6f }, { 53.6f, 89.8f, 1.6f }, { 51.4f, 94.6f, 1.6f },
};
#define NUM_IN_THE_WAY (sizeof(sInTheWay) / sizeof(sInTheWay[0]))

// The car's way past there
static Place sTrack[] = {
    { 49.8f, 78.8f }, { 51.5f, 80.6f }, { 53.4f, 81.8f }, { 54.0f, 83.8f }, { 53.7f, 85.8f }, { 52.9f, 88.0f }, { 51.8f, 90.2f },
    { 50.7f, 92.2f }, { 49.7f, 94.3f }, { 48.9f, 96.2f }, { 48.1f, 98.2f }, { 47.3f, 100.5f },
};
#define NUM_TRACK (sizeof(sTrack) / sizeof(sTrack[0]))

#define WEST 45.5f // other machines and Electabuzz beyond

// What it must not be behind, seen from the car: the machine and the first Dugtrio
#define MACHINE 0
#define DUGTRIO 2

static AnimationHeader sIdleAnim = { 0.8f, RAICHU_FRAMES_IDLE, raichu_idle, NULL, NULL };
static AnimationHeader sWalkAnim = { WALK_SPEED, RAICHU_FRAMES_WALK, raichu_walk, NULL, NULL };
static AnimationHeader sHurtAnim = { 1.2f, RAICHU_FRAMES_HURT, raichu_hurt, NULL, NULL };
static AnimationHeader sFaintAnim = { 1.0f, RAICHU_FRAMES_FAINT, raichu_faint, NULL, NULL };

static InteractionHandler sAbout[] = {
    { POKEMON_CMD_9, raichuFaint, 0.0f, NULL },
    { POKEMON_CMD_10, raichuHurt, 0.0f, NULL },
    { POKEMON_CMD_13, raichuHurt, 0.0f, NULL },
    { POKEMON_CMD_14, raichuGoToApple, 0.0f, NULL },
    { POKEMON_CMD_15, raichuGoToApple, 0.0f, NULL },
    { POKEMON_CMD_58, NULL, 0.0f, NULL },
};

static InteractionHandler sToApple[] = {
    { POKEMON_CMD_9, raichuFaint, 0.0f, NULL },
    { POKEMON_CMD_13, raichuHurt, 0.0f, NULL },
    { POKEMON_CMD_21, raichuRest, 0.0f, NULL },
    { POKEMON_CMD_22, raichuRest, 0.0f, NULL },
    { POKEMON_CMD_58, NULL, 0.0f, NULL },
};

// Put in place of what the others listen to, then sent to them
static InteractionHandler sPikachuGlows[] = {
    { POKEMON_CMD_29, raichuPikachuGlows, 0.0f, NULL },
    { POKEMON_CMD_58, NULL, 0.0f, NULL },
};
static InteractionHandler sDugtrioWatches[] = {
    { POKEMON_CMD_29, raichuDugtrioWatches, 0.0f, NULL },
    { POKEMON_CMD_58, NULL, 0.0f, NULL },
};

// Fog, but the same at every distance
static void glow(Gfx** gfx, Gfx* fog) {
    gSPDisplayList((*gfx)++, fog);
    gSPFogFactor((*gfx)++, 0, sGlow);
    gDPSetFogColor((*gfx)++, 255, 255, 255, 0);
}

static void raichuRender(GObj* obj) {
    if (sGlow > 0) {
        glow(&gMainGfxPos[0], DListRMFogOpaSet);
        renRenderModelTypeI(obj);
        disableFog(obj);
    } else {
        renderPokemonModelTypeIFogged(obj);
    }
}

static void pikachuRender(GObj* obj) {
    glow(&gMainGfxPos[0], DListRMFogOpaSet);
    glow(&gMainGfxPos[1], DListRMFogXluSet);
    renRenderModelTypeJ(obj);
    disableFog(obj);
    disableFogTransparent(obj);
}

static PokemonAnimationSetup sSetup = { &sIdleAnim, raichuHide, 0, { 0 }, NULL, NULL };

static PokemonInitData sData = {
    raichu_model, NULL, raichuRender, &sSetup,
    { RAICHU_SCALE, RAICHU_SCALE, RAICHU_SCALE }, { 0.0f, 70.0f * RAICHU_SCALE, 0.0f }, 13.0f, POKEMON_FLAG_4, 0, 0, 0,
};

static void say(GObj* obj, u8 pitch) {
    EnvSound_PlaySoundInt(obj, 1, RAICHU_CALL, pitch, 110);
}

static Vec3f* origin(void) {
    return &getCurrentWorldBlock()->descriptor->worldPos;
}

static f32 headingTo(GObj* obj, f32 x, f32 z) { // units
    PokemonTransform* transform = GET_TRANSFORM(obj->data.dobj);
    f32 yaw = atan2f(x - transform->pos.v.x, z - transform->pos.v.z);

    return yaw < 0.0f ? yaw + TAU : yaw;
}

static void pathDone(GObj* obj) {
    GET_POKEMON(obj)->pathProc = NULL;
    GET_POKEMON(obj)->processFlags |= POKEMON_PROCESS_FLAG_PATH_ENDED;
    omEndProcess(NULL);
}

static GObj* pikachu(void) {
    GObj* other;

    for (other = omGObjListHead[LINK_POKEMON]; other != NULL; other = other->next) {
        if (GET_POKEMON(other)->id == PokemonID_PIKACHU && GET_POKEMON(other)->behavior == PIKACHU_BEHAVIOR) {
            return other;
        }
    }
    return NULL;
}

static s32 dugtrioIsOut(void) {
    GObj* other;

    for (other = omGObjListHead[LINK_POKEMON]; other != NULL; other = other->next) {
        if (GET_POKEMON(other)->id == PokemonID_DUGTRIO && !(other->flags & GOBJ_FLAG_HIDDEN)) {
            return true;
        }
    }
    return false;
}

static void show(GObj* obj, s32 shown) {
    if (shown) {
        obj->flags = 0;
    } else {
        obj->flags |= GOBJ_FLAG_HIDDEN;
    }
}

POKEMON_FUNC(raichuHide)
    s32 dugtrio = false; // has been out
    GObj* other;

    HIDE_POKEMON();
    sGlow = 0;
    sRaichu = NULL;
    while (true) {
        dugtrio |= dugtrioIsOut();
        other = pikachu();
        if (dugtrio && other != NULL && pikachuPestered(other)) {
            break;
        }
        ohWait(1);
    }
    Pokemon_SetState(obj, raichuEvolve);
}

// Where Pikachu is, whichever block the car is in
static void standLike(GObj* obj, GObj* other) {
    PokemonTransform* from = GET_TRANSFORM(other->data.dobj);
    PokemonTransform* to = GET_TRANSFORM(obj->data.dobj);

    to->pos.v.x = from->pos.v.x;
    to->pos.v.y = from->pos.v.y;
    to->pos.v.z = from->pos.v.z;
    to->rot.v.y = from->rot.v.y;
}

POKEMON_FUNC(raichuEvolve)
    GObj* other;
    s32 i;
    s32 ticks;

    ohWait(HURT_TICKS);
    other = pikachu();
    if (other == NULL) {
        Pokemon_SetState(obj, raichuHide);
    }
    GET_POKEMON(other)->transitionGraph = sPikachuGlows;
    cmdSendCommand(other, POKEMON_CMD_29, obj);
    for (i = 1; i <= GLOW_TICKS; i++) {
        sGlow = 255 * i / GLOW_TICKS;
        ohWait(1);
    }
    Pokemon_SetAnimation(obj, &sIdleAnim);
    for (i = 0; i < TURNS; i++) {
        other = pikachu();
        if (other == NULL) {
            break;
        }
        standLike(obj, other);
        show(obj, (i & 1) == 0);
        show(other, i & 1);
        for (ticks = TURNS + 1 - i; ticks > 0; ticks--) {
            ohWait(1);
        }
    }
    other = pikachu();
    if (other != NULL) {
        show(other, false);
        GET_POKEMON(other)->tangible = false;
    }
    SHOW_POKEMON();
    sRaichu = obj;
    Pokemon_CalcDistanceToPlayer(obj); // not kept up while it is hidden: it would be out of earshot
    say(obj, PITCH_MOD_0);
    Pokemon_StartPathProc(obj, raichuFacePlayer);
    Pokemon_StartAuxProc(obj, raichuDugtrio);
    for (i = FADE_TICKS; i >= 0; i--) {
        sGlow = 255 * i / FADE_TICKS;
        ohWait(1);
    }
    Pokemon_SetState(obj, raichuRest);
}

// Pikachu's part of it: it stands still, and is hidden at the end
POKEMON_FUNC(raichuPikachuGlows)
    Pokemon_StartPathProc(obj, NULL);
    Pokemon_SetAnimation(obj, &D_802EEDBC_5EBE8C);
    obj->fnRender = pikachuRender;
    pokemon->transitionGraph = NULL;
    Pokemon_WaitForFlag(obj, 0);
    Pokemon_SetState(obj, NULL);
}

POKEMON_FUNC(raichuFacePlayer)
    while (!Pokemon_Turn(model, headingTo(obj, GET_TRANSFORM(gPlayerDObj)->pos.v.x, GET_TRANSFORM(gPlayerDObj)->pos.v.z), 0.12f)) {
        ohWait(1);
    }
    pathDone(obj);
}

static void watch(GObj* other, GObj* obj) {
    GET_POKEMON(other)->transitionGraph = sDugtrioWatches;
    cmdSendCommand(other, POKEMON_CMD_29, obj);
}

// Every Dugtrio that is up turns to Raichu. With none up or on its way, the nearest that waits comes up
POKEMON_FUNC(raichuDugtrio)
    GObj* other;
    GObj* nearest;
    Pokemon* it;
    s32 watching = false;
    s32 coming;

    while (true) {
        nearest = NULL;
        coming = false;
        for (other = omGObjListHead[LINK_POKEMON]; other != NULL; other = other->next) {
            it = GET_POKEMON(other);
            if (it->id != PokemonID_DUGTRIO || it->stateProc == NULL) {
                continue;
            }
            if (it->transitionGraph == dugtrio_tg_ReadyForPhoto) {
                coming = true;
                if (it->animHeader != &dugtrio_animation_rise) { // it gets that far first
                    watch(other, obj);
                    watching = true;
                }
            } else if (it->transitionGraph == dugtrio_tg_First || it->transitionGraph == dugtrio_tg_Second ||
                       it->transitionGraph == dugtrio_tg_Third) {
                if (nearest == NULL || Pokemon_GetDistance(obj, other) < Pokemon_GetDistance(obj, nearest)) {
                    nearest = other;
                }
            } else {
                coming = true;
            }
        }
        if (!watching && !coming && nearest != NULL) {
            watch(nearest, obj);
            watching = true;
        }
        ohWait(1);
    }
}

// A Dugtrio's, from now on
POKEMON_FUNC(raichuDugtrioWatches)
    if (obj->flags & GOBJ_FLAG_HIDDEN) {
        SHOW_POKEMON();
        Pokemon_SetAnimation(obj, &dugtrio_animation_unburrow);
        Pokemon_WaitForFlag(obj, POKEMON_PROCESS_FLAG_ANIMATION_ENDED);
        Pokemon_SetAnimation(obj, &dugtrio_animation_rise);
        Pokemon_WaitForFlag(obj, POKEMON_PROCESS_FLAG_ANIMATION_ENDED);
    }
    pokemon->flags &= ~POKEMON_FLAG_8;
    pokemon->collisionRadius = pokemon->miscVars[0].field0;
    Pokemon_StartPathProc(obj, raichuDugtrioTurns);
    while (true) {
        Pokemon_ForceAnimation(obj, &dugtrio_animation_look_around);
        Pokemon_WaitForFlag(obj, POKEMON_PROCESS_FLAG_ANIMATION_ENDED);
    }
}

POKEMON_FUNC(raichuDugtrioTurns)
    while (true) {
        if (sRaichu != NULL) {
            Pokemon_Turn(model, headingTo(obj, GET_TRANSFORM(sRaichu->data.dobj)->pos.v.x, GET_TRANSFORM(sRaichu->data.dobj)->pos.v.z), 0.07f);
        }
        ohWait(1);
    }
}

static f32 groundAt(f32 x, f32 z) {
    return Pokemon_GetGroundAt((x - origin()->x) * 100.0f, (z - origin()->z) * 100.0f) / 100.0f;
}

static s32 clear(f32 x, f32 z) {
    s32 i;
    f32 carX = GET_TRANSFORM(gPlayerDObj)->pos.v.x / 100.0f + origin()->x;
    f32 carZ = GET_TRANSFORM(gPlayerDObj)->pos.v.z / 100.0f + origin()->z;

    if (x < WEST || SQ(x - carX) + SQ(z - carZ) < SQ(NEAR_PLAYER)) {
        return false;
    }
    for (i = 0; i < NUM_TRACK; i++) {
        if (sTrack[i].z > carZ - 1.0f && SQ(x - sTrack[i].x) + SQ(z - sTrack[i].z) < SQ(TRACK)) {
            return false;
        }
    }
    for (i = 0; i < NUM_IN_THE_WAY; i++) {
        if (SQ(x - sInTheWay[i][0]) + SQ(z - sInTheWay[i][1]) < SQ(sInTheWay[i][2])) {
            return false;
        }
    }
    return true;
}

// Level ground all the way, and nothing on it. It may start beside something: only what comes nearer counts
static s32 canWalk(Place* from, Place* to) {
    f32 dx = to->x - from->x;
    f32 dz = to->z - from->z;
    s32 steps = sqrtf(SQ(dx) + SQ(dz)) / STEP + 1.0f;
    f32 last = groundAt(from->x, from->z);
    f32 height;
    s32 out = clear(from->x, from->z);
    s32 i;

    for (i = 1; i <= steps; i++) {
        f32 x = from->x + dx * i / steps;
        f32 z = from->z + dz * i / steps;

        height = groundAt(x, z);
        if (ABS(height - last) > UNEVEN * STEP || (!clear(x, z) && (out || i == steps))) {
            return false;
        }
        out |= clear(x, z);
        last = height;
    }
    return true;
}

static s32 hides(f32* it, f32 wide, Place* from, Place* to) {
    f32 dx = to->x - from->x;
    f32 dz = to->z - from->z;
    f32 along = ((it[0] - from->x) * dx + (it[1] - from->z) * dz) / (SQ(dx) + SQ(dz));

    return along > 0.0f && along < 1.0f && SQ(from->x + dx * along - it[0]) + SQ(from->z + dz * along - it[1]) < SQ(wide);
}

// In sight of the car, and not further off than it may be
static s32 goodPlace(Place* from, Place* to) {
    Place car;
    f32 distance;

    car.x = GET_TRANSFORM(gPlayerDObj)->pos.v.x / 100.0f + origin()->x;
    car.z = GET_TRANSFORM(gPlayerDObj)->pos.v.z / 100.0f + origin()->z;
    distance = SQ(to->x - car.x) + SQ(to->z - car.z);
    return !hides(sInTheWay[MACHINE], 2.0f, &car, to) && !hides(sInTheWay[DUGTRIO], 1.0f, &car, to) &&
           (distance < SQ(FAR_PLAYER) || distance < SQ(from->x - car.x) + SQ(from->z - car.z));
}

POKEMON_FUNC(raichuWalk)
    Place from;
    f32 angle;
    f32 far;
    s32 i;

    from.x = position->v.x / 100.0f + origin()->x;
    from.z = position->v.z / 100.0f + origin()->z;
    for (i = 0; i < TRIES; i++) {
        angle = randRange(360) * PI / 180.0f;
        far = ROAM * randRange(100) / 100.0f;
        sTo.x = from.x + sinf(angle) * far;
        sTo.z = from.z + cosf(angle) * far;
        if (SQ(sTo.x - from.x) + SQ(sTo.z - from.z) > SQ(1.5f) && goodPlace(&from, &sTo) && canWalk(&from, &sTo)) {
            break;
        }
    }
    if (i == TRIES) {
        Pokemon_SetState(obj, raichuRest);
    }
    Pokemon_SetAnimation(obj, &sWalkAnim);
    Pokemon_StartPathProc(obj, raichuStroll);
    pokemon->transitionGraph = sAbout;
    Pokemon_WaitForFlag(obj, POKEMON_PROCESS_FLAG_PATH_ENDED);
    Pokemon_SetState(obj, raichuRest);
}

POKEMON_FUNC(raichuStroll)
    f32 x;
    f32 z;
    f32 left;

    while (true) {
        x = (sTo.x - origin()->x) * 100.0f;
        z = (sTo.z - origin()->z) * 100.0f;
        left = sqrtf(SQ(x - position->v.x) + SQ(z - position->v.z));
        if (left <= WALK_PACE) {
            break;
        }
        if (Pokemon_Turn(model, headingTo(obj, x, z), 0.15f)) {
            position->v.x += (x - position->v.x) * WALK_PACE / left;
            position->v.z += (z - position->v.z) * WALK_PACE / left;
            position->v.y = Pokemon_GetGroundAt(position->v.x, position->v.z);
        }
        ohWait(1);
    }
    pathDone(obj);
}

POKEMON_FUNC(raichuRest)
    Pokemon_StartPathProc(obj, raichuFacePlayer);
    Pokemon_ForceAnimation(obj, &sIdleAnim);
    if (randRange(3) == 0) {
        say(obj, PITCH_MOD_0);
    }
    pokemon->poseID = 0;
    pokemon->transitionGraph = sAbout;
    Pokemon_WaitForFlag(obj, POKEMON_PROCESS_FLAG_ANIMATION_ENDED);
    Pokemon_SetState(obj, raichuWalk);
}

static void struck(GObj* obj, AnimationHeader* anim, u8 pitch, s32 down) {
    Pokemon_StartPathProc(obj, NULL);
    Pokemon_ForceAnimation(obj, anim);
    say(obj, pitch);
    GET_POKEMON(obj)->transitionGraph = NULL;
    Pokemon_WaitForFlag(obj, POKEMON_PROCESS_FLAG_ANIMATION_ENDED);
    ohWait(down);
    Pokemon_SetState(obj, raichuRest);
}

void raichuHurt(GObj* obj) {
    struck(obj, &sHurtAnim, PITCH_MOD_0, 1);
}

void raichuFaint(GObj* obj) {
    struck(obj, &sFaintAnim, PITCH_MOD_1, 60);
}

POKEMON_FUNC(raichuGoToApple)
    Pokemon_SetAnimation(obj, &sWalkAnim);
    Pokemon_StartPathProc(obj, raichuRunToApple);
    pokemon->transitionGraph = sToApple;
    Pokemon_WaitForFlag(obj, POKEMON_PROCESS_FLAG_PATH_ENDED);
    Pokemon_SetState(obj, pokemon->processFlags & POKEMON_PROCESS_TARGET_REACHED ? raichuEat : raichuRest);
}

POKEMON_FUNC(raichuRunToApple)
    pokemon->hSpeed = WALK_PACE / 0.033f;
    Pokemon_RunToTarget(obj, 80.0f, 0.15f, MOVEMENT_FLAG_UPDATE_TARGET_POS | MOVEMENT_FLAG_ON_GROUND);
    pathDone(obj);
}

POKEMON_FUNC(raichuEat)
    Pokemon_StartPathProc(obj, NULL);
    pokemon->transitionGraph = NULL;
    pokemon->poseID = 11; // "Oh! It's enjoying the food."
    Pokemon_ForceAnimation(obj, &sIdleAnim);
    Pokemon_WaitForFlag(obj, POKEMON_PROCESS_FLAG_ANIMATION_ENDED);
    Pokemon_EatApple(obj);
    Pokemon_SetState(obj, raichuRest);
}

GObj* raichuInit(s32 objID, u16 id, WorldBlock* block, WorldBlock* blockB, ObjectSpawn* spawn) {
    return Pokemon_SpawnOnGround(objID, id, block, blockB, spawn, &sData);
}

// With the Tunnel's others (abraPokemonAdd)
void raichuAdd(WorldBlock* block, WorldBlock* blockB, PokemonDef* def) {
    ObjectSpawn spawn = { PokemonID_RAICHU, 0, { 13.6f, 0.0f, -45.1f }, { 0.0f, 0.0f, 0.0f }, { 1.0f, 1.0f, 1.0f }, NULL }; // Pikachu's

    addedVoices(PokemonID_RAICHU);
    if (block != NULL && block->index == PIKACHU_BLOCK) {
        pokemonAddOne(block, blockB, &spawn, def);
    }
}
