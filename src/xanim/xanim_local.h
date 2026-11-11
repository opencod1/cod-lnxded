#ifndef __XANIM_LOCAL_H__
#define __XANIM_LOCAL_H__

extern int xanim_poolUsedCount;
extern int xanim_poolHighWaterCount;

/* xanim.cpp */
extern unsigned short xanim_endNotifyStringHandle;
extern int xanim_evalPoolWeightSelector;
extern unsigned char xanim_evalLeafOutputMode;
extern int xanim_currentTree;
extern int xanim_numDeferredNotifies;
extern float xanim_currentTime;

/* script/scr_memorytree.cpp (scr_local.h): the script string arena base */
extern int GetRefString_var;

#endif /* __XANIM_LOCAL_H__ */
