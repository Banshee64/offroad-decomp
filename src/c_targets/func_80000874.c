/* kmc-flags: -g */
/* Move a racer one place up when it has passed the racer ahead of it. */
#include "offroad_racer.h"
extern Racer *gRacersByPlace[];
void RacerCheckOvertake(Racer *racer)
{
    u32 index=racer->place;
    Racer *previous;
    if(!index)goto done;
    previous=gRacersByPlace[index-1];
    if(!previous)goto done;
    if(racer->progress<=previous->progress)goto done;
    if(racer->flags&previous->flags&8)goto done;
    racer->place=index-1;
    previous->place=index;
    gRacersByPlace[racer->place]=racer;
    gRacersByPlace[previous->place]=previous;
done:
}
