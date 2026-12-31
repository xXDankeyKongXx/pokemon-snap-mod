// Cubone in photos: how it is drawn again, and what each pose is worth (added/photos.h)
#include "cubone/cubone.h"
#include "photo_check/photo_check.h"

#define COUNT(clips) (sizeof(clips) / sizeof((clips)[0]))

void renderModelTypeIFogged(GObj* obj);

extern UnkEC64Arg3 cubone_model[];
extern AnimCmd* cubone_idle[];
extern AnimCmd* cubone_juggle[];
extern AnimCmd* cubone_hurt[];
extern AnimCmd* cubone_faint[];
extern AnimCmd* cubone_walk[];
extern AnimCmd* cubone_run[];

// The numbers are Oak's own poses (score_PoseBonuses, PhotoComments); 0: scored by which way it faces
static PhotoClip sClips[] = {
    { 0.0f, cubone_idle, NULL },
    { 83.0f, cubone_juggle, NULL }, // "Oh! It sure is jolly!"
    { 65.0f, cubone_hurt, NULL },   // "It stumbled."
    { 30.0f, cubone_faint, NULL },  // "Oh dear, it fainted."
    { 0.0f, cubone_walk, NULL },
    { 0.0f, cubone_run, NULL },
};

PhotoClips cubonePhotoRows[] = { { PokemonID_CUBONE, sClips, COUNT(sClips) } };
PhotoModel cuboneModelRows[] = { { PokemonID_CUBONE, CUBONE_SCALE, cubone_model, NULL, renderModelTypeIFogged } };

// A Cubone juggling its bone while Vileplume dances, both to be seen: a special picture, whichever of them Oak takes for its
// subject. If that is a Cubone, it is the one that has to juggle.
#define DANCE_BONUS 1000 // Surfing Pikachu's; doubled by good framing, as every special
#define SEEN 12          // of the score's 64x48 pixels: what it asks of a subject

extern PhotoData* score_CurrentPhoto;
extern s32 photo_PokemonIndexes[12];
extern u16 score_PokemonCount;
extern s32 score_PixelCountUnobstructed[12];

void cuboneScore(struct ScoreData* score) {
    s32 juggling = false;
    s32 dancing = false;
    PokemonPhotoData* one;
    s32 i;

    if (score->pokemonInFocus != PokemonID_CUBONE && score->pokemonInFocus != PokemonID_VILEPLUME) {
        return;
    }
    for (i = 0; i < score_PokemonCount; i++) {
        if (score_PixelCountUnobstructed[i] < SEEN) {
            continue;
        }
        one = &score_CurrentPhoto->pokemons[photo_PokemonIndexes[i]];
        if (one->pokemonID == PokemonID_CUBONE && one->specialID == SPECIAL_CUBONE) { // only while it dances (cubone.c)
            juggling = true;
        } else if (one->pokemonID == PokemonID_VILEPLUME) {
            dancing = true;
        }
    }
    if (score->pokemonInFocus == PokemonID_CUBONE) {
        juggling = score->specialID == SPECIAL_CUBONE;
    }
    score->specialID = 0; // neither has another; the game's own table gives 0 for ours
    score->specialBonus = 0;
    if (juggling && dancing) {
        score->specialID = SPECIAL_CUBONE;
        score->specialBonus = DANCE_BONUS;
        score->totalScore += score->isWellFramed ? 2 * DANCE_BONUS : DANCE_BONUS;
    }
}
