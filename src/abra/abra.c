#include "common.h"
#include "app_level/app_level.h"
#include "abra/abra.h"
#include "raichu/raichu.h"
#include "added/voice.h"
#include "added/photos.h"
#include "assets/abra/frames.h"

// An Abra is nowhere to be seen until a Pester Ball gets the Pikachu that called Zapdos. Then it teleports in beside it, looks
// it over from every side, seated in the air, and stays there, hovering about. Struck, it teleports somewhere else.

#define NEAR_BALL 200.0f    // a ball bursts within 150 units of what it reaches
#define ARRIVE_AFTER 15     // ticks: Pikachu lies there for 200
#define BESIDE 150.0f       // from Pikachu while it looks
#define LOOK_HEIGHT 22.0f   // above Pikachu's ground, units
#define BLINK 10            // ticks a teleport takes, each way
#define LOOKS 3             // the sides it looks from: the car is soon gone
#define BOB 7.0f
#define BOB_SPEED 0.09f     // radians a tick
#define ROOM_FOR_CAR 260.0f // it keeps out of the player's way by this much
#define STEP 40.0f          // the ground is felt out every so far
#define UNEVEN 70.0f        // ground higher than Pikachu's by this is a wall

extern UnkEC64Arg3 abra_model[];
extern AnimCmd* abra_idle[];
extern AnimCmd* abra_look[];
extern AnimCmd* abra_hurt[];
extern AnimCmd* abra_faint[];
extern PokemonDef tunnel_PokemonDefs[];
extern AnimationHeader D_802EEE20_5EBEF0; // Pikachu hurt

f32 Pokemon_GetGroundAt(f32 x, f32 z);

void abraHide(GObj* obj);
void abraArrive(GObj* obj);
void abraLookOver(GObj* obj);
void abraHover(GObj* obj);
void abraFlinch(GObj* obj);
void abraFaint(GObj* obj);
void abraFloat(GObj* obj);

static AnimationHeader sIdleAnim = { 0.6f, ABRA_FRAMES_IDLE, abra_idle, NULL, NULL };
static AnimationHeader sLookAnim = { 1.2f, ABRA_FRAMES_LOOK, abra_look, NULL, NULL };
static AnimationHeader sHurtAnim = { 1.2f, ABRA_FRAMES_HURT, abra_hurt, NULL, NULL };
static AnimationHeader sFaintAnim = { 0.8f, ABRA_FRAMES_FAINT, abra_faint, NULL, NULL };

// Where it goes, in the level's own units: a transform's count from the block the car is in, and change with it
static Vec3f sPikachu = { 0, 0, 0 };
static Vec3f sAt = { 0, 0, 0 }; // y: its height above the ground
static Vec3f sTo = { 0, 0, 0 };
static f32 sGround = 0.0f; // under it, smoothed
static f32 sSpeed = 0.0f;  // units a tick
static f32 sBob = 0.0f;
static s32 sFacesPikachu = false; // else the way it goes, then the player

static InteractionHandler sAbout[] = {
    { POKEMON_CMD_9, abraFaint, 0.0f, NULL },
    { POKEMON_CMD_10, abraFlinch, 0.0f, NULL },
    { POKEMON_CMD_13, abraFlinch, 0.0f, NULL },
    { POKEMON_CMD_58, NULL, 0.0f, NULL },
};

static PokemonAnimationSetup sSetup = { &sIdleAnim, abraHide, 0, { 0 }, NULL, NULL };

static PokemonInitData sData = {
    abra_model, NULL, renderPokemonModelTypeIFogged, &sSetup,
    { ABRA_SCALE, ABRA_SCALE, ABRA_SCALE }, { 0.0f, 58.0f * ABRA_SCALE, 0.0f }, 13.0f, POKEMON_FLAG_4, 0, 0, 0,
};

void Pokemon_CalcDistanceToPlayer(GObj* obj);

static void say(GObj* obj, u8 pitch) {
    EnvSound_PlaySoundInt(obj, 1, ABRA_CALL, pitch, 20); // 1: a new clip stops a sound of 0
}

static Vec3f* origin(void) {
    return &getCurrentWorldBlock()->descriptor->worldPos;
}

static f32 groundAt(f32 x, f32 z) {
    return Pokemon_GetGroundAt(x - origin()->x * 100.0f, z - origin()->z * 100.0f);
}

static f32 heading(f32 dx, f32 dz) {
    f32 yaw = atan2f(dx, dz);

    return yaw < 0.0f ? yaw + TAU : yaw;
}

