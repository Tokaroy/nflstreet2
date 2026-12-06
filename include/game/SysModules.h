#ifndef GAME_SYSMODULES_H
#define GAME_SYSMODULES_H

#include "game/Module.h"

class SysPreLoad : public Module {
public:
    virtual int Init();
    virtual int Shutdown();
    virtual ModuleDependency *GetDependencies();
    virtual ModuleDependency *GetLinks();
    virtual const char *GetName();

    void LoadSystems();
};

MODULE_OBJECT(ARes)
MODULE_OBJECT(Cam)
MODULE_OBJECT(Context)
MODULE_OBJECT(Curve)
MODULE_OBJECT(Db)
MODULE_OBJECT(DbGame)
MODULE_OBJECT(DbgPrint)
MODULE_OBJECT(Event)
MODULE_OBJECT(Loading)
MODULE_OBJECT(Math)
MODULE_OBJECT(MemCard)
MODULE_OBJECT(Periph)
MODULE_OBJECT(Remap)
MODULE_OBJECT(Sort)
MODULE_OBJECT(SysPreLoad)
MODULE_OBJECT(Task)
MODULE_OBJECT(VRAM)
MODULE_OBJECT(FMSndgMusic)

#endif
