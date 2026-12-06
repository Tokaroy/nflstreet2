#ifndef GAME_MODULE_H
#define GAME_MODULE_H

/* Abstract base: its constructor registers the object in a global table. */
class FlowModuleC {
public:
    FlowModuleC();
    virtual ~FlowModuleC();
    virtual void GSPreModuleStart(void *pArg) = 0;
    virtual void GSPostModuleStart(void *pArg) = 0;
    virtual void GSPreModuleStop(void *pArg) = 0;
    virtual void GSPostModuleStop(void *pArg) = 0;
    virtual int Init() = 0;
    virtual int Shutdown() = 0;
    virtual struct ModuleDependency *GetDependencies() = 0;
    virtual struct ModuleDependency *GetLinks() = 0;
    virtual const char *GetName() = 0;

    int IsStarted();
    struct ModuleDependency *GetDependencyList();
    const char *GetModuleName();
    static void LockModuleList(unsigned char bLock);
    static void CheckDependencyLists();
    static void CheckAntiDependencyLists();

    static unsigned char s_bLockModuleList;
    static unsigned int s_uNumModules;
    static FlowModuleC *s_aModuleList[500];

    int mUnknown0;
    int mUnknown4;
    unsigned char mUnknown8;
};

class Module : public FlowModuleC {
public:
    virtual ~Module() {}
    virtual void GSPreModuleStart(void *pArg);
    virtual void GSPostModuleStart(void *pArg);
    virtual void GSPreModuleStop(void *pArg);
    virtual void GSPostModuleStop(void *pArg);
};

/* Node visitor interface and the counting visitor whose table is 0x802AF410
   (entry 1 0x801CCA20, entry 2 the destructor 0x801CC9EC). */
class ModuleVisitor {
public:
    virtual void Visit(FlowModuleC *pNode) = 0;
};

class FlowModuleCounterC : public ModuleVisitor {
public:
    virtual void Visit(FlowModuleC *pNode);
    virtual ~FlowModuleCounterC();

    int mCount;
};

/* A module table entry: the module it names (a 0 entry ends the table). */
struct ModuleDependency {
    void *mpTarget;
};

/* Declares a module object and its inline accessor, which the module tables use to name it. */
#define MODULE_OBJECT(Name) \
    extern Name g##Name; \
    inline Name *Get##Name() { return &g##Name; }

#define DECLARE_MODULE(Name)                            \
    class Name : public Module {                        \
    public:                                             \
        virtual int Init();                             \
        virtual int Shutdown();                         \
        virtual ModuleDependency *GetDependencies();    \
        virtual ModuleDependency *GetLinks();           \
        virtual const char *GetName();                  \
    }

DECLARE_MODULE(AnmsCelebration);
DECLARE_MODULE(Celebration);
DECLARE_MODULE(FEPlyBk);
DECLARE_MODULE(FEPlyr);
DECLARE_MODULE(FESnd);
DECLARE_MODULE(FMMainFEInit);
DECLARE_MODULE(Font);
DECLARE_MODULE(Mat);
DECLARE_MODULE(Obj);
DECLARE_MODULE(Res);
DECLARE_MODULE(Tex);
DECLARE_MODULE(Vec);
DECLARE_MODULE(Vpt);
DECLARE_MODULE(GRender);
DECLARE_MODULE(Debug);
DECLARE_MODULE(Snd);
DECLARE_MODULE(Sys);
DECLARE_MODULE(GLIB);
DECLARE_MODULE(FileIO);
DECLARE_MODULE(FEDLL);
DECLARE_MODULE(Audmon);
DECLARE_MODULE(GRand);
DECLARE_MODULE(MemAudit);
DECLARE_MODULE(ScrmRule);
DECLARE_MODULE(UIS);
DECLARE_MODULE(Rumble);
DECLARE_MODULE(StatGen);
DECLARE_MODULE(Timg);
DECLARE_MODULE(LoadingFE);
DECLARE_MODULE(LoadingFEToInGame);
DECLARE_MODULE(UIListener);
DECLARE_MODULE(Render);
DECLARE_MODULE(ARes);
DECLARE_MODULE(Cam);
DECLARE_MODULE(Context);
DECLARE_MODULE(Curve);
DECLARE_MODULE(Db);
DECLARE_MODULE(DbGame);
DECLARE_MODULE(DbgPrint);
DECLARE_MODULE(Event);
DECLARE_MODULE(Loading);
DECLARE_MODULE(Math);
DECLARE_MODULE(MemCard);
DECLARE_MODULE(Periph);
DECLARE_MODULE(Remap);
DECLARE_MODULE(Sort);
DECLARE_MODULE(Task);
DECLARE_MODULE(VRAM);
DECLARE_MODULE(FMSndgMusic);
DECLARE_MODULE(DbColPal);

MODULE_OBJECT(AnmsCelebration)
MODULE_OBJECT(Celebration)
MODULE_OBJECT(Debug)
MODULE_OBJECT(FileIO)
MODULE_OBJECT(Vpt)
MODULE_OBJECT(GLIB)
MODULE_OBJECT(Sys)
MODULE_OBJECT(GRender)
MODULE_OBJECT(Mat)
MODULE_OBJECT(Obj)
MODULE_OBJECT(Res)
MODULE_OBJECT(Tex)
MODULE_OBJECT(Vec)
MODULE_OBJECT(Snd)
MODULE_OBJECT(Font)
MODULE_OBJECT(Render)
MODULE_OBJECT(Rumble)
MODULE_OBJECT(FEPlyBk)

#endif
