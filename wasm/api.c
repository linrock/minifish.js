// What minifish.js can ask of the engine. Licensed under the GPL, version 3 or later.
#include "bitboard.h"
#include "evaluate.h"
#include "movegen.h"
#include "nnue.h"
#include "position.h"
#include "search.h"
#include "settings.h"
#include "thread.h"
#include "tt.h"
#include "uci.h"

#define EXPORT(name) __attribute__((export_name(#name))) name

const unsigned char gEmbeddedNNUEData[] = {
#embed EvalFile
};
const unsigned int gEmbeddedNNUESize = sizeof gEmbeddedNNUEData;

// From misc.c, the rest of which is about files.
// xorshift64star, written and dedicated to the public domain by Sebastiano Vigna.
void prng_init(PRNG *rng, uint64_t seed) { rng->s = seed; }
uint64_t prng_rand(PRNG *rng)
{
  uint64_t s = rng->s;
  s ^= s >> 12;
  s ^= s << 25;
  s ^= s >> 27;
  rng->s = s;
  return s * 2685821657736338717LL;
}
void *allocate_memory(size_t size, alloc_t *alloc) { alloc->size = size; return alloc->ptr = malloc(size); }
void free_memory(alloc_t *alloc) { (void)alloc; }

static _Alignas(16) char stack[1 << 20];
static char text[4096];      // commands in
static Position root;

// Called first, to set the stack pointer.
char *EXPORT(stack_top)(void) { return stack + sizeof stack; }
char *EXPORT(text_buffer)(void) { return text; }

void EXPORT(init)(void)
{
  bitboards_init();
  zob_init();
  threads_init();
  delayedSettings.ttSize = 1;
  delayedSettings.numThreads = 1;
  root.stack = malloc(201 * sizeof(Stack));
  root.moveList = malloc(1000 * sizeof(ExtMove));
  root.st = root.stack + 100;
  root.st[-1].endMoves = root.moveList;
  nnue_init();
  process_delayed_settings();
  search_clear();
}

// Forgets everything learned in earlier searches.
void EXPORT(new_game)(void) { search_clear(); }

// text: "fen <fen> moves <uci> <uci> ...". Computes both accumulators in full.
void EXPORT(set_position)(void)
{
  position(&root, text);
  nnue_accumulator_refresh(&root.st->accumulator, &root, WHITE);
  nnue_accumulator_refresh(&root.st->accumulator, &root, BLACK);
}

// Searches the current position until any limit is reached; 0 means no limit.
// Prints UCI info lines, then the best move.
void EXPORT(search)(int depth, int movetime, int nodes)
{
  Limits = (struct LimitsType){ 0 };
  Limits.startTime = now();
  Limits.depth = depth;
  Limits.movetime = movetime;
  Limits.nodes = nodes;
  start_thinking(&root, false);
  Threads.searching = false;
}