static void player(Vec3f* at) {
    Mtx3Float* pos = &GET_TRANSFORM(gPlayerDObj)->pos;

    at->x = pos->v.x + origin()->x * 100.0f;
    at->z = pos->v.z + origin()->z * 100.0f;
}

// The Pikachu of the egg, and where it is; NULL once it has gone
static GObj* pikachu(void) {
    GObj* other;

    for (other = omGObjListHead[LINK_POKEMON]; other != NULL; other = other->next) {
        if (GET_POKEMON(other)->id == PokemonID_PIKACHU && GET_POKEMON(other)->behavior == 5) {
            sPikachu.x = GET_TRANSFORM(other->data.dobj)->pos.v.x + origin()->x * 100.0f;
            sPikachu.z = GET_TRANSFORM(other->data.dobj)->pos.v.z + origin()->z * 100.0f;
            return other;
        }
    }
    return NULL;
}

// A Pikachu is hurt, and it was a Pester Ball: a hit names no sender, but the burst ball is there for two seconds yet
s32 pikachuPestered(GObj* other) {
    GObj* item;

    if (GET_POKEMON(other)->animHeader != &D_802EEE20_5EBEF0) {
        return false;
    }
    for (item = omGObjListHead[LINK_ITEM]; item != NULL; item = item->next) {
        if (GET_ITEM(item) != NULL && GET_ITEM(item)->itemID == ITEM_ID_PESTER_BALL &&
            Vec3fDistance(&item->data.dobj->position.v, &GET_TRANSFORM(other->data.dobj)->pos.v) < NEAR_BALL) {
            return true;
        }
    }
    return false;
}

// Zapdos has come: Pikachu keeps the flag from then on
static s32 pesteredAfterZapdos(void) {
    GObj* other = pikachu();

    return other != NULL && (GET_POKEMON(other)->processFlags & POKEMON_PROCESS_FLAG_2000) && pikachuPestered(other);
}

// Nothing but level ground from one place to the other, and the car not there
static s32 roomTo(f32 x, f32 z, f32 fromX, f32 fromZ) {
    f32 level = groundAt(sPikachu.x, sPikachu.z);
    f32 dx = x - fromX;
    f32 dz = z - fromZ;
    s32 steps = sqrtf(SQ(dx) + SQ(dz)) / STEP + 1.0f;
    f32 height;
    Vec3f car;
    s32 i;

    player(&car);
    if (SQ(x - car.x) + SQ(z - car.z) < SQ(ROOM_FOR_CAR)) {
        return false;
    }
    for (i = 1; i <= steps; i++) {
        height = groundAt(fromX + dx * i / steps, fromZ + dz * i / steps) - level;
        if (ABS(height) > UNEVEN) {
            return false;
        }
    }
    return true;
}

// A place round Pikachu, angle from where the player sees it. FALSE: no room there
static s32 around(f32 angle, f32 distance, Vec3f* at) {
    Vec3f car;

    player(&car);
    angle += atan2f(car.x - sPikachu.x, car.z - sPikachu.z);
    at->x = sPikachu.x + sinf(angle) * distance;
    at->z = sPikachu.z + cosf(angle) * distance;
    return roomTo(at->x, at->z, sPikachu.x, sPikachu.z);
}

// Somewhere about Pikachu, by chance; where it is already if there is no room
static void somewhere(Vec3f* at) {
    s32 i;

    for (i = 0; i < 12; i++) {
        if (around(randRange(360) * PI / 180.0f, 170.0f + randRange(200), at) && roomTo(at->x, at->z, sAt.x, sAt.z)) {
            at->y = 50.0f + randRange(70);
            return;
        }
    }
    *at = sAt;
}

static void place(GObj* obj) {
    PokemonTransform* transform = GET_TRANSFORM(obj->data.dobj);

    transform->pos.v.x = sAt.x - origin()->x * 100.0f;
    transform->pos.v.z = sAt.z - origin()->z * 100.0f;
    transform->pos.v.y = sGround + sAt.y + sinf(sBob) * BOB;
}

