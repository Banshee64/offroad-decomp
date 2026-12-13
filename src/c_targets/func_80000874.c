/* kmc-flags: -g */
/* Move a racer one place up when it has passed the racer ahead of it. */
#include "offroad_racer.h"
extern Racer *gRacersByPlace[];
void RacerCheckOvertake(Racer *r)
{
    u32 index=r->place;
    Racer *previous;
    if(!index)goto done;
    previous=gRacersByPlace[index-1];
    if(!previous)goto done;
    if(r->progress<=previous->progress)goto done;
    if(r->flags&previous->flags&8)goto done;
    r->place=index-1;
    previous->place=index;
    gRacersByPlace[r->place]=r;
    gRacersByPlace[previous->place]=previous;
done:
}
