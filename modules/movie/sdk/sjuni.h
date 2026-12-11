/* CRI's general joints, Sofdec's list joints: the movie module links its own
 * copy, sj_uni.c. the declarations are Sofdec 2000's sj.h's */
#ifndef MOVIE_SDK_SJUNI_H
#define MOVIE_SDK_SJUNI_H
#include <sg_xpt.h>
#include <sj.h>

/* a general joint's modes. in either, GetChunk takes the front chunk whole
 * where it holds nbyte bytes or fewer.
 *
 * with SJUNI_MODE_SEPA, a line keeps each chunk as it was put. where the
 * front chunk holds more than nbyte bytes, GetChunk takes nothing.
 *
 * with SJUNI_MODE_JOIN, GetChunk takes the first nbyte bytes of a front
 * chunk that holds more. PutChunk adds no chunk for a *ck that starts at the
 * end of the line's last chunk. it merges *ck into that chunk, which grows by
 * ck->len bytes. UngetChunk adds no chunk for a *ck that ends at the front
 * chunk's start. it merges *ck into the front chunk, which then starts at
 * ck->data and grows by ck->len bytes */
#define SJUNI_MODE_SEPA 0
#define SJUNI_MODE_JOIN 1

/* pairs of SJUNI_Init and SJUNI_Finish nest. the outermost SJUNI_Init
 * marks every general joint unused, and so does its SJUNI_Finish */
void SJUNI_Init(void);
void SJUNI_Finish(void);
/* a general joint of the given mode, or null when every general joint is in
 * use. each of its four lines starts empty, and holds the chunks put on it.
 *
 * work is the joint's storage, wksize bytes on a 4-byte boundary. each
 * chunk on a line takes 16 bytes of it. where no 16 bytes are left,
 * PutChunk and UngetChunk report an error and drop the chunk. a *ck that
 * SJUNI_MODE_JOIN merges into a chunk takes no bytes. wksize must be 16 or
 * more. the joint writes into the first 16 bytes of work whatever wksize
 * is */
SJ SJUNI_Create(Sint32 mode, char *work, Sint32 wksize);
/* how many chunks line id of sj, a general joint, holds. id must be 0 to
 * 3 */
Sint32 SJUNI_GetNumChunk(SJ sj, Sint32 id);
/* how many more chunks the lines of sj, a general joint, have storage for */
Sint32 SJUNI_GetNumChainPool(SJ sj);

#endif