// All its moving about: towards sTo, slower as it gets there, over whatever the ground does
POKEMON_FUNC(abraFloat)
    Vec3f car;
    f32 dx;
    f32 dz;
    f32 left;
    f32 pace;
    f32 yaw;

    while (true) {
        pikachu();
        dx = sTo.x - sAt.x;
        dz = sTo.z - sAt.z;
        left = sqrtf(SQ(dx) + SQ(dz));
        pace = MIN(left * 0.08f, sSpeed);
        if (left > 1.0f) {
            sAt.x += dx * pace / left;
            sAt.z += dz * pace / left;
        }
        sAt.y += (sTo.y - sAt.y) * 0.06f;
        sGround += (groundAt(sAt.x, sAt.z) - sGround) * 0.15f;
        sBob += BOB_SPEED;
        if (sBob > TAU) {
            sBob -= TAU;
        }
        place(obj);
        if (sFacesPikachu) {
            yaw = heading(sPikachu.x - sAt.x, sPikachu.z - sAt.z);
        } else if (left > 40.0f) {
            yaw = heading(dx, dz);
        } else {
            player(&car);
            yaw = heading(car.x - sAt.x, car.z - sAt.z);
        }
        Pokemon_Turn(model, yaw, 0.09f);
        if (left < 15.0f) {
            pokemon->processFlags |= POKEMON_PROCESS_FLAG_PATH_ENDED;
        }
        ohWait(1);
    }
}

static void goTo(GObj* obj, Vec3f* at, f32 speed, s32 facesPikachu) {
    sTo = *at;
    sSpeed = speed;
    sFacesPikachu = facesPikachu;
    Pokemon_StartPathProc(obj, abraFloat); // clears the flag of the last one
}

// Drawn out thin and flickering, then gone; or there again
static void blink(GObj* obj, s32 in) {
    PokemonTransform* transform = GET_TRANSFORM(obj->data.dobj);
    Pokemon* pokemon = GET_POKEMON(obj);
    f32 t;
    s32 i;

    pokemon->transitionGraph = NULL;
    for (i = 1; i <= BLINK; i++) {
        t = (f32) i / BLINK;
        t = in ? t : 1.0f - t;
        transform->scale.v.x = transform->scale.v.z = ABRA_SCALE * 0.1f * (0.05f + 0.95f * t);
        transform->scale.v.y = ABRA_SCALE * 0.1f * (1.0f + 1.2f * (1.0f - t));
        if (i & 1) {
            obj->flags = 0;
        } else {
            obj->flags |= GOBJ_FLAG_HIDDEN;
        }
        ohWait(1);
    }
    transform->scale.v.x = transform->scale.v.y = transform->scale.v.z = ABRA_SCALE * 0.1f;
    if (in) {
        SHOW_POKEMON();
    } else {
        HIDE_POKEMON();
    }
}

// There at once, facing Pikachu
static void appear(GObj* obj, Vec3f* at) {
    Pokemon_StartPathProc(obj, NULL);
    sAt = sTo = *at;
    sGround = groundAt(sAt.x, sAt.z);
    place(obj);
    GET_TRANSFORM(obj->data.dobj)->rot.v.y = heading(sPikachu.x - sAt.x, sPikachu.z - sAt.z);
    Pokemon_ForceAnimation(obj, &sIdleAnim);
    Pokemon_CalcDistanceToPlayer(obj); // not kept up while it is hidden: it would be out of earshot
    say(obj, PITCH_MOD_0);
    blink(obj, true);
}

POKEMON_FUNC(abraHide)
    HIDE_POKEMON();
    while (!pesteredAfterZapdos()) {
        ohWait(1);
    }
    ohWait(ARRIVE_AFTER);
    Pokemon_SetState(obj, abraArrive);
}

static f32 sSides[] = { 75.0f, -75.0f, 110.0f, -110.0f, 40.0f, -40.0f, 150.0f, -150.0f }; // degrees, best first

// Beside Pikachu as the player sees it
POKEMON_FUNC(abraArrive)
    Vec3f at;
    s32 i;

    pikachu();
    for (i = 0; i < 8; i++) {
        if (around(sSides[i] * PI / 180.0f, BESIDE, &at)) {
            break;
        }
    }
    at.y = LOOK_HEIGHT;
    pokemon->miscVars[0].field1 = i < 8 && sSides[i] < 0.0f ? -1 : 1; // the side it came to
    appear(obj, &at);
    Pokemon_SetState(obj, abraLookOver);
}

// Round behind Pikachu to its other side, looking at it from each
POKEMON_FUNC(abraLookOver)
    Vec3f at;
    s32 i;

    for (i = 0; i < LOOKS; i++) {
        if (i > 0) {
            if (!around(pokemon->miscVars[0].field1 * (75.0f + 105.0f * i) * PI / 180.0f, BESIDE, &at)) {
                continue;
            }
            at.y = LOOK_HEIGHT + (i == 1 ? 45.0f : 0.0f);
            Pokemon_SetAnimation(obj, &sIdleAnim);
            goTo(obj, &at, 11.0f, true);
            pokemon->transitionGraph = sAbout;
            Pokemon_WaitForFlag(obj, POKEMON_PROCESS_FLAG_PATH_ENDED);
        } else {
            goTo(obj, &sAt, 0.0f, true);
        }
        Pokemon_ForceAnimation(obj, &sLookAnim);
        pokemon->transitionGraph = sAbout;
        Pokemon_WaitForFlag(obj, POKEMON_PROCESS_FLAG_ANIMATION_ENDED);
    }
    say(obj, PITCH_MOD_1);
    Pokemon_SetState(obj, abraHover);
}

