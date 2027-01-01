// Pidgeotto in photos: how it is drawn again, and what each pose is worth (added/photos.h)
#include "pidgeotto/pidgeotto.h"
#include "photo_check/photo_check.h"

#define COUNT(clips) (sizeof(clips) / sizeof((clips)[0]))

void renderModelTypeIFogged(GObj* obj);

extern UnkEC64Arg3 pidgeotto_model[];
extern AnimCmd* pidgeotto_fly[];
extern AnimCmd* pidgeotto_gust[];
extern AnimCmd* pidgeotto_hurt[];
extern AnimCmd* pidgeotto_faint[];

// The numbers are Oak's own poses (score_PoseBonuses, PhotoComments); 0: scored by which way it faces
static PhotoClip sClips[] = {
    { 0.0f, pidgeotto_fly, NULL },
    { 2.0f, pidgeotto_gust, NULL },   // "Oh! This is a fighting pose."
    { 65.0f, pidgeotto_hurt, NULL },  // "It stumbled."
    { 30.0f, pidgeotto_faint, NULL }, // "Oh dear, it fainted."
};

PhotoClips pidgeottoPhotoRows[] = { { PokemonID_PIDGEOTTO, sClips, COUNT(sClips) } };
PhotoModel pidgeottoModelRows[] = { { PokemonID_PIDGEOTTO, PIDGEOTTO_SCALE, pidgeotto_model, NULL, renderModelTypeIFogged } };

// Pictured in the middle of its gust: a special picture
#define GUST_BONUS 1000 // the Pidgey's own is 500; doubled by good framing, as every special

void pidgeottoScore(struct ScoreData* score) {
    if (score->pokemonInFocus == PokemonID_PIDGEOTTO && score->specialID == SPECIAL_PIDGEOTTO) { // the game's table gives 0 for it
        score->specialBonus = GUST_BONUS;
        score->totalScore += score->isWellFramed ? 2 * GUST_BONUS : GUST_BONUS;
    }
}
