/*
  Replaces minifish's thread.c, from which thread setup is adapted. The page
  has one thread, so waking the search thread runs the search on the spot.

  Copyright (C) 2004-2008 Tord Romstad (Glaurung author)
  Copyright (C) 2008-2015 Marco Costalba, Joona Kiiski, Tord Romstad
  Copyright (C) 2015-2017 Marco Costalba, Joona Kiiski, Gary Linscott, Tord Romstad
  Licensed under the GNU General Public License, version 3 or later.
*/
#include "movegen.h"
#include "movepick.h"
#include "search.h"
#include "settings.h"
#include "thread.h"
#include "tt.h"

ThreadPool Threads;
MainThread mainThread;

void threads_init(void)
{
  Position *pos = calloc(sizeof(Position), 1);
  pos->counterMoves = calloc(sizeof(CounterMoveStat), 1);
  pos->mainHistory = calloc(sizeof(ButterflyHistory), 1);
  pos->captureHistory = calloc(sizeof(CapturePieceToHistory), 1);
  pos->correctionHistory = calloc(sizeof(CorrectionHistory), 1);
  pos->nonPawnCorrectionHistory = calloc(sizeof(NonPawnCorrectionHistory), 1);
  pos->rootMoves = calloc(sizeof(RootMoves), 1);
  pos->stack = calloc((MAX_PLY + 50) * sizeof(Stack), 1);
  pos->moveList = calloc(10000 * sizeof(ExtMove), 1);
  pos->counterMoveHistory = calloc(sizeof(CounterMoveHistoryStat), 1);
  for (int j = 0; j < 16; j++)
    for (int k = 0; k < 64; k++)
      (*pos->counterMoveHistory)[0][0][j][k] = CounterMovePruneThreshold - 1;

  Threads.pos = pos;
  Threads.numThreads = 1;
}

void threads_set_number(int num) { (void)num; search_init(); }
uint64_t threads_nodes_searched(void) { return Threads.pos->nodes; }

void thread_wake_up(Position *pos, int action)
{
  (void)pos;
  if (action == THREAD_TT_CLEAR) tt_clear_worker(0);
  else if (action == THREAD_SEARCH) mainthread_search();
}
void thread_wait_until_sleeping(Position *pos) { (void)pos; Threads.searching = false; }
void thread_wait(Position *pos, atomic_bool *condition) { (void)pos; (void)condition; }