POKEMON_FUNC(abraHover)
    Vec3f at;

    somewhere(&at);
    Pokemon_SetAnimation(obj, &sIdleAnim);
    goTo(obj, &at, 5.0f, false);
    pokemon->transitionGraph = sAbout;
    Pokemon_WaitForFlag(obj, POKEMON_PROCESS_FLAG_PATH_ENDED);
    if (randRange(3) == 0) {
        say(obj, PITCH_MOD_0);
    }
    Pokemon_ForceAnimation(obj, &sIdleAnim); // stays there for one more
    pokemon->transitionGraph = sAbout;
    Pokemon_WaitForFlag(obj, POKEMON_PROCESS_FLAG_ANIMATION_ENDED);
    Pokemon_SetState(obj, abraHover);
}

static void elsewhere(GObj* obj) {
    Vec3f at;

    blink(obj, false);
    ohWait(15);
    pikachu();
    somewhere(&at);
    appear(obj, &at);
    Pokemon_SetState(obj, abraHover);
}

static void struck(GObj* obj, AnimationHeader* anim, u8 pitch, s32 down) {
    Pokemon_StartPathProc(obj, NULL);
    Pokemon_ForceAnimation(obj, anim);
    say(obj, pitch);
    GET_POKEMON(obj)->transitionGraph = NULL;
    if (down > 0) { // to the ground, by the time it falls over
        while (!(GET_POKEMON(obj)->processFlags & POKEMON_PROCESS_FLAG_ANIMATION_ENDED)) {
            sAt.y *= 0.95f;
            sBob *= 0.95f;
            place(obj);
            ohWait(1);
        }
    }
    Pokemon_WaitForFlag(obj, POKEMON_PROCESS_FLAG_ANIMATION_ENDED);
    ohWait(1 + down);
    elsewhere(obj);
}

void abraFlinch(GObj* obj) {
    struck(obj, &sHurtAnim, PITCH_MOD_1, 0);
}

void abraFaint(GObj* obj) {
    struck(obj, &sFaintAnim, PITCH_MOD_1, 60);
}

static GObj* abraInit(s32 objID, u16 id, WorldBlock* block, WorldBlock* blockB, ObjectSpawn* spawn) {
    return Pokemon_SpawnOnGround(objID, id, block, blockB, spawn, &sData);
}

// The Tunnel's own table (21 species) with ours after it
#define TUNNEL_POKEMON 21
#define TUNNEL_BLOCK 2 // Pikachu's

PokemonDef abraTunnelPokemon[TUNNEL_POKEMON + 3] = { { 0, NULL, NULL, NULL } };

static PokemonDef sOurs[] = {
    { PokemonID_ABRA, abraInit, pokemonChangeBlock, pokemonRemoveOne },
    { PokemonID_RAICHU, raichuInit, pokemonChangeBlock, pokemonRemoveOne },
    { 0, NULL, NULL, NULL },
};

// In place of the Tunnel's call to pokemonAdd (src/tunnel/main.c): the level's own Pokemon, then ours
void abraPokemonAdd(WorldBlock* block, WorldBlock* blockB, PokemonDef* def) {
    ObjectSpawn spawn = { PokemonID_ABRA, 0, { -6.7f, 0.0f, -6.8f }, { 0.0f, 0.0f, 0.0f }, { 1.0f, 1.0f, 1.0f }, NULL };
    s32 i;

    if (abraTunnelPokemon[0].id == 0) {
        for (i = 0; i < TUNNEL_POKEMON; i++) {
            abraTunnelPokemon[i] = tunnel_PokemonDefs[i];
        }
        abraTunnelPokemon[TUNNEL_POKEMON] = sOurs[0];
        abraTunnelPokemon[TUNNEL_POKEMON + 1] = sOurs[1];
        abraTunnelPokemon[TUNNEL_POKEMON + 2] = sOurs[2];
    }
    addedVoices(PokemonID_ABRA);
    addedMakeRoom();
    pokemonAdd(block, blockB, def);
    raichuAdd(block, blockB, &abraTunnelPokemon[TUNNEL_POKEMON + 1]);
    if (block != NULL && block->index == TUNNEL_BLOCK) {
        pokemonAddOne(block, blockB, &spawn, &abraTunnelPokemon[TUNNEL_POKEMON]);
    }
}
